#!/usr/bin/env python3
"""
hmframe_probe.py -- VERIFY-184's probe (to-do item '35): the text of the
four frame goals of frama-c-hashmap that no prover proves, and one
candidate repair.

The goals, as the proof job pins them:

    typed_cast_hashmap_insert_assigns_exit_part10
    typed_cast_hashmap_insert_assigns_normal_part18
    typed_cast_hashmap_remove_assigns_exit_part12
    typed_cast_hashmap_remove_assigns_normal_part022

Each is a part of the frame `assigns map->len, map->slots[0 ..
map->capacity - 1]` of hashmap_insert or hashmap_remove, on the normal
exit or on an exit through a call. The job's log prints their names, not
their text. VERIFY-175 placed them, by WP's source, as the check of a loop's
`loop assigns` against the function's frame: insert's probe loop and
remove's shift loop, the two loops that name the slots through
map->capacity, a field of the map, where empty_slots_'s proved loop names
them through its parameter.

    python3 tools/probes/verify-184/hmframe_probe.py named
        prints run=true or run=false, from the file steps next to this
        script, for the workflow to skip Frama-C's setup when it says no.

    python3 tools/probes/verify-184/hmframe_probe.py run DRIVER
        DRIVER is vmacros/vdrivers/hashmap_verify.h, the unit's file. Runs
        WP as frama-c-hashmap does (Typed+Cast, -wp-rte, -wp-split,
        Alt-Ergo, Z3 and CVC5 at 120 s, its preprocessing under -CC), on
        hashmap_insert and hashmap_remove alone (-wp-fct), with -wp-print,
        twice:

          C  the tree as committed, on the two functions' frames
             (-wp-prop=@assigns);
          A  a copy of what the unit reads, core/, semantics/, data/ and
             DRIVER, under hmframe_out/A/tree, in which each of the two
             loops states too that map->capacity and map->slots keep their
             values at the function's entry, on the frames and the loop
             invariants (-wp-prop=@assigns,@invariant).

        A runs in the copy, with C's arguments: Frama-C's preprocessing
        puts its own `-I .` before the arguments it is given, so an -I to
        the copy would lose to the tree's own data/. A run with -wp-prop
        that exits with an error, or gives no summary or no goal, runs
        again without it, on every goal of the two functions. Each run is
        stopped after 60 minutes. Each run's files go to hmframe_out/C and
        hmframe_out/A.

        WP 29 prints a goal's title, "Assigns ... in 'f' (k/n)", and not
        its name. A printed frame goal is paired with part k of the frame
        goal of f, normal or exit, whose parts in the per-goal report
        number n; where both number n, by the order of the two lists, if
        that order agrees with every other pairing. Where WP prints a
        goal's provers, their result is checked against its name's verdict;
        for one of the four not paired, or paired against that check, every
        printed frame goal with its part number is shown. The log gets each
        run's summary, the goals not proved, each function's printed frame
        goals with their names, and the full text of the goals paired with
        the four; in A, the goals of the lines it adds as well. Four
        notices give the same, cut. Report-only: it scores nothing, and
        exits 1 only if a run gives no summary or no per-goal report, or is
        stopped at its limit, or A's copy cannot be made.

Run from the repository's root, with frama-c on PATH.
"""
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
STEPS = os.path.join(HERE, 'steps')
OUT = 'hmframe_out'
FUNCS = ['hashmap_insert', 'hashmap_remove']
P = 'typed_cast_'
TARGETS = {'hashmap_insert': [('exit', 10), ('normal', 18)],
           'hashmap_remove': [('exit', 12), ('normal', 22)]}
NAMES = {'hashmap_insert': ['hashmap_insert_assigns_exit_part10',
                            'hashmap_insert_assigns_normal_part18'],
         'hashmap_remove': ['hashmap_remove_assigns_exit_part12',
                            'hashmap_remove_assigns_normal_part022']}
CPP = '-CC -I core/primitives -I core -I semantics -I data -I . -DCANON_NO_REQUIRE -DNDEBUG'
COPIED = ['core', 'semantics', 'data']
IMPL = 'data/hashmap/hashmap_impl.h'
# The two loops, by their `loop assigns`, as hashmap_impl.h has them.
LOOPS = ['    loop assigns i, probe_idx, psl, incoming, map->slots[0 .. map->capacity - 1];\n',
         '    loop assigns i, curr, map->slots[0 .. map->capacity - 1];\n']
