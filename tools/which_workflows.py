#!/usr/bin/env python3
"""which_workflows.py BASE HEAD | --files FILE... | check: the workflows a
push to master starts, read from each workflow's push filters, as GitHub
reads them. Run from the repository root; the workflow files are read from
the working tree.

A workflow with `paths` runs if a changed file matches one of them, a later
`!pattern` excluding it again. A workflow with `paths-ignore` runs unless
every changed file matches one of them. A workflow with neither runs on
every push. In a pattern, `*` matches within a path segment, `**` across
segments and `?` one character. A record's pre-registration names the
workflows its push will start from this script (VERIFY-061, phase C's run 2,
C7). Needs PyYAML.

After the workflows it lists what reads the changed files inside them
(VERIFY-080): the units 13 · Prover agreement proves
(tools/agreement/agreement.py affected), the probes 9 · Probes starts (its
changes job's filters), the Eva programs, 14 · Eva's, that include a
changed file, and the units 16 · Smoke tests runs (tools/smoke/smoke.py
affected, VERIFY-088). A program whose unit is preprocessed with -CC reads the
annotations inside macro bodies, so an annotation added to a macro of a
changed header can change its Eva pins too, as VERIFY-079's run 2 found:
the list marks those programs, and a record pre-registering such a change
predicts their pins.

`check`, for 8 · Records (VERIFY-168): the workflows of LISTED, whose
`paths` name the files their jobs read and no other (VERIFY-167), each
have the same list for push and pull_request, and in it every file their
jobs read, as far as their steps say: the workflow's own file; the files
of each local action a job uses; each repository path a job's steps,
environment or matrix name, outside comments and echo and printf lines,
a folder, or a path cut at a `$`, standing for each of its files but
Markdown; what those scripts import or run from the repository, followed
on: Python's modules on a path sys.path.insert puts first, the files
spec_from_file_location loads, and a shell script's "$(dirname "$0")/...";
for a named file that is a proof unit of tools/agreement/agreement.py,
every repository file it includes (unit_deps); and CMakeLists.txt where a
step runs cmake. It cannot see a file a script opens by a name it builds,
nor what a build includes beyond a proof unit's: a list names those from
reading the code.
"""
import fnmatch
import glob
import importlib.util
import json
import os
import re
import subprocess
import sys

import yaml


def pattern(glob_pattern):
    out, i = '', 0
    while i < len(glob_pattern):
        if glob_pattern.startswith('**', i):
            out, i = out + '.*', i + 2
        elif glob_pattern[i] == '*':
            out, i = out + '[^/]*', i + 1
        elif glob_pattern[i] == '?':
            out, i = out + '[^/]', i + 1
        else:
            out, i = out + re.escape(glob_pattern[i]), i + 1
    return re.compile(out + r'\Z')


def matches(path, patterns):
    hit = False
    for p in patterns:
        if p.startswith('!'):
            if pattern(p[1:]).match(path):
                hit = False
        elif pattern(p).match(path):
            hit = True
    return hit


# The workflows whose `paths` name the files their jobs read, and no other
# (VERIFY-167); `check` holds each to its jobs (VERIFY-168).
LISTED = ('ci.yml', 'platforms.yml', 'analysis.yml',
          'proofs-core.yml', 'proofs-semantics.yml', 'proofs-data.yml')
# A step's path written from the workspace's root, read as the path itself.
WORKSPACE = ('${{ github.workspace }}/', '${GITHUB_WORKSPACE}/', '$GITHUB_WORKSPACE/')
WORD = re.compile(r'[A-Za-z0-9_.{},*/-]+')
QUOTED = re.compile(r"'([^']*)'|\"([^\"]*)\"")


def code(text):
    """The lines of a script that are neither comments nor echo or printf."""
    for line in text.splitlines():
        s = line.strip()
        if s and not s.startswith('#') and not re.match(r'(echo|printf)\b', s):
            yield s


def braces(word):
    m = re.search(r'\{([^{}]*)\}', word)
    if not m:
        return [word]
    return [w for alt in m.group(1).split(',')
            for w in braces(word[:m.start()] + alt + word[m.end():])]


def strings(node):
    """Every string inside a YAML value."""
    if isinstance(node, str):
        yield node
    elif isinstance(node, dict):
        for v in node.values():
            yield from strings(v)
    elif isinstance(node, list):
        for v in node:
            yield from strings(v)


