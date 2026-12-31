#!/usr/bin/env python3
"""
count.py -- how many goals each proof job has, before a change and with it
(VERIFY-420).

A proof job pins how many goals it has, and each job proves again, or states
again, the contracts of the headers that it reads: a clause moves many pins.
Added up by hand from where each clause had been measured, three of them were
wrong in VERIFY-412's push (VERIFY-421). WP can count: it makes the goals
before it asks a prover. So this runs each job's command with no prover but
WP's own simplifier, some minutes for the largest.

probe.py runs it for a case of cases.json that has "count". It takes the units
of tools/agreement/agreement.py and the families of 7 (proofs-cc.yml) that read
a file which the case's diff changes, and counts each in the tree and in the
copy with the change. "count" names the jobs that the change changes itself, or
brings: each a unit or a family, with the "file", "cpp", "fct" or "prop" that it
is to have. The jobs at other machine models are not counted: they read the same
contracts.

The control: a job's number in the tree must be the one that it pins. The notice
says for how many it is.
"""
import concurrent.futures
import os
import re
import shlex
import signal
import subprocess
import time

CC = '.github/workflows/proofs-cc.yml'
CC_CPP = '-CC -I core/primitives -I core -I semantics -I data -I . -DCANON_NO_REQUIRE -DNDEBUG'
LIMIT = 60 * 60       # seconds a run


def jobs(root, agreement, doc_tables):
    """{job: file, model, cpp, fct, prop, extra options and the pinned goals}"""
    out, pins = {}, doc_tables.units()
    for unit, (path, model, cpp) in agreement.UNITS.items():
        out[unit] = {'file': path, 'model': model, 'cpp': cpp, 'extra': agreement.EXTRA.get(unit, []),
                     'pin': pins[unit][1] if unit in pins else None}
    with open(os.path.join(root, CC), encoding='utf-8') as f:
        text = f.read()
    for row in re.findall(r'^ *- \{ (family: .*?) \}$', text, re.M):
        v = {k: a or b.strip() for k, a, b in re.findall(r'(\w+): (?:"([^"]*)"|([^",]+))', row)}
        pin = re.fullmatch(r'\d+ / (\d+)', v.get('proved', ''))
        out[v['family']] = {'file': 'vmacros/vdrivers/' + v['driver'], 'model': v['model'], 'cpp': CC_CPP,
                            'fct': v.get('fct'), 'prop': v.get('prop'),
                            'extra': shlex.split(v.get('extra', '')), 'pin': int(pin[1]) if pin else None}
    return out


def reads(job, root):
    """The files of the tree that the job's file includes, by GCC, with
    Frama-C's macros and without."""
    args = [a for a in shlex.split(job['cpp']) if a not in ('-C', '-CC')]
    found = set()
    for extra in ([], ['-D__FRAMAC__', '-D__FC_MACHDEP_X86_64']):
        r = subprocess.run(['gcc', '-x', 'c', '-std=c11', '-M', '-MG', *extra, *args, job['file']],
                           capture_output=True, text=True, cwd=root)
        if r.returncode:
            raise RuntimeError(f'{job["file"]}: {r.stderr.strip()[:300]}')
        found |= {os.path.normpath(f) for f in r.stdout.replace('\\\n', ' ').split(':', 1)[1].split()}
    return {f for f in found if not os.path.isabs(f)}


def touched(diff):
    with open(diff, encoding='utf-8') as f:
        return set(re.findall(r'^\+\+\+ b/(\S+)', f.read(), re.M))


def count(name, job, root, into, agreement):
    """WP's number of goals for one job, or a string that says what went wrong."""
    log = os.path.join(into, name + '.txt')
    cmd = ['frama-c', '-wp', '-wp-rte', '-wp-model', job['model'], '-wp-prover', 'qed', '-wp-split']
    cmd += ['-wp-fct', job['fct']] if job.get('fct') else []
    cmd += ['-wp-prop', job['prop']] if job.get('prop') else []
    cmd += [*job.get('extra', []), f'-cpp-extra-args={job["cpp"]}', job['file']]
    start = time.time()
    with open(log, 'w', encoding='utf-8') as f:
        p = subprocess.Popen(cmd, cwd=root, stdout=f, stderr=subprocess.STDOUT, start_new_session=True)
        try:
            p.wait(timeout=LIMIT)
        except subprocess.TimeoutExpired:
            os.killpg(p.pid, signal.SIGKILL)
            p.wait()
            return f'stopped after {LIMIT // 60} minutes', time.time() - start
    with open(log, encoding='utf-8', errors='replace') as f:
        s = agreement.summary(f.read())
    return (s[1] if s else f'exit status {p.returncode}, no summary'), time.time() - start


def run(case, c, diff, tree, copy, into, agreement, doc_tables):
    """The lines for the notice, and the problems."""
    before = jobs(tree, agreement, doc_tables)
    after = {n: dict(j) for n, j in before.items()}
    for name, own in c['count'].items():
        after[name] = {**after.get(name, {'model': 'Typed+Cast', 'cpp': CC_CPP}), **own}
    files, lines, problems, held, off = touched(diff), [], [], 0, []
    work = [(n, side, j, root) for side, all_, root in (('base', before, tree), ('changed', after, copy))
            for n, j in all_.items() if reads(j, root) & files or n in c['count']]
    got = {}
    for side in ('base', 'changed'):
        os.makedirs(os.path.join(into, side), exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 1) as pool:
        todo = {pool.submit(count, n, j, root, os.path.join(into, side), agreement): (n, side)
                for n, side, j, root in work}
        for done in concurrent.futures.as_completed(todo):
            n, side = todo[done]
            got[n, side], seconds = done.result()
            print(f'    {n}, {side}: {got[n, side]}, {seconds:.0f} s', flush=True)
            if isinstance(got[n, side], str):
                problems.append(f'{case}: {n}, {side}: {got[n, side]}')
    for n in sorted({n for n, _ in got}):
        b, a = got.get((n, 'base')), got.get((n, 'changed'))
        if isinstance(b, int) and before[n]['pin'] is not None:
            held += b == before[n]['pin']
            off += [f'{n} {b}, pinned {before[n]["pin"]}'] if b != before[n]['pin'] else []
        lines.append(f'{n} {a}, new' if b is None else f'{n} {b} to {a}'
                     + (f' ({a - b:+d})' if isinstance(a, int) and isinstance(b, int) else ''))
    print('\n'.join('  ' + x for x in lines))
    return lines, f'the tree\'s own count is the pin\'s in {held} of {held + len(off)}' \
        + ('; not in ' + '; '.join(off) if off else ''), problems
