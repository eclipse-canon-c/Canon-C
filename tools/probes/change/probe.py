#!/usr/bin/env python3
"""
probe.py -- what a change of the library does to its proofs, measured in a
copy before the change is made (VERIFY-360).

A change of a contract, or of a function that has one, moves pins that WP
alone can give: how many goals a unit has, which are proved, and which
provers prove each. This runs WP on the functions a change touches, as the
tree has them and as a copy has them with the change, so that the change
can bring its pins with it, as VERIFY-186's probe did for VERIFY-187 and
VERIFY-354's for VERIFY-356.

    python3 tools/probes/change/probe.py cases
        prints cases=["CASE", ...], the cases that the file steps next to
        this script names, or cases=["none"], for the workflow, which gives
        each a job of its own.

    python3 tools/probes/change/probe.py run [CASE...]
        Each case named, or each that steps names, from cases.json; "none"
        only says that nothing ran. A case has: its unit, one of
        tools/agreement/agreement.py's, whose command it takes, with a
        "file" or "cpp" of its own in place of the unit's where it gives
        one; its functions, in the tree ("base") and in the copy
        ("changed"); and its change, CASE.diff, or another case's where
        "diff" names it, applied with patch -p1 to a copy of core/,
        semantics/, data/, algo/, util/ and vmacros/vdrivers/. "changed" may be
        "@lemma" alone: the file's lemmas (VERIFY-401); or lemmas by name, each
        with "@" before it (VERIFY-423). "machdep" is a machine model of
        tools/machdeps/ in place of x86_64, as 10 · Machine models has it, and
        "alone": false leaves out the provers' runs alone, which only a unit's
        pins at x86_64 need (VERIFY-423). "options" are options of
        WP's that the copy runs with; where "diff" is empty they are the
        whole change (VERIFY-387), or the case's own "cpp" is (VERIFY-404).
        With -wp-smoke-tests among them, the smoke tests that WP fails are
        named, as 16 · Smoke tests reads them (VERIFY-424).
        A case with "count" is none of this: count.py, here, counts the goals
        of each proof job that reads what the diff changes (VERIFY-420).

        Each side runs once with the unit's three provers, and with "alone"
        in steps, three times more, each prover alone, as 13 · Prover
        agreement runs a unit. The log has each side's summary, its goals by
        class, the goals new in the copy, gone from it and changed in class,
        and the text WP prints of each goal that no prover proves. A notice
        for each case says what the change adds to a unit that holds the
        functions; a second one names the goals that are not proved by all
        three provers. Each run is stopped after 60 minutes.

    python3 tools/probes/change/probe.py check
        Each case's unit, functions and diff are there, and a diff that
        steps names applies. Needs no Frama-C.

It scores nothing, and fails only where a run gives no summary or no
report, or is stopped, or a copy cannot be made.
"""
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'agreement'))
import agreement  # noqa: E402  (the units' commands, and WP's report)
sys.path.insert(0, HERE)
import count as counter  # noqa: E402

STEPS = os.path.join(HERE, 'steps')
CASES = os.path.join(HERE, 'cases.json')
OUT = os.path.abspath('change_out')
COPIED = ('core', 'semantics', 'data', 'algo', 'util', 'vmacros/vdrivers')
PROVERS = agreement.PROVERS
SLOW = agreement.SLOW
LIMIT = 60 * 60       # seconds a run
LEMMAS = '@lemma'     # in place of functions: the lemmas that the file holds
# what a model's jobs add to its -machdep (machdeps.yml)
MACHDEP_OPTIONS = {'cortex_m4': ['-enums', 'gcc-short-enums']}
CUT = 3800            # the runner cuts an annotation at 4096 characters
PRINTED = 60          # lines of an unproved goal's text


def notice(title, msg):
    msg = msg if len(msg) <= CUT else msg[:CUT - 8] + ' [cut]'
    esc = msg.replace('%', '%25').replace('\r', '%0D').replace('\n', '%0A')
    print(f'::notice title={title}::{esc}', flush=True)


def words():
    with open(STEPS, encoding='utf-8') as f:
        return [w for line in f for w in line.split('#', 1)[0].split()]


def cases():
    with open(CASES, encoding='utf-8') as f:
        return json.load(f)


def named():
    """The cases that steps names, in its order."""
    have = cases()
    return [w for w in words() if w in have]


def diff_of(case):
    """The case's diff: its own, or the one it names; None where it has none."""
    name = cases()[case].get('diff', case)
    return os.path.join(HERE, name + '.diff') if name else None