class Tree:
    """The repository's tracked files, and what a text names among them."""

    def __init__(self):
        self.files = subprocess.run(['git', 'ls-files'], capture_output=True,
                                    text=True, check=True).stdout.split()
        self.known = set(self.files)
        self.top = {f.split('/')[0] for f in self.files}

    def folder(self, d):
        d = d.rstrip('/') + '/'
        return {f for f in self.files if f.startswith(d) and not f.endswith('.md')}

    def named(self, text):
        """The files a text names: a folder, or a path cut at a `$`, for each
        of its files but Markdown."""
        out = set()
        for s in code(text):
            for w in WORKSPACE:
                s = s.replace(w, ' ')
            for m in WORD.finditer(s):
                cut = s[m.end():m.end() + 1] == '$'
                for t in braces(m.group(0).rstrip('.,')):
                    t = t[2:] if t.startswith('./') else t
                    if cut:
                        t = t.rsplit('/', 1)[0] if '/' in t else ''
                        if t.split('/')[0] in self.top:
                            out |= self.folder(t)
                        continue
                    t = t.rstrip('/')
                    if t.split('/')[0] not in self.top or ('/' not in t and t not in self.known):
                        continue
                    if '*' in t:
                        rx = pattern(t)
                        out |= {f for f in self.files if rx.match(f)}
                    elif t in self.known:
                        out.add(t)
                    else:
                        out |= self.folder(t)
        return out

    def imports(self, text, here):
        """What a Python text imports from the repository: modules on the
        paths sys.path.insert puts first (and in its own folder, `here`), and
        the files spec_from_file_location loads."""
        out, dirs = set(), ([here] if here is not None else [])
        for s in code(text):
            m = re.search(r'sys\.path\.insert\(\s*0\s*,\s*(.+)\)\s*$', s)
            if m:
                arg = m.group(1)
                parts = [a or b for a, b in QUOTED.findall(arg)]
                if 'ROOT' in arg or not re.search(r'\w', QUOTED.sub('', arg)):
                    dirs.append('/'.join(parts))
                elif 'HERE' in arg and here is not None:
                    dirs.append('/'.join([here] + parts))
                continue
            m = re.search(r'spec_from_file_location\(.*os\.path\.join\(ROOT,\s*(.+?)\)\s*\)', s)
            if m:
                p = '/'.join(a or b for a, b in QUOTED.findall(m.group(1)))
                if p in self.known:
                    out.add(p)
            m = re.match(r'(?:import\s+([A-Za-z_]\w*)|from\s+([A-Za-z_]\w*)\s+import\b)', s)
            if m:
                mod = m.group(1) or m.group(2)
                for d in dirs:
                    p = f'{d}/{mod}.py' if d else f'{mod}.py'
                    if p in self.known:
                        out.add(p)
                        break
        return out

    def follow(self, paths):
        """paths, with what their scripts import or run, to the end."""
        seen, todo = set(paths), list(paths)
        while todo:
            p = todo.pop()
            if not p.endswith(('.py', '.sh')):
                continue
            with open(p, encoding='utf-8') as f:
                text = f.read()
            here = os.path.dirname(p)
            if p.endswith('.py'):
                more = self.imports(text, here)
            else:
                more = {f'{here}/{m}' for s in code(text)
                        for m in re.findall(r'\$\(dirname "?\$0"?\)/([A-Za-z0-9_.-]+)', s)}
                more &= self.known
            for q in more - seen:
                seen.add(q)
                todo.append(q)
        return seen