ADDED = ['    loop invariant map->capacity == \\at(map->capacity, Pre);\n',
         '    loop invariant map->slots == \\at(map->slots, Pre);\n']
LIMIT = 60 * 60     # seconds a run
CUT = 3800          # the runner cuts an annotation at 4096 characters


def notice(title, msg):
    msg = msg if len(msg) <= CUT else msg[:CUT - 8] + ' [cut]'
    esc = msg.replace('%', '%25').replace('\r', '%0D').replace('\n', '%0A')
    print(f'::notice title={title}::{esc}', flush=True)


def shown(line):
    """A line of WP's output in the log, never a workflow command."""
    print('| ' + line if line.lstrip().startswith(('::', '##[')) else line)


def enabled():
    if not os.path.exists(STEPS):
        return True
    with open(STEPS) as f:
        words = [w for line in f for w in line.split('#', 1)[0].split()]
    return 'run' in words


def short(g):
    return g[len(P):] if g.startswith(P) else g


def load_json(path):
    try:
        with open(path) as fh:
            text = fh.read()
    except OSError:
        return None
    try:
        # WP 29 prints a float such as 0.0 as "0.", which json rejects.
        return json.loads(re.sub(r'(\d)\.(?=\s*[,}\]])', r'\1.0', text))
    except ValueError as e:
        print(f'{path} did not parse: {e}')
        return None


def make_copy(driver):
    """hmframe_out/A/tree: what the unit reads, the two loops' invariants
    added to its hashmap_impl.h. Returns the added lines' numbers there."""
    root = os.path.join(OUT, 'A', 'tree')
    if os.path.isdir(root):
        shutil.rmtree(root)
    for d in COPIED:
        shutil.copytree(d, os.path.join(root, d))
    os.makedirs(os.path.dirname(os.path.join(root, driver)), exist_ok=True)
    shutil.copy2(driver, os.path.join(root, driver))
    path = os.path.join(root, IMPL)
    with open(path) as f:
        text = f.read()
    for loop in LOOPS:
        if text.count(loop) != 1:
            raise RuntimeError(f'{IMPL}: the loop annotation "{loop.strip()}" occurs '
                               f'{text.count(loop)} times, not once')
        text = text.replace(loop, ''.join(ADDED) + loop)
    with open(path, 'w') as f:
        f.write(text)
    lines = text.split('\n')
    added = [i for i, line in enumerate(lines, 1) if line + '\n' in ADDED]
    print(f'A: {path}, with before each of the two loops\' `loop assigns`:')
    for line in ADDED:
        print('    ' + line.strip())
    print(f'A: the added lines are {", ".join(map(str, added))} of its {IMPL}')
    return root, added


def command(driver, props, goals):
    cmd = ['frama-c', '-wp', '-wp-rte',
           '-wp-model', 'Typed+Cast',
           '-wp-prover', 'alt-ergo,z3,cvc5',
           '-wp-timeout', '120',
           '-wp-split',
           '-wp-fct', ','.join(FUNCS)]
    if props:
        cmd.append('-wp-prop=' + props)
    return cmd + ['-wp-print', '-wp-report-json', goals, '-cpp-extra-args=' + CPP, driver]


def wp(run, root, driver, props):
    d = os.path.abspath(os.path.join(OUT, run))
    os.makedirs(d, exist_ok=True)
    log, goals = os.path.join(d, 'wp.txt'), os.path.join(d, 'goals.json')
    data = None
    for attempt in ([props, None] if props else [None]):
        for stale in (log, goals):
            if os.path.exists(stale):
                os.remove(stale)
        cmd = command(driver, attempt, goals)
        print(f'\n=== {run}, in {root}: ' + ' '.join(cmd), flush=True)
        start, stopped = time.time(), False
        with open(log, 'w') as fh:
            p = subprocess.Popen(cmd, cwd=root, stdout=fh, stderr=subprocess.STDOUT,
                                 start_new_session=True)
            try:
                status = p.wait(timeout=LIMIT)
            except subprocess.TimeoutExpired:
                os.killpg(p.pid, signal.SIGKILL)
                p.wait()
                status, stopped = None, True
        print(f'    exit status {status}' + (' (stopped at the limit)' if stopped else '')
              + f', {time.time() - start:.0f} s', flush=True)
        data = read(log, goals)
        data.update(used=attempt, status=status, stopped=stopped)
        if stopped or attempt is None or (status == 0 and data['total']):
            return data
        print(f'    {run}: with -wp-prop={attempt}, exit status {status} and summary '
              f'{data["summary"]}; again on every goal of the two functions', flush=True)
        for line in data['lines'][-15:]:
            shown('    ' + line)
    return data


