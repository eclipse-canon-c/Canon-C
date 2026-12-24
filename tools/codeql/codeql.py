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
    python3 tools/codeql/codeql.py report BUILD SARIF DATABASE
        reads CodeQL's results and what the database holds: lists every
        finding, counts them by query, compares them with their pins, says
        whether the canary's defect was found and which files CodeQL did
        not read, and posts three notices
    python3 tools/codeql/codeql.py check
        pins.txt is well formed, each file it names exists, and each line
        names a record of docs/deviations.md; 8 · Records runs it

A BUILD is a language, or "cpp-portable", the library in C built another
way: codeql.yml says how.

A finding is a file, a line and a query: a query that marks two places of a
line counts once. Where it is: "lib", the library, or "test", for C;
"repo", the repository, for the two others; "outside", a file outside it, a
system's header.

The library's contracts are ACSL, C-like clauses in comments that begin
with /*@ or //@. CodeQL's query for code that was commented out,
cpp/commented-out-code, takes hundreds of them for it. Each finding of that
query on a line that opens an ACSL annotation is counted apart, and neither
listed nor pinned; one on any other comment is a finding like another.

The canary is not in the repository, but in this script, so that no other
tool takes it for a defect of the project's. Its findings are not counted.

pins.txt holds the findings in the repository by language, file and query:
how many, and the record that argues them (VERIFY-353). By query, not by
line, as tools/analyzers/ pins: an edit that moves a finding keeps its pin.
A build that finds otherwise than its language's pins say has lines of its
own, by its name, each in place of the language's (VERIFY-355).

report fails (exit 1) where the findings are not as pinned, the canary's
defect is not found, a file was not read, or CodeQL says that its own run
failed; with exit 2 where a file cannot be read. A build that is not HELD is
measured: it prints the same, and fails only with CodeQL's run.
"""
import collections
import json
import os
import re
import subprocess
import sys
import urllib.parse
import zipfile

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
PINS = os.path.join(HERE, 'pins.txt')
DEVIATIONS = os.path.join(ROOT, 'docs', 'deviations.md')
RECORD = re.compile(r'^VERIFY-\d{3}$')
ACSL = re.compile(r'/\*@|//@')
ACSL_QUERY = 'cpp/commented-out-code'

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

    def __init__(self, canary, text, query, globs, what):
        self.canary = canary    # the canary's path in the checkout
        self.text = text
        self.query = query      # the query that is to find it
        self.globs = globs      # git's patterns of the files to read
        self.what = what        # their name in the notice


LANGUAGES = {
    'cpp': Language('codeql-canary/canary.c', C_CANARY, 'cpp/tainted-format-string',
                    [p + '*.h' for p in LIBRARY if p != 'integrations/']
                    + ['integrations/autosar/*.h'],
                    "the library's headers"),
    'actions': Language('.github/workflows/codeql-canary.yml', ACTIONS_CANARY,
                        'actions/code-injection/critical',
                        ['.github/workflows/*.yml', '.github/actions/*/action.yml'],
                        'the workflows and actions'),
    'python': Language('codeql-canary/canary.py', PYTHON_CANARY,
                       'py/code-injection', ['*.py'], 'the scripts'),
}
# Each build: its language, its name in the notices, and whether its findings
# are held to their pins.
BUILDS = {
    'cpp': ('cpp', 'C', True),
    'cpp-portable': ('cpp', "C, the portable paths and the lifetimes' checks", True),
    'actions': ('actions', 'the workflows', True),
    'python': ('python', 'the scripts', True),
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


def is_acsl(path, line, query):
    """Whether a finding is an ACSL annotation taken for commented-out code."""
    if query != ACSL_QUERY or not os.path.isfile(path):
        return False
    with open(path, encoding='utf-8', errors='replace') as f:
        lines = f.read().split('\n')
    return 0 < line <= len(lines) and ACSL.search(lines[line - 1]) is not None


def read_pins():
    """{(language or build, file, query): (count, record)}, and the problems reading the file."""
    pins, problems = {}, []
    if not os.path.exists(PINS):
        return pins, ['tools/codeql/pins.txt: missing']
    with open(PINS, encoding='utf-8') as f:
        for n, line in enumerate(f, 1):
            cells = line.split('#', 1)[0].split()
            if not cells:
                continue
            own = cells[0] in BUILDS and cells[0] not in LANGUAGES
            if (len(cells) != 5 or not (own or cells[0] in LANGUAGES)
                    or not cells[3].isdigit() or int(cells[3]) < (0 if own else 1)):
                problems.append(f'pins.txt:{n}: not "language file query count record": {line.strip()}')
                continue
            key = tuple(cells[:3])
            if key in pins:
                problems.append(f'pins.txt:{n}: {" ".join(key)} pinned twice')
                continue
            pins[key] = (int(cells[3]), cells[4])
    return pins, problems


def differences(build, language, found):
    """What is not as pinned, a line each; found is {(file, line, query): message}."""
    every, diffs = read_pins()
    pins = {(p, q): v for (l, p, q), v in every.items() if l == language}
    pins.update({(p, q): v for (b, p, q), v in every.items() if b == build})
    here = collections.Counter((p, q) for p, _, q in found if place(language, p) != 'outside')
    for key in sorted(set(here) | set(pins)):
        n, (pinned, record) = here[key], pins.get(key, (0, None))
        if record is None:
            diffs.append(f'{key[0]} {key[1]}: {n} finding(s), no pin')
        elif n != pinned:
            diffs.append(f'{key[0]} {key[1]}: {n} finding(s), pinned {pinned} ({record})')
    return diffs


def check():
    pins, problems = read_pins()
    with open(DEVIATIONS, encoding='utf-8') as f:
        headings = set(re.findall(r'^## (VERIFY-\d{3}):', f.read(), re.M))
    for key, (_, record) in sorted(pins.items()):
        if not RECORD.match(record) or record not in headings:
            problems.append(f'{" ".join(key)}: {record} is not a heading of docs/deviations.md')
        if not os.path.exists(os.path.join(ROOT, key[1])):
            problems.append(f'{" ".join(key)}: no such file')
    for p in problems:
        print(p)
    shared = [c for (first, _, _), (c, _) in pins.items() if first in LANGUAGES]
    print(f"CodeQL's pins: {len(shared)} pair(s), {sum(shared)} finding(s); "
          f"{len(pins) - len(shared)} line(s) of a build's own; {len(problems)} problem(s)")
    return 1 if problems else 0


def report(build, sarif, database):
    language, title, held = BUILDS[build]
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
    acsl = {k for k in found if is_acsl(*k)}
    found = {k: v for k, v in found.items() if k not in acsl}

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
    if acsl:
        print(f'{ACSL_QUERY} took {len(acsl)} ACSL annotation(s) for code: counted apart')
    diffs = differences(build, language, found)
    for d in diffs:
        print(f'not as pinned: {d}')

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
    line = (f"CodeQL {version}, {title}: {len(found)} finding(s) by {len(by_query)} of "
            f"{len(rules)} queries: " + ', '.join(f'{wheres[w]} {parts[w]}' for w in order))
    if by_query:
        line += '; ' + ', '.join(f'{q} {sum(n.values())}' for q, n in sorted(
            by_query.items(), key=lambda kv: (-sum(kv[1].values()), kv[0])))
    if acsl:
        line += f'; and {len(acsl)} ACSL annotations taken for commented-out code'
    print(f'::notice title=codeql {build}::{line}')
    print(f"::notice title=codeql {build} (files read)::{len(wanted) - len(unread)} of "
          f"{len(wanted)} of {lang.what}; the canary's defect ({lang.query}) "
          f"{'found' if hit else 'not found'}")
    said = ('as pinned' if not diffs else
            f'not as pinned: {len(diffs)} difference(s): ' + '; '.join(diffs))
    print(f"::notice title=codeql {build} (pins)::{said}{'' if held else '; measured, not held'}")
    if failed:
        print('CodeQL says that its run failed')
    return 1 if failed or (held and (diffs or unread or not hit)) else 0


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
    if len(argv) == 5 and argv[1] == 'report' and argv[2] in BUILDS:
        return report(argv[2], argv[3], argv[4])
    if len(argv) == 2 and argv[1] == 'check':
        return check()
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
