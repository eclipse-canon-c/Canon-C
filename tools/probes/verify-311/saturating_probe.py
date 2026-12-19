#!/usr/bin/env python3
"""
saturating_probe.py -- VERIFY-311's probe: WP on core/primitives/saturating.h,
measured in CI before a proof job pins it ('93, the author's choice of
2026-12-19: the header, its tests and its CBMC harnesses, with the proof
report-only; then its pins).

saturating.h's thirty functions each carry a contract, its behaviors
complete and disjoint. No unit of tools/agreement/agreement.py includes the
header, and this workspace has no WP: the probe proves it as its unit will,
as frama-c-checked proves checked.h, before any job pins a figure. Its unit,
frama-c-saturating, is that of the parts below: the header, WP's typed
model, -wp-rte, -wp-split, 120 s, and the core units' preprocessing,
agreement.py's CORE.

The parts, each a job of the probe's matrix in probes.yml:

  proof        Alt-Ergo, Z3 and CVC5 together, as a proof job runs them,
               its command a job's but -wp-report-json
  alt-ergo, z3, cvc5
               each prover alone, as 13 · Prover agreement runs a unit
               (agreement.py's run)
  smoke        WP's smoke tests, as 16 · Smoke tests runs them on a unit
               (smoke.py's one)

and report, which reads the three single-prover runs (their artifacts,
downloaded) and sorts the goals as 13 · Prover agreement sorts a unit's:
proved by WP itself, by all three provers alone, by two, by one, by none;
the one and two are the lines of the unit's pin file in
tools/agreement/pins/.

Each part posts its notices and prints each goal's result in the log.
GitHub reads a workflow command at the start of a line even behind
spaces, so the probe prints each line of a tool's output that would be one
behind "| ". It never fails on what it measures: a part fails only if its
WP gives no summary or no report, or is stopped at LIMIT; report fails
only if no part wrote a report.

The file steps, next to this script, names the parts that run; a part it
does not name posts that it did not run, and report that no part ran.
Without the file, every part runs. "named PART" prints run=true or
run=false, for the workflow to skip Frama-C's setup for a part not named,
and "named any" whether it names a part, for the report's download.

Each part's files go to saturating_out/PART/ in the directory it is run
from, which must be the repository's root.

    python3 tools/probes/verify-311/saturating_probe.py PART
    python3 tools/probes/verify-311/saturating_probe.py report [DIR]
    python3 tools/probes/verify-311/saturating_probe.py named PART|any
"""
import importlib.util
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import time

sys.dont_write_bytecode = True   # no __pycache__ beside agreement.py or smoke.py

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
STEPS = os.path.join(HERE, 'steps')
OUT = os.path.abspath('saturating_out')
UNIT = 'frama-c-saturating'
HEADER = 'core/primitives/saturating.h'
PROVERS = ['alt-ergo', 'z3', 'cvc5']
PARTS = ['proof'] + PROVERS + ['smoke']
CUT = 4000         # the runner cuts an annotation at 4096 characters
LIMIT = 230 * 60   # seconds: a WP run still going is stopped, and gives no data
GOAL = re.compile(r'^typed(?:_cast)?_(saturating_(?:add|sub|mul)_\w+?)_(.*)$')


def notice(title, msg):
    print(f'::notice title={title}::{msg[:CUT]}', flush=True)


def shown(text):
    """A tool's output in the log, none of its lines a workflow command."""
    for line in text.splitlines():
        print('| ' + line if line.lstrip().startswith(('::', '##[')) else line)
    sys.stdout.flush()


def grouped(head, items, sep='; '):
    """Texts "head: item; item ..." of at most CUT characters each."""
    texts, cur = [], []
    for n in items:
        if cur and len(f'{head}: ' + sep.join(cur + [n])) > CUT:
            texts.append(f'{head}: ' + sep.join(cur))
            cur = []
        cur.append(n)
    if cur:
        texts.append(f'{head}: ' + sep.join(cur))
    return texts


def enabled():
    """The parts the file steps names, or every part without it."""
    if not os.path.exists(STEPS):
        return list(PARTS)
    with open(STEPS) as f:
        return [w for line in f for w in line.split('#', 1)[0].split()]


def tool(name, path):
    spec = importlib.util.spec_from_file_location(name, os.path.join(ROOT, path))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def agreement_tool():
    """agreement.py, with the unit the header will be: its file, the typed
    model, as frama-c-checked's, and the core units' preprocessing."""
    ag = tool('agreement', 'tools/agreement/agreement.py')
    ag.UNITS[UNIT] = (HEADER, 'Typed', ag.CORE)
    return ag