def read(log, goals):
    with open(log, errors='replace') as fh:
        lines = fh.read().split('\n')
    data = {'summary': None, 'total': 0, 'unproved': [], 'bad': [], 'printed': [], 'lines': lines}
    for line in lines:
        m = re.match(r'^\[wp\] Proved goals:\s*(\d+)\s*/\s*(\d+)', line)
        if m:
            data['summary'], data['total'] = f'{m.group(1)} / {m.group(2)}', int(m.group(2))
        m = re.match(r'^\[wp\] \[(Timeout|Unknown)\] (?:Goal )?(typed_\S+)', line)
        if m:
            data['unproved'].append(m.group(2))
        m = re.match(r'^\[wp\] \[(Failed|Failure|Invalid|Stepout)\] (?:Goal )?(typed_\S+)', line)
        if m:
            data['bad'].append(f'{m.group(1)} {m.group(2)}')
    # The printed goals: "Goal <title>:", the title wrapped onto the next
    # line where it is long, then the goal up to a line of dashes (WP 29,
    # as the count probe of VERIFY-040 read it).
    cur, title = None, None
    for line in lines:
        if title is not None:
            title += ' ' + line.strip()
            if title.endswith(':'):
                cur = {'title': title[:-1].strip(), 'body': []}
                data['printed'].append(cur)
                title = None
            continue
        m = re.match(r'^Goal (.*)$', line)
        if m:
            title = m.group(1).rstrip()
            if title.endswith(':'):
                cur = {'title': title[:-1].strip(), 'body': []}
                data['printed'].append(cur)
                title = None
            continue
        if cur is not None:
            if re.match(r'^-{20,}$', line):
                cur = None
            else:
                cur['body'].append(line)
    rep = load_json(goals)
    data['report'] = rep if isinstance(rep, list) else None
    return data


def effect(g):
    return next((l.strip() for l in g['body']
                 if re.match(r'^\s*(Call Effect|Call Result|Effect|Stmt|Loop|Exit)', l)), '')


def provers(g):
    """What the printed goal says of its provers, where WP prints it."""
    found = [re.sub(r'\s+', ' ', l.strip()) for l in g['body']
             if re.match(r'^\s*Prover .* returns ', l)]
    return '; '.join(found)


def conclusion(g):
    """From "Prove:", up to four lines, without the provers' lines."""
    body = [l for l in g['body'] if not re.match(r'^\s*Prover .* returns ', l)]
    for i, l in enumerate(body):
        if l.startswith('Prove:'):
            return ' '.join(x.strip() for x in body[i:i + 4] if x.strip())
    return ' '.join(x.strip() for x in body if x.strip())[:300]


def part(g):
    m = re.search(r'\((\d+)/(\d+)\)$', g['title'])
    return (int(m.group(1)), int(m.group(2))) if m else (None, None)


def frame_goals(data, f):
    """f's printed frame goals: "Assigns (file F, line L) in 'f' (k/n)", the
    default behaviour's; a behaviour's is "Assigns for 'b' (...)", and a
    loop's "Loop assigns (...)", with no function (VERIFY-040's notices)."""
    return [g for g in data['printed']
            if g['title'].startswith('Assigns (') and f"in '{f}'" in g['title']]


def frame_names(data, f):
    """The per-goal report's frame goals of f, in its order:
    (name, verdict, path, part)."""
    rx = re.compile('^' + re.escape(P + f) + r'_assigns_(normal|exit)(?:_part(\d+))?$')
    out = []
    for e in data['report'] or []:
        if isinstance(e, dict):
            m = rx.match(str(e.get('goal', '')))
            if m:
                out.append((e['goal'], str(e.get('verdict', '')).lower(), m.group(1),
                            int(m.group(2)) if m.group(2) else None))
    return out


def printed_verdict(g):
    """valid if a printed prover line says Valid, else the first line's word."""
    words = [m.group(1).lower() for m in
             (re.match(r'^\s*Prover .* returns (\w+)', l) for l in g['body']) if m]
    return ('valid' if 'valid' in words else words[0]) if words else None