def check():
    tree = Tree()
    agreement = load(os.path.join('tools', 'agreement', 'agreement.py'))
    units = {}
    for unit, (path, _, _) in agreement.UNITS.items():
        units.setdefault(path, []).append(unit)
    deps, problems, total = {}, [], 0
    for name in LISTED:
        wf = '.github/workflows/' + name
        with open(wf, encoding='utf-8') as f:
            d = yaml.safe_load(f)
        on = d.get('on', d.get(True)) or {}
        paths = (on.get('push') or {}).get('paths')
        if not paths:
            problems.append(f'{wf}: no paths for push')
            continue
        if (on.get('pull_request') or {}).get('paths') != paths:
            problems.append(f"{wf}: pull_request's paths are not push's")
        read, builds = {wf: {'the workflow itself'}}, False
        for job, body in (d.get('jobs') or {}).items():
            named = set()
            texts = list(strings(body.get('env'))) + list(strings(body.get('strategy')))
            for step in body.get('steps') or []:
                uses = step.get('uses') or ''
                if uses.startswith('./'):
                    named |= tree.folder(uses[2:])
                run = step.get('run') or ''
                texts += [run] + list(strings(step.get('env')))
                builds |= any(re.search(r'(^|[\s;&|(])cmake\s', s) for s in code(run))
            for t in texts:
                named |= tree.named(t) | tree.imports(t, None)
            named = tree.follow(named)
            for p in sorted(named):
                for unit in units.get(p, []):
                    if unit not in deps:
                        deps[unit] = agreement.unit_deps(unit)
                    named |= deps[unit]
            for p in named:
                read.setdefault(p, set()).add(job)
        if builds:
            read.setdefault('CMakeLists.txt', set()).add('its cmake steps')
        total += len(read)
        for p in sorted(read):
            if not matches(p, paths):
                problems.append(f'{wf}: {p} is not in its paths, read by '
                                + ', '.join(sorted(read[p])))
    print(f'workflow lists: {len(LISTED)} workflows, {total} files their jobs read '
          f'against their paths: {len(problems)} problem(s)')
    for p in problems:
        print('  ' + p)
    return 1 if problems else 0


def main(argv):
    if argv == ['check']:
        return check()
    if len(argv) >= 2 and argv[0] == '--files':
        files = argv[1:]
    elif len(argv) == 2:
        files = subprocess.run(['git', 'diff', '--name-only', argv[0], argv[1]],
                               capture_output=True, text=True,
                               check=True).stdout.split()
    else:
        print(__doc__)
        return 2
    print('changed:', ' '.join(files))
    for wf in sorted(glob.glob('.github/workflows/*.yml')):
        with open(wf) as f:
            d = yaml.safe_load(f)
        on = d.get('on', d.get(True))    # YAML 1.1 reads a bare `on` as true
        if not isinstance(on, dict) or 'push' not in on:
            continue
        push = on['push'] or {}
        if 'paths' in push:
            runs = any(matches(p, push['paths']) for p in files)
        elif 'paths-ignore' in push:
            runs = not all(matches(p, push['paths-ignore']) for p in files)
        else:
            runs = True
        print(('runs   ' if runs else 'skips  ') + d.get('name', wf))
    readers(files)
    return 0


def load(path):
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location(os.path.basename(path)[:-3], path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def readers(files):
    """What reads the changed files inside the workflows: 13's units, 9's
    probes, 14's programs, those reading macro bodies marked, and 16's
    units."""
    agreement = load(os.path.join('tools', 'agreement', 'agreement.py'))
    print('13 units: ' + (' '.join(agreement.affected(files)) or 'none'))
    with open(os.path.join('.github', 'workflows', 'probes.yml')) as f:
        d = yaml.safe_load(f)
    step = next(s for s in d['jobs']['changes']['steps'] if s.get('id') == 'f')
    filters = json.loads(step['env']['FILTERS'])
    hit = [k for k, pats in filters.items()
           if any(fnmatch.fnmatch(c, p) for c in files for p in pats)]
    print('9 probes: ' + (' '.join(hit) or 'none'))
    eva = load(os.path.join('tools', 'eva', 'eva.py'))
    changed = {os.path.normpath(f) for f in files}
    macro, plain = [], []
    for program in eva.PROGRAMS:
        if eva.includes(program) & changed or eva.source(program) in changed:
            cc = '-CC' in eva.unit_of(program)[2].split()
            (macro if cc else plain).append(program)
    print('14 programs including a changed file: ' + (' '.join(plain + macro) or 'none'))
    if macro:
        print('  of them, reading the annotations inside macro bodies (-CC): '
              + ' '.join(macro) + '; an annotation added to a macro of a changed file '
              'can change their Eva pins')
    smoke = load(os.path.join('tools', 'smoke', 'smoke.py'))
    print('16 units: ' + (' '.join(smoke.affected(agreement, files)) or 'none'))


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