def copy_with(case, into):
    """The files a unit reads, with the case's diff, under into."""
    for d in COPIED:
        shutil.copytree(os.path.join(ROOT, d), os.path.join(into, d))
    if diff_of(case) is None:
        return
    p = subprocess.run(['patch', '-p1', '-s', '-d', into, '-i', diff_of(case)],
                       capture_output=True, text=True)
    if p.returncode != 0:
        raise RuntimeError(f'{os.path.basename(diff_of(case))} does not apply: '
                           f'{(p.stdout + p.stderr).strip()}')


def machdep(name):
    return os.path.join(ROOT, 'tools', 'machdeps', f'machdep_{name}.yaml')


def wp(c, functions, root, into, prover=None, options=()):
    """WP on the functions of the case's unit, from root: {summary, categories,
    goals: name -> (passed, provers' times), unproved, printed}, or a
    string that says what went wrong."""
    unit = c['unit']
    path, model, cpp = agreement.UNITS[unit]
    path, cpp = c.get('file', path), c.get('cpp', cpp)
    os.makedirs(into, exist_ok=True)
    log, report = os.path.join(into, 'wp.txt'), os.path.join(into, 'goals.json')
    cmd = ['frama-c', '-wp', '-wp-rte', '-wp-model', model,
           '-wp-prover', prover or ','.join(PROVERS), '-wp-timeout', '120', '-wp-split']
    # WP proves no lemma where -wp-fct names functions
    cmd += ['-wp-prop', LEMMAS] if functions == [LEMMAS] \
        else ['-wp-prop', ','.join(f[1:] for f in functions)] if functions[0].startswith('@') \
        else ['-wp-fct', ','.join(functions)]
    if 'machdep' in c:
        cmd += ['-machdep', machdep(c['machdep']), *MACHDEP_OPTIONS.get(c['machdep'], [])]
    cmd += [] if prover else ['-wp-print']
    cmd += ['-wp-report-json', report, *agreement.EXTRA.get(unit, []), *options,
            f'-cpp-extra-args={cpp}', path]
    print('    ' + ' '.join(cmd), flush=True)
    start = time.time()
    with open(log, 'w', encoding='utf-8') as f:
        p = subprocess.Popen(cmd, cwd=root, stdout=f, stderr=subprocess.STDOUT,
                             start_new_session=True)
        try:
            status = p.wait(timeout=LIMIT)
        except subprocess.TimeoutExpired:
            os.killpg(p.pid, signal.SIGKILL)
            p.wait()
            return f'stopped after {LIMIT // 60} minutes'
    with open(log, encoding='utf-8', errors='replace') as f:
        text = f.read()
    s = agreement.summary(text)
    print(f'    exit status {status}, {time.time() - start:.0f} s, summary '
          + (f'{s[0]} / {s[1]}' if s else 'none'), flush=True)
    if s is None or not os.path.exists(report):
        print('\n'.join('    | ' + line for line in text.splitlines()[-25:]))
        return f'exit status {status}, no summary or no report'
    goals, _ = agreement.load(report)
    return {'summary': (s[0], s[1]), 'categories': s[2], 'goals': goals,
            'bad': re.findall(r'^\[wp\] \[(?:Failed|Failure|Invalid|Stepout)\] (?:Goal )?(\S+)',
                              text, re.M),
            'text': text}


def printed(text):
    """title -> the text WP prints of a goal, for those whose provers it
    says all give up."""
    out, cur, title = {}, None, None
    for line in text.split('\n'):
        if title is not None and cur is None:
            title += ' ' + line.strip()
            if title.endswith(':'):
                cur = []
            continue
        m = re.match(r'^Goal (.*)$', line)
        if m:
            title = m.group(1).rstrip()
            cur = [] if title.endswith(':') else None
            continue
        if cur is not None:
            if re.match(r'^-{20,}$', line):
                said = [re.sub(r'\s+', ' ', x.strip()) for x in cur
                        if re.match(r'^\s*Prover .* returns ', x)]
                if said and not any('returns Valid' in x for x in said):
                    out[title.rstrip(':')] = cur
                title, cur = None, None
            else:
                cur.append(line)
    return out