def pair(gs, names):
    """Each printed frame goal's (name, verdict, how), or None; and a summary.
    A goal pairs by part and count where one path has part k of n parts;
    the rest by order, if the two lists are as long and the order agrees
    with every pairing by part. Where WP prints a goal's provers, its own
    result is checked against its name's verdict, valid or not."""
    count = {}
    for _, _, path, _ in names:
        count[path] = count.get(path, 0) + 1
    by = {(path, k): (n, v) for n, v, path, k in names}
    paired = []
    for g in gs:
        k, total = part(g)
        paths = [p for p in ('normal', 'exit')
                 if (p, k) in by and (k is None or count.get(p) == total)]
        paired.append(by[(paths[0], k)] + ('part',) if len(paths) == 1 else None)
    how = f'{sum(p is not None for p in paired)} of {len(gs)} by part and count'
    if len(gs) == len(names):
        if all(p is None or p[0] == names[i][0] for i, p in enumerate(paired)):
            filled = sum(p is None for p in paired)
            paired = [p if p is not None else (names[i][0], names[i][1], 'order')
                      for i, p in enumerate(paired)]
            how += f'; the two orders agree, {filled} more by order'
        else:
            how += '; the two orders disagree'
    else:
        how += f'; the report names {len(names)}'
    checked = [(printed_verdict(g), p[1]) for g, p in zip(gs, paired)
               if p and printed_verdict(g)]
    wrong = sum((a == 'valid') != (b == 'valid') for a, b in checked)
    how += (f'; WP printed the provers of {len(checked)}, whose results '
            + ('agree with their names\' verdicts' if not wrong
               else f'contradict their names\' verdicts in {wrong}')
            if checked else '; WP printed no prover\'s result')
    return paired, how


def line_of(g, f):
    return (f'{g["title"]} | {effect(g) or "-"} | {provers(g) or "-"} | '
            f'{conclusion(g)[:600]}')


def show_run(run, data):
    used = data['used']
    print(f'\n##### {run}: summary {data["summary"]}; selection: '
          + (f'-wp-prop={used}' if used else 'every goal of the two functions'))
    unp = [n for n in data['unproved'] if any(n.startswith(P + f + '_') for f in FUNCS)]
    print(f'{run}: goals of {", ".join(FUNCS)} not proved: {len(unp)}')
    for n in unp:
        print('    ' + short(n))
    if data['bad']:
        print(f'{run}: Failed, Invalid or Stepout: ' + '; '.join(data['bad']))
    verdicts = {}
    for e in data['report'] or []:
        if isinstance(e, dict) and 'goal' in e:
            verdicts.setdefault(str(e.get('verdict', '')).lower(), []).append(e['goal'])
    print(f'{run}: per-goal report: {len(data["report"] or [])} entries; by verdict: '
          + ', '.join(f'{k} {len(v)}' for k, v in sorted(verdicts.items())))
    return unp


def show_frames(run, data):
    """Each function's printed frame goals with their names; the full text
    of those paired with the four. Returns {f: [(target, [(i, g, name)])]}
    and {f: how they paired}."""
    found, hows = {}, {}
    for f in FUNCS:
        gs = frame_goals(data, f)
        names = frame_names(data, f)
        paired, how = pair(gs, names)
        hows[f] = (f'{len(gs)} printed frame goal(s); the per-goal report names '
                   f'{len(names)}; paired {how}')
        print(f'\n{run}: {f}: {hows[f]}')
        for i, (g, p) in enumerate(zip(gs, paired), 1):
            print(f'  [{i}] {g["title"]}  =  ' + (f'{short(p[0])} ({p[1]}, by {p[2]})' if p else 'not paired'))
            print(f'       effect: {effect(g) or "-"}')
            if provers(g):
                print(f'       provers: {provers(g)}')
            print(f'       prove: {conclusion(g)[:240]}')
        found[f] = []
        for (path, k), target in zip(TARGETS[f], NAMES[f]):
            mine = [(i, g, p) for i, (g, p) in enumerate(zip(gs, paired), 1)
                    if p and p[0] == P + target]
            wrong = [x for x in mine if printed_verdict(x[1])
                     and (printed_verdict(x[1]) == 'valid') != (x[2][1] == 'valid')]
            if not mine or wrong:
                # Not paired, or paired against what WP printed of its
                # provers: every printed frame goal with the target's part
                # number.
                mine = [(i, g, None) for i, g in enumerate(gs, 1) if part(g)[0] == k]
            found[f].append((target, mine))
    print(f'\n{run}: the full text of the goals paired with the four (where a goal is '
          'not paired, of every printed frame goal with its part number):')
    for f in FUNCS:
        for target, mine in found[f]:
            for i, g, p in mine:
                print(f'\n----- {target}: [{i}] ' + ('' if p else '(not paired) ')
                      + f'Goal {g["title"]}:')
                for line in g['body']:
                    shown(line)
    return found, hows