def function_of(goal):
    m = GOAL.match(goal)
    return m.group(1) if m else None


def per_function(goals):
    """{function: [proved, total]} over the goals of saturating.h's functions."""
    out = {}
    for g, (ok, _) in goals.items():
        fn = function_of(g)
        if fn:
            c = out.setdefault(fn, [0, 0])
            c[0] += ok
            c[1] += 1
    return out


def wp(cmd, d):
    """Runs cmd from the repository's root, its output and report under d.
    Returns (code, text, minutes); code None if stopped at LIMIT."""
    os.makedirs(d, exist_ok=True)
    txt = os.path.join(d, 'wp.txt')
    print('\n=== ' + ' '.join(cmd), flush=True)
    start = time.time()
    with open(txt, 'w') as f:
        # A session of its own, so that a stop takes the provers with it.
        p = subprocess.Popen(cmd, cwd=ROOT, stdout=f, stderr=subprocess.STDOUT,
                             start_new_session=True)
        try:
            code = p.wait(timeout=LIMIT)
        except subprocess.TimeoutExpired:
            os.killpg(p.pid, signal.SIGKILL)
            p.wait()
            code = None
    with open(txt, errors='replace') as f:
        text = f.read()
    return code, text, (time.time() - start) / 60


def part_proof(ag):
    """The three provers together, as the unit's proof job will run them."""
    d = os.path.join(OUT, 'proof')
    rep = os.path.join(d, 'wp.json')
    _, _, cpp = ag.UNITS[UNIT]
    cmd = ['frama-c', '-wp', '-wp-rte',
           '-wp-prover', 'alt-ergo,z3,cvc5',
           '-wp-timeout', '120',
           '-wp-split',
           '-wp-report-json', rep,
           f'-cpp-extra-args={cpp}', HEADER]
    code, text, minutes = wp(cmd, d)
    s = ag.summary(text)
    if code is None or s is None or not os.path.exists(rep):
        shown('\n'.join(text.splitlines()[-40:]))
        why = f'stopped after {LIMIT // 60} minutes' if code is None else f'frama-c exit {code}, no summary or no report'
        sys.exit(f'::error title=saturating proof::{why}')
    goals, _ = ag.load(rep)
    verdicts = {v: len(re.findall(rf'^\[wp\] \[{v}\]', text, re.M))
                for v in ('Timeout', 'Unknown', 'Failed', 'Failure', 'Invalid', 'Stepout')}
    unproved = sorted(g for g, (ok, _) in goals.items() if not ok)
    line = re.search(r'^\[wp\] Proved goals:.*$', text, re.M)
    cats = '; '.join(f'{k} {v}' for k, v in s[2].items())
    fns = per_function(goals)
    msg = (f'{HEADER}, Alt-Ergo, Z3 and CVC5 together, as its proof job will run them: '
           f'"{line.group(0) if line else "no Proved goals line"}" ({cats}); WP\'s report: '
           f'{len(goals)} goals of {len(fns)} functions, {len(goals) - len(unproved)} proved; '
           f'not proved {len(unproved)}; verdicts other than Valid: '
           + ', '.join(f'{k} {v}' for k, v in verdicts.items() if v) + (' none' if not any(verdicts.values()) else '')
           + f'; frama-c exit {code}; {minutes:.1f} minutes')
    print(msg)
    notice('saturating proof', msg)
    for text_ in grouped('saturating proof, goals by function (proved/total)',
                         [f'{fn} {c[0]}/{c[1]}' for fn, c in sorted(fns.items())]):
        notice('saturating proof functions', text_)
    if unproved:
        for text_ in grouped('saturating proof, not proved', unproved, sep=' '):
            notice('saturating proof unproved', text_)
    print(f'\n--- each goal ({len(goals)}): proved, by ---')
    for g in sorted(goals):
        ok, succ = goals[g]
        print(f'{g} | {"proved" if ok else "NOT PROVED"} | '
              + ', '.join(f'{k} {v:.2f} s' for k, v in sorted(succ.items())))
    warnings = [x for x in text.splitlines() if 'warning' in x.lower()]
    if warnings:
        print(f'--- WP\'s warnings ({len(warnings)}) ---')
        shown('\n'.join(warnings[:200]))
    with open(os.path.join(d, 'summary.json'), 'w') as f:
        json.dump({'summary': [s[0], s[1], s[2]], 'minutes': round(minutes, 1),
                   'verdicts': verdicts, 'unproved': unproved, 'functions': fns}, f, indent=1)
    return 0


