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
(tools/agreement/agreement.py affected; on a change to the names the proof
jobs pin, those whose names differ from BASE's, VERIFY-171, and with
--files every unit), the probes 9 · Probes starts (its
changes job's filters), the Eva programs, 14 · Eva's, that include a
changed file, and the units 16 · Smoke tests runs (tools/smoke/smoke.py
affected, VERIFY-088). A program whose unit is preprocessed with -CC reads the
annotations inside macro bodies, so an annotation added to a macro of a
changed header can change its Eva pins too, as VERIFY-079's run 2 found:
the list marks those programs, and a record pre-registering such a change
predicts their pins.

`check`, for 8 · Records (VERIFY-168, VERIFY-169): every workflow whose
push has `paths`, which name the files its jobs read and no other
(VERIFY-167), has the same list for pull_request where it runs on one,
and in it every file its jobs read, as far as their steps say: the
workflow's own file; the files of each local action a job uses; each
repository path a job's steps, environment or matrix name, outside
comments and echo and printf lines, with the matrix's values put in, a
folder, or a path cut at a `$`, standing for each of its files but
Markdown; what those scripts import or run from the repository, followed
on: Python's modules, imported at a module's top level, on a path
sys.path.insert puts first there, the files spec_from_file_location
loads, and a shell script's "$(dirname "$0")/..."; every repository file
a named C file includes, for a proof unit of tools/agreement/agreement.py
with its job's flags (unit_deps), for any other with the library's
folders and its own; and CMakeLists.txt where a step runs cmake. A job
that a `changes` job starts by FILTERS, as 9 · Probes's closed experiments
are, has in its entry there what its steps name and their scripts import,
but not what those include (VERIFY-170). It cannot see a file a script
opens by a name it builds, a module imported inside a function, nor what a
build includes beyond the named files': a list names those from reading
the code.

It also holds each workflow to its rights (VERIFY-337): the token GitHub
gives its jobs reads the repository and does nothing else, said in the
file, so that no setting of the repository's or the organization's gives
more, but for the jobs MORE names; and an action of others, neither this
repository's nor GitHub's own, is taken at a commit, as a tag can be moved
to other code.
"""
import fnmatch
import glob
import importlib.util
import itertools
import json
import os
import re
import subprocess
import sys

import yaml

RIGHTS = {'contents': 'read'}
# The jobs whose token may do more, and what: code scanning's upload.
MORE = {('eva.yml', 'total'): {'contents': 'read', 'security-events': 'write'}}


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


# The include folders of a named C file that is no proof unit, besides its
# own: the library's (VERIFY-169).
INCLUDE = ('core/primitives', 'core', 'semantics', 'data', '.')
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
        """What a Python text imports from the repository: modules imported
        at its top level from the paths sys.path.insert puts first there (and
        its own folder, `here`), and the files spec_from_file_location loads."""
        out, dirs = set(), ([here] if here is not None else [])
        for line in text.splitlines():
            s = line.strip()
            if not s or s.startswith('#'):
                continue
            top = not line[:1].isspace()
            m = re.search(r'sys\.path\.insert\(\s*0\s*,\s*(.+)\)\s*$', s) if top else None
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
            m = re.match(r'(?:import\s+([A-Za-z_]\w*)|from\s+([A-Za-z_]\w*)\s+import\b)', s) if top else None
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


def combos(strategy):
    """The matrix's combinations, as far as they can be read: its lists'
    product, then each `include` entry (alone where there are no lists)."""
    m = (strategy or {}).get('matrix')
    if not isinstance(m, dict):
        return [{}]
    keys = [k for k, v in m.items() if k not in ('include', 'exclude') and isinstance(v, list)]
    out = [dict(zip(keys, vals)) for vals in itertools.product(*(m[k] for k in keys))] if keys else []
    out += [inc for inc in m.get('include') or [] if isinstance(inc, dict)]
    return out or [{}]


def put(text, combo):
    """text with ${{ matrix.KEY }} replaced by the combination's value."""
    def value(m):
        v = combo.get(m.group(1))
        return str(v) if isinstance(v, (str, int, float)) else m.group(0)
    return re.sub(r'\$\{\{\s*matrix\.([A-Za-z0-9_-]+)\s*\}\}', value, text)


def c_includes(path, tree):
    """The repository files a C file includes, read from its text: each
    `#include "..."` found in the including file's folder or the library's,
    under every #if alike, to the end."""
    seen, todo = set(), [path]
    while todo:
        p = todo.pop()
        with open(p, encoding='utf-8', errors='replace') as f:
            names = re.findall(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', f.read(), re.M)
        for name in names:
            for d in (os.path.dirname(p),) + INCLUDE:
                q = os.path.normpath(os.path.join(d, name)).replace(os.sep, '/')
                if q in tree.known:
                    if q not in seen:
                        seen.add(q)
                        todo.append(q)
                    break
    return seen


def workflow_reads(d, wf, tree, units, agreement, deps):
    """{file: the jobs that read it} for a workflow, and {job: the files its
    steps name and their scripts import, before any include}."""
    read, per_job, builds = {wf: {'the workflow itself'}}, {}, False
    for job, body in (d.get('jobs') or {}).items():
        named = set()
        for combo in combos(body.get('strategy')):
            texts = [put(t, combo) for t in strings(body.get('env'))]
            texts += [put(t, combo) for t in strings(body.get('strategy'))]
            for step in body.get('steps') or []:
                uses = step.get('uses') or ''
                if uses.startswith('./'):
                    named |= tree.folder(uses[2:])
                run = put(step.get('run') or '', combo)
                texts += [run] + [put(t, combo) for t in strings(step.get('env'))]
                builds |= any(re.search(r'(^|[\s;&|(])cmake\s', s) for s in code(run))
            for t in texts:
                named |= tree.named(t) | tree.imports(t, None)
        named = tree.follow(named)
        per_job[job] = set(named)
        for p in sorted(named):
            if p in units:
                for unit in units[p]:
                    if unit not in deps:
                        deps[unit] = agreement.unit_deps(unit)
                    named |= deps[unit]
            elif p.endswith(('.c', '.h')):
                if p not in deps:
                    deps[p] = c_includes(p, tree)
                named |= deps[p]
        for p in named:
            read.setdefault(p, set()).add(job)
    if builds:
        read.setdefault('CMakeLists.txt', set()).add('its cmake steps')
    return read, per_job


def gate_filters(d):
    """{job: (KEY, its FILTERS entry)} for the jobs a `changes` job starts by
    FILTERS[KEY], as 9 · Probes does (VERIFY-170)."""
    filters = None
    for st in ((d.get('jobs') or {}).get('changes') or {}).get('steps') or []:
        if 'FILTERS' in (st.get('env') or {}):
            filters = json.loads(st['env']['FILTERS'])
    if filters is None:
        return {}
    out = {}
    for job, body in d['jobs'].items():
        m = re.search(r'needs\.changes\.outputs\.([A-Za-z0-9_]+)', str(body.get('if') or ''))
        if m:
            out[job] = (m.group(1), filters.get(m.group(1), []))
    return out


def check():
    tree = Tree()
    agreement = load(os.path.join('tools', 'agreement', 'agreement.py'))
    units = {}
    for unit, (path, _, _) in agreement.UNITS.items():
        units.setdefault(path, []).append(unit)
    deps, problems, total, count = {}, [], 0, 0
    for wf in sorted(glob.glob('.github/workflows/*.yml')):
        wf = wf.replace(os.sep, '/')
        with open(wf, encoding='utf-8') as f:
            d = yaml.safe_load(f)
        on = d.get('on', d.get(True))
        paths = ((on or {}).get('push') or {}).get('paths') if isinstance(on, dict) else None
        if not paths:
            continue
        count += 1
        if 'pull_request' in on and ((on['pull_request'] or {}).get('paths') != paths):
            problems.append(f"{wf}: pull_request's paths are not push's")
        read, per_job = workflow_reads(d, wf, tree, units, agreement, deps)
        total += len(read)
        for p in sorted(read):
            if not matches(p, paths):
                problems.append(f'{wf}: {p} is not in its paths, read by '
                                + ', '.join(sorted(read[p])))
        for job, (key, pats) in sorted(gate_filters(d).items()):
            for p in sorted(per_job.get(job, set()) | {wf}):
                if not any(fnmatch.fnmatch(p, q) for q in pats):
                    problems.append(f'{wf}: {p} is not in FILTERS["{key}"], named by {job}')
    print(f'workflow lists: {count} workflows, {total} files their jobs read '
          f'against their paths: {len(problems)} problem(s)')
    for p in problems:
        print('  ' + p)
    return 1 if rights() or problems else 0


def rights():
    """The workflows' rights and the actions of others they use; the problems."""
    problems, more, others = [], {}, {}
    files = sorted(glob.glob('.github/workflows/*.yml'))
    for path in files + sorted(glob.glob('.github/actions/*/action.yml')):
        with open(path, encoding='utf-8') as f:
            d = yaml.safe_load(f)
        path = path.replace(os.sep, '/')
        jobs = d.get('jobs') or {'': d.get('runs') or {}}
        if 'jobs' in d and d.get('permissions') != RIGHTS:
            problems.append(f"{path}: its permissions are {d.get('permissions')}, not {RIGHTS}")
        for name, job in jobs.items():
            key = (os.path.basename(path), name)
            if 'permissions' in job:
                more[key] = job['permissions']
            for step in job.get('steps') or []:
                action, _, at = step.get('uses', './').partition('@')
                if action.startswith(('./', 'actions/', 'github/')):
                    continue
                others[action] = others.get(action, 0) + 1
                if not re.fullmatch(r'[0-9a-f]{40}', at):
                    problems.append(f'{path}: {name} takes {action} at {at or "no version"}, not at a commit')
    for key in sorted(more.keys() | MORE.keys()):
        if more.get(key) != MORE.get(key):
            problems.append(f'{key[0]}: {key[1]}: its permissions are {more.get(key)}, MORE has {MORE.get(key)}')
    print(f'workflow rights: {len(files)} workflows read the repository and do no more, but '
          + ', '.join(f"{wf}'s {job} ({', '.join(f'{k}: {v}' for k, v in p.items() if v != 'read')})"
                      for (wf, job), p in sorted(MORE.items()))
          + '; actions of others at a commit: ' + ', '.join(f'{a} {n}' for a, n in sorted(others.items()))
          + f': {len(problems)} problem(s)')
    for p in problems:
        print('  ' + p)
    return problems


def main(argv):
    if argv == ['check']:
        return check()
    base = None
    if len(argv) >= 2 and argv[0] == '--files':
        files = argv[1:]
    elif len(argv) == 2:
        base = argv[0]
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
    readers(files, base)
    return 0


def load(path):
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location(os.path.basename(path)[:-3], path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def readers(files, base=None):
    """What reads the changed files inside the workflows: 13's units (for
    the names the proof jobs pin, those that differ from BASE's; every unit
    with no BASE), 9's probes, 14's programs, those reading macro bodies
    marked, and 16's units."""
    agreement = load(os.path.join('tools', 'agreement', 'agreement.py'))
    print('13 units: ' + (' '.join(agreement.affected(files, base)) or 'none'))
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
