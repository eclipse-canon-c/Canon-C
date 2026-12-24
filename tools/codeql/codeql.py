#!/usr/bin/env python3
"""
codeql.py -- what CodeQL finds in this repository (VERIFY-350), for
22 · CodeQL.

CodeQL, GitHub's analyzer, makes a database of a code base and runs queries
on it. 22 · CodeQL (.github/workflows/codeql.yml) makes three here: "cpp",
the library in C as the tests compile it, "actions", the repository's
workflows and actions, and "python", its scripts. This script stands before
and after CodeQL's own program in each job.

    python3 tools/codeql/codeql.py canary LANGUAGE
        writes one file with a known defect into the checkout, for the
        database to hold
    python3 tools/codeql/codeql.py report LANGUAGE SARIF DATABASE [TABLE]
        reads CodeQL's results and what the database holds: lists every
        finding, counts them by query, says whether the canary's defect was
        found and which files CodeQL did not read, and posts two notices.
        TABLE gets a line for each finding: where it is, its file, its line
        and its query

A finding is a file, a line and a query: a query that marks two places of a
line counts once. Where it is: "lib", the library, or "test", for C;
"repo", the repository, for the two others; "outside", a file outside it, a
system's header.

The canary is not in the repository, but in this script, so that no other
tool takes it for a defect of the project's. Its findings are not counted.

report fails (exit 1) if CodeQL says that its own run failed, and with exit
2 where a file cannot be read. What is found, it reports: VERIFY-350
measures first, and a later record says what is held.
"""
import collections
import json
import os
import subprocess
import sys
import urllib.parse
import zipfile

sys.dont_write_bytecode = True

C_CANARY = """\
/* A known defect for CodeQL to find (tools/codeql/codeql.py, VERIFY-350). */
#include <stdio.h>

int main(int argc, char** argv) {
    if (argc > 1) {
        printf(argv[1]);
    }
    return 0;
}
"""
ACTIONS_CANARY = """\
# A known defect for CodeQL to find (tools/codeql/codeql.py, VERIFY-350).
name: codeql-canary
on: issue_comment
jobs:
  canary:
    runs-on: ubuntu-24.04
    steps:
      - run: echo "${{ github.event.comment.body }}"
"""
PYTHON_CANARY = """\
# A known defect for CodeQL to find (tools/codeql/codeql.py, VERIFY-350).
from flask import Flask, request

app = Flask(__name__)


@app.route("/")
def index():
    return str(eval(request.args.get("x")))
"""

LIBRARY = ('core/', 'semantics/', 'data/', 'algo/', 'util/', 'integrations/')


class Language:
    """What one job reads: its canary, and the files of the repository CodeQL is to read."""

    def __init__(self, title, canary, text, query, globs, what):
        self.title = title      # in the notices
        self.canary = canary    # the canary's path in the checkout
        self.text = text
        self.query = query      # the query that is to find it
        self.globs = globs      # git's patterns of the files to read
        self.what = what        # their name in the notice


LANGUAGES = {
    'cpp': Language('C', 'codeql-canary/canary.c', C_CANARY, 'cpp/tainted-format-string',
                    [p + '*.h' for p in LIBRARY if p != 'integrations/']
                    + ['integrations/autosar/*.h'],
                    "the library's headers"),
    'actions': Language('the workflows', '.github/workflows/codeql-canary.yml', ACTIONS_CANARY,
                        'actions/code-injection/critical',
                        ['.github/workflows/*.yml', '.github/actions/*/action.yml'],
                        'the workflows and actions'),
    'python': Language('the scripts', 'codeql-canary/canary.py', PYTHON_CANARY,
                       'py/code-injection', ['*.py'], 'the scripts'),
}


def place(language, path):
    """Where a finding is, from its path in the repository."""
    if os.path.isabs(path) or path.startswith('../'):
        return 'outside'
    if language != 'cpp':
        return 'repo'
    return 'test' if path.startswith('test/') else 'lib'


def path_of(uri, root):
    """A result's file: from the repository's root, or absolute outside it."""
    if uri.startswith('file:'):
        path = urllib.parse.unquote(urllib.parse.urlparse(uri).path)
        rel = os.path.relpath(path, root)
        return path if rel.startswith('..') else rel
    return urllib.parse.unquote(uri)


def rules_of(run):
    """{query: its properties} of every query the run holds."""
    tool = run['tool']
    rules = {}
    for part in [tool['driver']] + tool.get('extensions', []):
        for rule in part.get('rules', []):
            rules[rule['id']] = rule.get('properties', {})
    return rules


def findings_of(run, root):
    """{(file, line, query): message} of a run's results."""
    found = {}
    for r in run.get('results', []):
        query = r.get('ruleId') or r['rule']['id']
        text = ' '.join(r['message'].get('text', '').split())
        places = r.get('locations') or [{}]
        where = places[0].get('physicalLocation', {})
        path = path_of(where.get('artifactLocation', {}).get('uri', '(no file)'), root)
        line = where.get('region', {}).get('startLine', 0)
        found.setdefault((path, line, query), text)
    return found