def part_prover(ag, prover):
    """One prover alone, as 13 · Prover agreement runs a unit, from the
    repository's root: its files agree_UNIT_PROVER.txt and .json, moved
    then to saturating_out/PROVER/."""
    d = os.path.join(OUT, prover)
    os.makedirs(d, exist_ok=True)
    os.environ['AGREE_SECONDS'] = str(LIMIT)
    code = ag.run(UNIT, prover)
    for ext in ('.txt', '.json'):
        f = ag.stem(UNIT, prover) + ext
        if os.path.exists(f):
            shutil.move(f, os.path.join(d, f))
    return code


def part_smoke(ag):
    """WP's smoke tests on the unit, as 16 · Smoke tests runs them."""
    sm = tool('smoke', 'tools/smoke/smoke.py')
    sm.OUT = os.path.join(OUT, 'smoke')
    try:
        _, _, data = sm.one(ag, UNIT)
    except RuntimeError as e:
        sys.exit(f'::error title=saturating smoke::{e}')
    failed = data['failed']
    msg = (f'{HEADER}, WP\'s smoke tests as 16 · Smoke tests runs them on a unit: '
           f'{data["tests"]} smoke tests, {data["tests"] - len(failed) - len(data["other"])} passed, '
           f'{len(failed)} failed, {len(data["other"])} with no result; '
           f'the pins as measured: ' + (', '.join(f'{k} {v}' for k, v in sorted(data['pins'].items())) or 'none')
           + f'; {data["minutes"]:.1f} minutes')
    print(msg)
    notice('saturating smoke', msg)
    return 0


def report(where):
    """The three single-prover runs, sorted as agreement.py sorts a unit's goals."""
    ag = agreement_tool()
    if not any(p in enabled() for p in PROVERS):
        notice('saturating report', f'not run: {os.path.relpath(STEPS, ROOT)} names no prover part')
        return 0
    runs = ag.collect(where, UNIT)
    if UNIT not in runs:
        print(f'::error title=saturating report::no report of {UNIT} under {where}')
        return 1
    have = runs[UNIT]
    msg, o = ag.unit_line(UNIT, have)
    notice('saturating report', msg)
    pins = []
    for k, v in o['one'].items():
        pins += [f'one {k} {g}' for g in sorted(v)]
    for k, v in sorted(o['two'].items()):
        pins += [f'two {k} {g}' for g in sorted(v)]
    for g, ts in sorted(o['slow'].items()):
        pins += [f'slow {"+".join(sorted(ts))} {g}']
    for text_ in grouped(f'saturating report, the pin file\'s lines as measured ({len(pins)})',
                         pins or ['none']):
        notice('saturating report pins', text_)
    if o['none']:
        for text_ in grouped(f'saturating report, proved by no prover alone ({len(o["none"])})',
                             sorted(o['none']), sep=' '):
            notice('saturating report none', text_)
    print('\n--- the pin file\'s lines as measured ---')
    print('\n'.join(pins) or 'none')
    print(f'--- proved by no prover alone ({len(o["none"])}) ---')
    print('\n'.join(sorted(o['none'])) or 'none')
    return 0


def main(argv):
    if len(argv) == 3 and argv[1] == 'named' and argv[2] in PARTS + ['any']:
        named = enabled() if argv[2] == 'any' else [p for p in enabled() if p == argv[2]]
        print(f'run={"true" if named else "false"}')
        return 0
    if len(argv) in (2, 3) and argv[1] == 'report':
        return report(argv[2] if len(argv) == 3 else OUT)
    if len(argv) != 2 or argv[1] not in PARTS:
        print(__doc__)
        return 2
    part = argv[1]
    if part not in enabled():
        notice(f'saturating {part}', f'{part}: not run; {os.path.relpath(STEPS, ROOT)} names '
                                     f'{" ".join(enabled()) or "no part"}')
        return 0
    if shutil.which('frama-c') is None:
        sys.exit(f'::error title=saturating {part}::frama-c not found')
    os.makedirs(OUT, exist_ok=True)
    ag = agreement_tool()
    if part == 'proof':
        return part_proof(ag)
    if part == 'smoke':
        return part_smoke(ag)
    return part_prover(ag, part)


if __name__ == '__main__':
    sys.exit(main(sys.argv))