def classes(alone):
    """goal -> its class, as the agreement sorts them, and the slow proofs."""
    cls, slow = {}, {}
    for g in sorted(set().union(*[set(x) for x in alone.values()])):
        smt, by_wp = {}, False
        for prover, goals in alone.items():
            ok, succ = goals.get(g, (False, {}))
            name = agreement.NAMES[prover]
            if ok and name in succ:
                smt[name] = succ[name]
            elif ok:
                by_wp = True
        names = '+'.join(sorted(smt))
        cls[g] = ('three' if len(smt) == 3 else f'two {names}' if len(smt) == 2
                  else f'one {names}' if len(smt) == 1 else 'wp' if by_wp else 'none')
        over = {n: t for n, t in smt.items() if t > SLOW}
        if over:
            slow[g] = over
    return cls, slow


def smoke_tests(report):
    """How many smoke tests a report has, and the names of those that WP fails:
    a prover proved \\false there, which the report calls valid (tools/smoke/smoke.py)."""
    with open(report, encoding='utf-8') as f:
        data = json.loads(re.sub(r'(\d)\.(?=\s*[,}\]])', r'\1.0', f.read()))
    tests = {str(x.get('goal')): str(x.get('verdict', '')).lower() for x in data
             if isinstance(x, dict) and '_wp_smoke_' in str(x.get('goal', ''))}
    return len(tests), sorted(g for g, v in tests.items() if v == 'valid')


def side(case, what, c, functions, root, alone, problems):
    into = os.path.join(OUT, case, what)
    options = c.get('options', []) if what == 'changed' else []
    print(f'\n=== {case}, {what}: {", ".join(functions)}' + ''.join(f' {o}' for o in options), flush=True)
    got = wp(c, functions, root, into, options=options)
    if isinstance(got, str):
        problems.append(f'{case}, {what}: {got}')
        return None
    if got['bad']:
        print('  Failed, Invalid or Stepout: ' + ' '.join(got['bad']))
    if '-wp-smoke-tests' in options:
        tests, dead = smoke_tests(os.path.join(into, 'goals.json'))
        notice(f'change {case} smoke', f'{case}: {tests} smoke tests, of which WP fails {len(dead)}: '
               + (' '.join(dead) or 'none'))
    for g, (ok, times) in sorted(got['goals'].items()):
        if ok and times and min(times.values()) > SLOW:
            print(f'  the three together, over {SLOW:.0f} s: {g}: '
                  + ', '.join(f'{n} {t:.0f} s' for n, t in sorted(times.items())))
    by = {}
    if alone:
        for prover in PROVERS:
            one = wp(c, functions, root, os.path.join(into, prover), prover, options)
            if isinstance(one, str):
                problems.append(f'{case}, {what}, {prover} alone: {one}')
                return got
            by[prover] = one['goals']
        got['classes'], got['slow'] = classes(by)
    else:
        got['classes'] = {g: 'proved' if ok else 'none' for g, (ok, _) in got['goals'].items()}
        got['slow'] = {}
    count = {}
    for c in got['classes'].values():
        count[c] = count.get(c, 0) + 1
    got['count'] = count
    print('  ' + ', '.join(f'{k} {v}' for k, v in sorted(got['categories'].items())))
    print('  classes: ' + ', '.join(f'{k} {v}' for k, v in sorted(count.items())))
    for c in sorted(count):
        if c not in ('wp', 'three', 'proved'):
            print(f'  {c}: ' + ' '.join(g for g, x in sorted(got['classes'].items()) if x == c))
    for g, t in sorted(got['slow'].items()):
        print(f'  over {SLOW:.0f} s: {g}: ' + ', '.join(f'{n} {s:.0f} s' for n, s in sorted(t.items())))
    for title, body in printed(got['text']).items():
        print(f'  --- not proved: {title}')
        print('\n'.join('    | ' + line for line in body[:PRINTED]))
    return got


def count_goals(case, c, problems):
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import doc_tables
    print(f'\n=== {case}: {c["what"]}', flush=True)
    with tempfile.TemporaryDirectory() as d:
        root = os.path.join(d, 'tree')
        try:
            copy_with(case, root)
            lines, control, bad = counter.run(case, c, diff_of(case), ROOT, root, os.path.join(OUT, case),
                                              agreement, doc_tables)
        except (OSError, RuntimeError) as e:
            problems.append(f'{case}: {e}')
            return
    problems += bad
    print('  ' + control)
    notice(f'change {case}', f'{case}, {c["what"]}: ' + '; '.join(lines) + '. ' + control)