def files_read(database, root):
    """The files of the repository in the database, from its copy of them."""
    prefix = root.strip('/') + '/'
    with zipfile.ZipFile(os.path.join(database, 'src.zip')) as z:
        return {n[len(prefix):] for n in z.namelist() if n.startswith(prefix)}


def report(language, sarif, database, table):
    lang = LANGUAGES[language]
    root = os.path.realpath(os.getcwd())
    try:
        with open(sarif, encoding='utf-8') as f:
            runs = json.load(f)['runs']
        read = files_read(database, root)
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as e:
        print(f'codeql.py: cannot read the results: {e!r}')
        return 2
    rules, found, failed, version = {}, {}, False, '?'
    for run in runs:
        rules.update(rules_of(run))
        found.update(findings_of(run, root))
        version = run['tool']['driver'].get('semanticVersion', version)
        for call in run.get('invocations', []):
            failed |= call.get('executionSuccessful') is False
            for note in call.get('toolExecutionNotifications', []):
                if note.get('level') in ('error', 'warning'):
                    print(f"CodeQL's {note['level']}: "
                          + ' '.join(note.get('message', {}).get('text', '').split())[:400])
    canary = {k: v for k, v in found.items() if k[0] == lang.canary}
    found = {k: v for k, v in found.items() if k not in canary}

    wheres = collections.Counter(place(language, p) for p, _, _ in found)
    by_query = collections.defaultdict(collections.Counter)
    for path, _, query in found:
        by_query[query][place(language, path)] += 1
    print(f'{len(rules)} queries ran; {len(by_query)} found something:')
    for query, n in sorted(by_query.items(), key=lambda kv: (-sum(kv[1].values()), kv[0])):
        p = rules.get(query, {})
        print(f"  {query}: {', '.join(f'{w} {c}' for w, c in sorted(n.items()))}"
              f"  [{p.get('problem.severity', '?')}, precision {p.get('precision', '?')}, "
              f"security {p.get('security-severity', '-')}] {p.get('name', '')}")
    for query in sorted(by_query):
        print(f'{query}:')
        for (path, line, q), text in sorted(found.items()):
            if q == query:
                print(f'  {path}:{line}: {text[:300]}')
    if table:
        with open(table, 'w', encoding='utf-8') as out:
            for path, line, query in sorted(found):
                out.write(f'{place(language, path)}\t{path}\t{line}\t{query}\n')

    listed = subprocess.run(['git', 'ls-files', '--'] + lang.globs, capture_output=True,
                            text=True, check=True).stdout.split('\n')
    wanted = {p for p in listed if p}
    unread = sorted(wanted - read)
    for path in unread:
        print(f'not read: {path}')
    hit = any(q == lang.query for _, _, q in canary)
    print(f"the canary's findings: {', '.join(sorted({q for _, _, q in canary})) or 'none'}")

    parts = {'lib': 'in the library', 'test': 'in the tests', 'repo': 'in the repository',
             'outside': 'outside it'}
    order = ('lib', 'test', 'outside') if language == 'cpp' else ('repo', 'outside')
    line = (f"CodeQL {version}, {lang.title}: {len(found)} finding(s) by {len(by_query)} of "
            f"{len(rules)} queries: " + ', '.join(f'{wheres[w]} {parts[w]}' for w in order))
    if by_query:
        line += '; ' + ', '.join(f'{q} {sum(n.values())}' for q, n in sorted(
            by_query.items(), key=lambda kv: (-sum(kv[1].values()), kv[0])))
    print(f'::notice title=codeql {language}::{line}')
    print(f"::notice title=codeql {language} (files read)::{len(wanted) - len(unread)} of "
          f"{len(wanted)} of {lang.what}; the canary's defect ({lang.query}) "
          f"{'found' if hit else 'not found'}")
    if failed:
        print('CodeQL says that its run failed')
    return 1 if failed else 0


def write_canary(language):
    lang = LANGUAGES[language]
    if os.path.exists(lang.canary):
        print(f'codeql.py: {lang.canary} exists')
        return 2
    os.makedirs(os.path.dirname(lang.canary), exist_ok=True)
    with open(lang.canary, 'w', encoding='utf-8') as f:
        f.write(lang.text)
    print(f'{lang.canary}: {lang.query} is to find it')
    return 0


def main(argv):
    if len(argv) == 3 and argv[1] == 'canary' and argv[2] in LANGUAGES:
        return write_canary(argv[2])
    if len(argv) in (5, 6) and argv[1] == 'report' and argv[2] in LANGUAGES:
        return report(argv[2], argv[3], argv[4], argv[5] if len(argv) == 6 else None)
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