def show_added(data, added):
    """A's printed goals that cite a line the copy adds."""
    rx = re.compile(r'line (' + '|'.join(map(str, added)) + r')\)')
    gs = [g for g in data['printed'] if rx.search(g['title'])]
    print(f'\nA: printed goals citing the added lines ({", ".join(map(str, added))}): {len(gs)}')
    for g in gs:
        print(f'  {g["title"]}')
        print(f'       effect: {effect(g) or "-"}')
        if provers(g):
            print(f'       provers: {provers(g)}')
        print(f'       prove: {conclusion(g)[:240]}')
    return gs


def main(argv):
    if argv[:1] == ['named']:
        print(f'run={"true" if enabled() else "false"}')
        return 0
    if len(argv) != 2 or argv[0] != 'run':
        print(__doc__)
        return 2
    driver = argv[1]
    if not enabled():
        notice('hmframe probe', 'not run: tools/probes/verify-184/steps does not say run')
        return 0
    os.makedirs(OUT, exist_ok=True)
    failed, results = [], {}
    try:
        tree, added = make_copy(driver)
    except (OSError, RuntimeError) as e:
        failed.append(f'A: no copy ({e})')
        tree, added = None, []
    for run, root, props in (('C', '.', '@assigns'), ('A', tree, '@assigns,@invariant')):
        if root is None:
            continue
        data = wp(run, root, driver, props)
        if data['stopped']:
            failed.append(f'{run}: stopped after {LIMIT // 60} minutes')
        if data['summary'] is None:
            failed.append(f'{run}: no summary (exit status {data["status"]})')
            for line in data['lines'][-20:]:
                shown('    ' + line)
            continue
        if data['report'] is None:
            failed.append(f'{run}: no per-goal report')
        unp = show_run(run, data)
        found, hows = show_frames(run, data)
        extra = show_added(data, added) if run == 'A' else None
        results[run] = (data, unp, found, hows, extra)
    if 'C' in results:
        data, unp, found, hows, _ = results['C']
        used = data['used']
        notice('hmframe probe C',
               f'C, as committed ({"-wp-prop=" + used if used else "every goal"}): proved '
               f'{data["summary"]}; not proved in {", ".join(FUNCS)}: '
               + (' '.join(short(n) for n in unp) or 'none'))
        for f in FUNCS:
            rows = []
            for target, mine in found[f]:
                if not mine:
                    rows.append(f'{target}: no printed goal')
                for i, g, p in mine:
                    rows.append(f'{target}' + (f' ({p[1]}, by {p[2]})' if p else ' (not paired)')
                                + f' = [{i}] ' + line_of(g, f))
            notice(f'hmframe probe C {f}',
                   f'{f}: {hows[f]}. The goals WP printed for the two of the four that '
                   f'are its, title | effect | provers | conclusion (full text in the log):\n'
                   + '\n'.join(rows))
    if 'A' in results:
        data, unp, found, hows, extra = results['A']
        used = data['used']
        verdict = {short(n): v for f in FUNCS for n, v, _, _ in frame_names(data, f)}
        notice('hmframe probe A',
               f'A, the two loops with map->capacity and map->slots at their entry values '
               f'({"-wp-prop=" + used if used else "every goal"}): proved {data["summary"]}; '
               f'not proved in {", ".join(FUNCS)}: ' + (' '.join(short(n) for n in unp) or 'none')
               + '; the four: ' + ', '.join(f'{t} {verdict.get(t, "not in the report")}'
                                            for f in FUNCS for t in NAMES[f])
               + f'; printed goals citing the added lines ({", ".join(map(str, added))}): '
               + str(len(extra)) + ''.join(f'\n{g["title"]}' + (f' | {provers(g)}' if provers(g) else '')
                                           for g in extra))
    for f in failed:
        print(f'::error title=hmframe probe::{f}')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