def run(which):
    problems, w = [], words()
    which = which or named() or ['none']
    if which == ['none']:
        notice('change probe', 'not run: tools/probes/change/steps names no case')
        return 0
    for case in which:
        c = cases()[case]
        if 'count' in c:
            count_goals(case, c, problems)
            continue
        base = changed = None
        alone = 'alone' in w and c.get('alone', True)
        if c['base']:
            base = side(case, 'base', c, c['base'], ROOT, alone, problems)
        with tempfile.TemporaryDirectory() as d:
            root = os.path.join(d, 'tree')
            try:
                copy_with(case, root)
            except (OSError, RuntimeError) as e:
                problems.append(f'{case}: {e}')
                continue
            changed = side(case, 'changed', c, c['changed'], root, alone, problems)
        if changed is None or (c['base'] and base is None):
            continue
        p0, t0 = base['summary'] if base else (0, 0)
        p1, t1 = changed['summary']
        old, new = (base['classes'] if base else {}), changed['classes']
        come, gone = sorted(set(new) - set(old)), sorted(set(old) - set(new))
        moved = sorted(g for g in set(old) & set(new) if old[g] != new[g])
        print(f'\n  {case}: {p0} / {t0} to {p1} / {t1}; {len(come)} new, {len(gone)} gone, '
              f'{len(moved)} of another class')
        for what, names in (('new', come), ('gone', gone)):
            print(f'  {what}: ' + (' '.join(f'{g} ({(new if what == "new" else old)[g]})'
                                            for g in names) or 'none'))
        print('  another class: ' + (' '.join(f'{g} ({old[g]} to {new[g]})' for g in moved) or 'none'))
        unproved = [g for g, x in sorted(new.items()) if x == 'none']
        notice(f'change {case}',
               f'{case}, {c["what"]}: in {c.get("file", c["unit"])}, {", ".join(c["changed"])}: proved {p1} / {t1}'
               + (f', and {p0} / {t0} before: {p1 - p0:+d} / {t1 - t0:+d}' if base else '')
               + f'; {len(come)} goals new, {len(gone)} gone, {len(moved)} of another class; not proved '
               + (f'{len(unproved)}: ' + ' '.join(unproved) if unproved else 'none')
               + ('; Failed, Invalid or Stepout: ' + ' '.join(changed['bad']) if changed['bad'] else ''))
        rows = [f'{k}: ' + ' '.join(g for g, x in sorted(new.items()) if x == k)
                for k in sorted(changed['count']) if k not in ('wp', 'three', 'proved', 'none')]
        if rows:
            notice(f'change {case} provers', '\n'.join(rows))
    for p in problems:
        print(f'::error title=change probe::{p}')
    return 1 if problems else 0


def check():
    have, bad = cases(), []
    for case, c in have.items():
        if c.get('unit') not in agreement.UNITS:
            bad.append(f'{case}: {c.get("unit")} is not a unit of tools/agreement/agreement.py')
        if not c.get('changed') or 'base' not in c or not c.get('what') or not c.get('record'):
            bad.append(f'{case}: record, what, base and changed must be given')
        if diff_of(case) is None and not c.get('options') and not c.get('cpp'):
            bad.append(f'{case}: neither a diff nor an option nor flags of its own')
        elif diff_of(case) is not None and not os.path.exists(diff_of(case)):
            bad.append(f'{case}: no {os.path.basename(diff_of(case))}')
        if 'machdep' in c and not os.path.exists(machdep(c['machdep'])):
            bad.append(f'{case}: tools/machdeps/ has no model {c["machdep"]}')
    for w in words():
        if w not in have and w not in ('alone', 'none'):
            bad.append(f'steps: {w} is no case')
    for case in named():
        with tempfile.TemporaryDirectory() as d:
            try:
                copy_with(case, os.path.join(d, 'tree'))
                for job, own in have[case].get('count', {}).items():
                    if not os.path.exists(os.path.join(d, 'tree', own.get('file', ''))):
                        bad.append(f'{case}: {job} has no {own["file"]}')
            except (OSError, RuntimeError) as e:
                bad.append(f'{case}: {e}')
    for b in bad:
        print('  ' + b)
    print(f'change probe: {len(have)} case(s), {len(named())} named by steps; {len(bad)} problem(s)')
    return 1 if bad else 0


def main(argv):
    if argv == ['cases']:
        print('cases=' + json.dumps(named() or ['none']))
        return 0
    if argv[:1] == ['run'] and all(a in cases() or a == 'none' for a in argv[1:]):
        return run(argv[1:])
    if argv == ['check']:
        return check()
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
