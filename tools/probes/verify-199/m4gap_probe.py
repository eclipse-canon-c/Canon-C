#!/usr/bin/env python3
"""
m4gap_probe.py -- VERIFY-199's probe (to-do item '18): the two goals that
the sixteen units of semantics/ and data/ prove at x86_64 and not at
Cortex-M4 (VERIFY-198, 10 · Machine models #17), and the repairs tried in
copies, at both models, each prover alone.

    typed_cast_bitset_mask_of_ensures_2
        frama-c-bitset; at x86_64 Z3 alone proves it (13 · Prover agreement,
        tools/agreement/pins/frama-c-bitset.txt)
    typed_cast_vec_int_extend_from_range_loop_invariant_5_preserved_part3
        frama-c-vec-range; at x86_64 Alt-Ergo alone proves it, and part 4
        (tools/agreement/pins/frama-c-vec-range.txt)

    python3 tools/probes/verify-199/m4gap_probe.py named
        prints run=true or run=false, from the file steps next to this
        script, for the workflow to skip Frama-C's setup when it says no.

    python3 tools/probes/verify-199/m4gap_probe.py run PART
        PART is mask (bitset_mask_of, in vmacros/vdrivers/bitset_verify.h)
        or range (vec_int_extend_from_range, in
        vmacros/vdrivers/vec_range_verify.h). WP runs as the unit's job runs
        it (Typed+Cast, -wp-rte, -wp-split, 120 s, the unit's preprocessing),
        on the function alone (-wp-fct; the range's invariants, assertions
        and postconditions, -wp-prop=@invariant,@assert,@ensures, which the
        versions can change), at x86_64, Frama-C's
        default, and at Cortex-M4 as 10's wp-cortex-m4 jobs run it
        (tools/machdeps/machdep_cortex_m4.yaml, -enums gcc-short-enums).
        The versions, the file steps naming which (all where it names none):

          C   the tree as committed (both parts);
          L   mask: a lemma before the function, bitset_mask_nonzero,
              \\forall integer k; 0 <= k < 64 ==> (u64)((u64)1 << k) != 0;
          U   mask: the shift count converted to u64, as size_t is at x86_64
              (code: a diagnostic, not a repair);
          P   range: loop invariant 5 stated with the step at the entry,
              \\at(r.step, Pre), where it reads r.step;
          F   range: after the assertion kept, an assertion that the store
              leaves the step, range_kept: r.step == \\at(r.step, LoopCurrent);
          W   mask (run 2, VERIFY-200): the shift count computed in 64 bits,
              (u64)i % BITSET_BITS_PER_WORD, so that Cortex-M4's goal is
              x86_64's but for i's bound (code; at x86_64 the cast is the
              identity);
          A   range (run 2, VERIFY-200): P, and after kept an assertion
              stating the new item by the entry's values, stored:
              v->items[v->len + i] == \\at(r.current, Pre) + i * \\at(r.step, Pre).

        C runs first, once with the three provers together, -wp-print and
        -wp-out at each model: the read. Its log gets the function's printed
        goals (mask), the files WP wrote for the target goals, and the
        difference between the two models' files. Then each version runs
        three times at each model, each prover alone, as 13 · Prover
        agreement runs a unit (tools/agreement/agreement.py); in L, the
        lemma alone too (-wp-prop=bitset_mask_nonzero, without -wp-fct).
        Its goals are sorted as the agreement sorts them: proved by WP with
        no prover, by all three provers, by two, by one or by none, with the
        proofs over 30 s; each version's against C's at the same model, and
        each version's two models against each other.

        A copy is of what the unit reads, core/, semantics/, data/ and the
        driver, under m4gap_out/<part>/<version>/tree; WP runs from its root
        with C's arguments, since Frama-C's preprocessing puts its own -I .
        first (VERIFY-184). Each run is stopped after 60 minutes. A run
        whose -wp-prop exits with an error, or gives no summary or no goal,
        runs again on every goal of the function. Notices: C's read; one
        for each version, its targets' and its own goals' classes at both
        models. Report-only: it scores nothing, and exits 1 only if a run
        gives no summary or no per-goal report, or is stopped at its limit,
        or a copy cannot be made.

Run from the repository's root, with frama-c on PATH.
"""
import difflib
import glob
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
OUT = 'm4gap_out'
P = 'typed_cast_'
PROVERS = ('alt-ergo', 'z3', 'cvc5')
PNAMES = {'alt-ergo': 'Alt-Ergo', 'z3': 'Z3', 'cvc5': 'CVC5'}
SLOW = 30.0         # seconds: a proof the agreement leaves out (tools/agreement/agreement.py)
LIMIT = 60 * 60     # seconds a run
CUT = 3800          # the runner cuts an annotation at 4096 characters
SHOWN = 400         # lines of a file WP wrote, at most, in the log
M4 = 'tools/machdeps/machdep_cortex_m4.yaml'
MODELS = ('x86_64', 'cortex_m4')
COPIED = ['core', 'semantics', 'data']

# The lines the versions edit, as the tree has them; each occurs once.
LEMMA_AT = '  logic integer bitset_bitpos_l(integer i) = i % 64;\n'
LEMMA = ('\n'
         '  lemma bitset_mask_nonzero:\n'
         '      \\forall integer k; 0 <= k < 64 ==> (u64)((u64)1 << k) != 0;\n')
MASK = ('static inline u64 bitset_mask_of(usize i) '
        '{ return (u64)1 << (i % BITSET_BITS_PER_WORD); }')
MASK_U = ('static inline u64 bitset_mask_of(usize i) '
          '{ return (u64)1 << (u64)(i % BITSET_BITS_PER_WORD); }')
INV5 = '        ==> v->items[v->len + k] == \\at(r.current, Pre) + k * r.step;          \\\n'
INV5_P = '        ==> v->items[v->len + k] == \\at(r.current, Pre) + k * \\at(r.step, Pre); \\\n'
KEPT = '                == \\at(v->items[v->len + k], LoopCurrent); */                  \\\n'
RANGE_KEPT = '        /*@ assert range_kept: r.step == \\at(r.step, LoopCurrent); */        \\\n'
MASK_W = ('static inline u64 bitset_mask_of(usize i) '
          '{ return (u64)1 << ((u64)i % BITSET_BITS_PER_WORD); }')
STORED = ('        /*@ assert stored: v->items[v->len + i]                                \\\n'
          '            == \\at(r.current, Pre) + i * \\at(r.step, Pre); */                \\\n')

PARTS = {
    'mask': {
        'unit': 'frama-c-bitset',
        'driver': 'vmacros/vdrivers/bitset_verify.h',
        'cpp': '-I core/primitives -I core -I semantics -I data -I . -DCANON_NO_REQUIRE -DNDEBUG',
        'fct': 'bitset_mask_of',
        'props': None,
        'file': 'data/bitset.h',
        'targets': ['bitset_mask_of_ensures_2'],
        'clause': '    ensures \\result != 0;\n',
        'versions': {
            'C': ('the tree as committed', []),
            'L': ('a lemma before the function, bitset_mask_nonzero: \\forall integer k; '
                  '0 <= k < 64 ==> (u64)((u64)1 << k) != 0',
                  [(LEMMA_AT, LEMMA_AT + LEMMA)]),
            'U': ('the shift count converted to u64 (code: a diagnostic)', [(MASK, MASK_U)]),
            'W': ('the shift count computed in 64 bits, (u64)i % BITSET_BITS_PER_WORD (code)',
                  [(MASK, MASK_W)]),
        },
        'lemma': {'L': 'bitset_mask_nonzero'},
    },
    'range': {
        'unit': 'frama-c-vec-range',
        'driver': 'vmacros/vdrivers/vec_range_verify.h',
        'cpp': '-CC -I core/primitives -I core -I semantics -I data -I . -DCANON_NO_REQUIRE -DNDEBUG',
        'fct': 'vec_int_extend_from_range',
        'props': '@invariant,@assert,@ensures',
        'file': 'data/vec/vec_range.h',
        'targets': ['vec_int_extend_from_range_loop_invariant_5_preserved_part3',
                    'vec_int_extend_from_range_loop_invariant_5_preserved_part4'],
        'clause': None,
        'versions': {
            'C': ('the tree as committed', []),
            'P': ('loop invariant 5 with the step at the entry, \\at(r.step, Pre)',
                  [(INV5, INV5_P)]),
            'F': ('after kept, an assertion that the store leaves the step, range_kept: '
                  'r.step == \\at(r.step, LoopCurrent)',
                  [(KEPT, KEPT + RANGE_KEPT)]),
            'A': ('P, and after kept an assertion stating the new item by the entry\'s values, '
                  'stored: v->items[v->len + i] == \\at(r.current, Pre) + i * \\at(r.step, Pre)',
                  [(INV5, INV5_P), (KEPT, KEPT + STORED)]),
        },
        'lemma': {},
    },
}


def notice(title, msg):
    msg = msg if len(msg) <= CUT else msg[:CUT - 8] + ' [cut]'
    esc = msg.replace('%', '%25').replace('\r', '%0D').replace('\n', '%0A')
    print(f'::notice title={title}::{esc}', flush=True)


def shown(line):
    """A line of WP's output in the log, never a workflow command."""
    print('| ' + line if line.lstrip().startswith(('::', '##[')) else line)


def words():
    """The file steps' words, comments aside: "run" for it to run; the
    versions to run (all where it names none)."""
    if not os.path.exists(STEPS):
        return ['run']
    with open(STEPS) as f:
        return [w for line in f for w in line.split('#', 1)[0].split()]


def enabled():
    return 'run' in words()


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


def make_copy(part, version):
    """m4gap_out/<part>/<version>/tree: what the unit reads, its file edited
    as the version says. Returns the root and the numbers of the lines the
    copy adds or changes in that file."""
    cfg = PARTS[part]
    edits = cfg['versions'][version][1]
    root = os.path.join(OUT, part, version, 'tree')
    if os.path.isdir(root):
        shutil.rmtree(root)
    for d in COPIED:
        shutil.copytree(d, os.path.join(root, d))
    os.makedirs(os.path.dirname(os.path.join(root, cfg['driver'])), exist_ok=True)
    shutil.copy2(cfg['driver'], os.path.join(root, cfg['driver']))
    path = os.path.join(root, cfg['file'])
    with open(path) as f:
        old = f.read()
    text = old
    for before, after in edits:
        if text.count(before) != 1:
            raise RuntimeError(f'{cfg["file"]}: "{before.strip()}" occurs '
                               f'{text.count(before)} times, not once')
        text = text.replace(before, after)
    with open(path, 'w') as f:
        f.write(text)
    a, b = old.split('\n'), text.split('\n')
    changed = [j + 1 for op, _, _, j1, j2 in
               difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes()
               if op in ('insert', 'replace') for j in range(j1, j2)]
    print(f'{part} {version}: {path}: {cfg["versions"][version][0]}; '
          'the lines it adds or changes:')
    for j in changed:
        print(f'    {j}: {b[j - 1].strip()}')
    return root, changed


def model_args(model):
    if model == 'x86_64':
        return []
    return ['-machdep', os.path.abspath(M4), '-enums', 'gcc-short-enums']


def command(cfg, model, props, goals, prover=None, fct=True, outdir=None):
    cmd = ['frama-c', '-wp', '-wp-rte'] + model_args(model) + [
        '-wp-model', 'Typed+Cast',
        '-wp-prover', prover or ','.join(PROVERS),
        '-wp-timeout', '120',
        '-wp-split']
    if fct:
        cmd += ['-wp-fct', cfg['fct']]
    if props:
        cmd.append('-wp-prop=' + props)
    if outdir:
        # The read: the three provers together, the goals printed and the
        # files WP gives the provers kept.
        cmd += ['-wp-print', '-wp-out', outdir]
    return cmd + ['-wp-report-json', goals, '-cpp-extra-args=' + cfg['cpp'], cfg['driver']]


def wp(name, root, cfg, model, props, prover=None, fct=True, read=False, fallback=True):
    """One WP run into m4gap_out/<name>; returns what read_run gives. With
    fallback, a run whose -wp-prop fails runs again on every goal of the
    function; the lemma's run has none, since without -wp-fct that would be
    every goal of the unit."""
    d = os.path.abspath(os.path.join(OUT, name))
    os.makedirs(d, exist_ok=True)
    log, goals = os.path.join(d, 'wp.txt'), os.path.join(d, 'goals.json')
    outdir = os.path.join(d, 'wpout') if read else None
    data = None
    for attempt in ([props, None] if props and fallback else [props]):
        for stale in (log, goals):
            if os.path.exists(stale):
                os.remove(stale)
        if outdir and os.path.isdir(outdir):
            shutil.rmtree(outdir)
        cmd = command(cfg, model, attempt, goals, prover, fct, outdir)
        print(f'\n=== {name}, in {root}: ' + ' '.join(cmd), flush=True)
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
        data = read_run(log, goals)
        data.update(used=attempt, status=status, stopped=stopped, outdir=outdir)
        if stopped or attempt is None or not fallback or (status == 0 and data['total']):
            return data
        print(f'    {name}: with -wp-prop={attempt}, exit status {status} and summary '
              f'{data["summary"]}; again on every goal of the function', flush=True)
        for line in data['lines'][-15:]:
            shown('    ' + line)
    return data


def read_run(log, goals):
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
    # as VERIFY-040's count probe and VERIFY-184's probe read it).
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


def proofs(path):
    """goal -> (passed, {prover that succeeded: its time}), from a per-goal
    report, as tools/agreement/agreement.py reads one."""
    data = load_json(path)
    goals = {}
    for rec in data if isinstance(data, list) else []:
        if not isinstance(rec, dict) or 'goal' not in rec:
            continue
        succ = {}
        for q in rec.get('provers') or []:
            if isinstance(q, dict) and (q.get('success') or 0) > 0:
                name = str(q.get('prover', '?')).lower()
                key = next((PNAMES[k] for k in PROVERS if name.startswith(k)),
                           'Qed' if name.startswith('qed') else name)
                succ[key] = float(q.get('time') or 0.0)
        passed = rec.get('passed') is True or str(rec.get('verdict', '')).lower() == 'valid'
        goals[str(rec['goal'])] = (passed, succ)
    return goals


def sort_alone(have):
    """Each goal's class, as the agreement sorts a unit's: wp (proved with
    no prover), three, two:P+Q, one:P, none; and its proofs over SLOW s."""
    cls, slow = {}, {}
    for g in sorted(set().union(*[set(x) for x in have.values()])):
        smt, by_wp = {}, 0
        for prover, goals in have.items():
            if g not in goals:
                continue
            ok, succ = goals[g]
            if ok and PNAMES[prover] in succ:
                smt[PNAMES[prover]] = succ[PNAMES[prover]]
            elif ok:
                by_wp += 1
        over = {n: t for n, t in smt.items() if t > SLOW}
        if over:
            slow[g] = over
        names = '+'.join(sorted(smt))
        cls[g] = ('three' if len(smt) == 3 else f'two:{names}' if len(smt) == 2
                  else f'one:{names}' if len(smt) == 1 else 'wp' if by_wp else 'none')
    return cls, slow


def alone(name, root, cfg, model, props, fct, failed, strict=True):
    """The run three times, each prover alone; its goals sorted. None if a
    run fails. Not strict (the lemma's run), a run that exits 0 with no
    summary is reported, not failed: WP may select no goal."""
    have = {}
    for prover in PROVERS:
        run = f'{name}-{prover}'
        data = wp(run, root, cfg, model, props, prover, fct, fallback=strict)
        if data['stopped']:
            failed.append(f'{run}: stopped after {LIMIT // 60} minutes')
        if data['summary'] is None or data['report'] is None:
            if strict or data['status'] != 0 or data['stopped']:
                failed.append(f'{run}: no summary or no per-goal report (exit status {data["status"]})')
            else:
                print(f'{run}: exit status 0, no summary or no per-goal report: no goal selected?')
            for line in data['lines'][-20:]:
                shown('    ' + line)
            return None
        print(f'{run}: proved {data["summary"]}' + (f'; Failed, Invalid or Stepout: '
                                                     + '; '.join(data['bad']) if data['bad'] else ''))
        have[prover] = proofs(os.path.join(OUT, run, 'goals.json'))
    return sort_alone(have)


def counted(cls):
    count = {}
    for c in cls.values():
        count[c] = count.get(c, 0) + 1
    return ', '.join(f'{k} {v}' for k, v in sorted(count.items()))


def listed(cls, pick=None):
    """The goals but WP's and the three provers', by class: "class: names"."""
    rows = {}
    for g, c in sorted(cls.items()):
        if c in ('wp', 'three') and not (pick and pick(g)):
            continue
        rows.setdefault(c, []).append(short(g))
    return [f'{c}: ' + ' '.join(v) for c, v in sorted(rows.items())]


def slow_text(slow):
    return (' '.join(f'{short(g)} ' + ','.join(f'{n} {t:.0f}s' for n, t in sorted(v.items()))
                     for g, v in sorted(slow.items())) or 'none')


def clause_line(root, cfg):
    """The line of the mask's target clause in the version's file, before
    the function: the printed goal "Post-condition (file ..., line N)"."""
    if not cfg['clause']:
        return None
    with open(os.path.join(root, cfg['file'])) as f:
        lines = f.readlines()
    at = [i + 1 for i, l in enumerate(lines) if l == cfg['clause']]
    return at[0] if len(at) == 1 else None


def target_files(outdir, target):
    """The files WP wrote under -wp-out whose names carry the target's."""
    if not outdir or not os.path.isdir(outdir):
        return []
    return sorted(p for p in glob.glob(os.path.join(outdir, '**', '*'), recursive=True)
                  if os.path.isfile(p) and target in os.path.basename(p))


def read_part(part, cfg, failed):
    """C at each model, the three provers together, -wp-print, -wp-out."""
    out = {}
    for model in MODELS:
        name = f'{part}/C/read-{model}'
        data = wp(name, '.', cfg, model, cfg['props'], read=True)
        if data['stopped']:
            failed.append(f'{name}: stopped after {LIMIT // 60} minutes')
        if data['summary'] is None or data['report'] is None:
            failed.append(f'{name}: no summary or no per-goal report (exit status {data["status"]})')
            for line in data['lines'][-20:]:
                shown('    ' + line)
            continue
        verdict = {short(str(e.get('goal'))): str(e.get('verdict', '')).lower()
                   for e in data['report'] if isinstance(e, dict)}
        sel = '-wp-prop=' + data['used'] if data['used'] else 'every goal of the function'
        print(f'\n##### {part} C read at {model} ({sel}): proved {data["summary"]}; '
              f'per-goal report: {len(data["report"])} entries')
        unp = [short(n) for n in data['unproved'] if short(n).startswith(cfg['fct'] + '_')]
        print(f'{part} C at {model}: goals of {cfg["fct"]} not proved: ' + (' '.join(unp) or 'none'))
        if data['bad']:
            print(f'{part} C at {model}: Failed, Invalid or Stepout: ' + '; '.join(data['bad']))
        line = clause_line('.', cfg)
        mine = [g for g in data['printed'] if f"in '{cfg['fct']}'" in g['title']]
        if cfg['clause']:
            print(f'\n{part} C at {model}: the goals WP printed of {cfg["fct"]}: {len(mine)}; '
                  f'the target clause is at line {line}')
            for g in mine:
                print(f'\n----- Goal {g["title"]}:')
                for l in g['body']:
                    shown(l)
        files = {}
        for t in cfg['targets']:
            fs = target_files(data['outdir'], t)
            files[t] = fs
            print(f'\n{part} C at {model}: {t}: {verdict.get(t, "not in the report")}; '
                  f'files WP wrote for it: {len(fs)}')
            for p in fs:
                with open(p, errors='replace') as fh:
                    text = fh.read().split('\n')
                print(f'\n----- {os.path.relpath(p, data["outdir"])} ({len(text)} lines'
                      + (f', the last {SHOWN}' if len(text) > SHOWN else '') + '):')
                for l in text[-SHOWN:]:
                    shown(l)
        if data['outdir'] and not any(files.values()):
            listing = sorted(os.path.relpath(p, data['outdir']) for p in
                             glob.glob(os.path.join(data['outdir'], '**', '*'), recursive=True))
            print(f'{part} C at {model}: no file named for a target; -wp-out holds '
                  f'{len(listing)} entries, the first 60:')
            for p in listing[:60]:
                print('    ' + p)
        printed = ([g for g in mine if line and re.search(rf'\bline {line}\)', g['title'])]
                   if cfg['clause'] else [])
        out[model] = {'data': data, 'verdict': verdict, 'files': files, 'printed': printed,
                      'unproved': unp}
    # The two models' files for each target, side by side.
    diffs = {}
    if all(m in out for m in MODELS):
        for t in cfg['targets']:
            a, b = out['x86_64']['files'].get(t, []), out['cortex_m4']['files'].get(t, [])
            pairs = [(x, y) for x in a for y in b
                     if os.path.basename(x) == os.path.basename(y)]
            for x, y in pairs:
                with open(x, errors='replace') as fa, open(y, errors='replace') as fb:
                    d = list(difflib.unified_diff(fa.read().split('\n'), fb.read().split('\n'),
                                                  'x86_64', 'cortex_m4', lineterm='', n=2))
                diffs.setdefault(t, []).append((os.path.basename(x), d))
                print(f'\n{part}: {t}: {os.path.basename(x)}, x86_64 against cortex_m4: '
                      f'{len(d)} diff lines')
                for l in d:
                    shown(l)
        if cfg['clause']:
            pa, pb = out['x86_64']['printed'], out['cortex_m4']['printed']
            if len(pa) == 1 and len(pb) == 1:
                d = list(difflib.unified_diff(pa[0]['body'], pb[0]['body'],
                                              'x86_64', 'cortex_m4', lineterm='', n=2))
                diffs.setdefault('printed', []).append((pa[0]['title'], d))
                print(f'\n{part}: the printed target goal, x86_64 against cortex_m4: '
                      f'{len(d)} diff lines')
                for l in d:
                    shown(l)
    return out, diffs


def read_notice(part, cfg, out, diffs):
    rows = []
    for model in MODELS:
        if model not in out:
            rows.append(f'{model}: no read')
            continue
        o = out[model]
        rows.append(f'{model}: proved {o["data"]["summary"]}; not proved in {cfg["fct"]}: '
                    + (' '.join(o['unproved']) or 'none') + '; '
                    + ', '.join(f'{t} {o["verdict"].get(t, "not in the report")} '
                                f'({len(o["files"].get(t, []))} file(s))' for t in cfg['targets']))
        for g in o['printed']:
            body = [l.strip() for l in g['body'] if l.strip()
                    and not re.match(r'^\s*Prover .* returns ', l)]
            rows.append(f'{model}: Goal {g["title"]}: ' + ' '.join(body)[:900])
    for t, ds in diffs.items():
        for name, d in ds:
            changed = [l for l in d if l[:1] in '+-' and not l.startswith(('+++', '---'))]
            rows.append(f'{t}: {name}, x86_64 (-) against cortex_m4 (+): {len(changed)} lines differ'
                        + (': ' + ' | '.join(changed)[:1200] if changed else ''))
    notice(f'm4gap probe {part} C read', f'{part}, {cfg["unit"]}\'s {cfg["fct"]}, the tree as '
           'committed, the three provers together (the read; the full text in the log):\n'
           + '\n'.join(rows))


def main(argv):
    if argv[:1] == ['named']:
        print(f'run={"true" if enabled() else "false"}')
        return 0
    if len(argv) != 2 or argv[0] != 'run' or argv[1] not in PARTS:
        print(__doc__)
        return 2
    part = argv[1]
    cfg = PARTS[part]
    if not enabled():
        notice(f'm4gap probe {part}', 'not run: tools/probes/verify-199/steps does not say run')
        return 0
    w = words()
    versions = ['C'] + [v for v in cfg['versions'] if v != 'C' and v in w]
    if len(versions) == 1:
        versions = list(cfg['versions'])
    print(f'{part}: {cfg["unit"]}, {cfg["fct"]}; versions {" ".join(versions)}; models '
          f'{" ".join(MODELS)}; selection '
          + (f'-wp-prop={cfg["props"]}' if cfg['props'] else 'every goal of the function'))
    os.makedirs(os.path.join(OUT, part), exist_ok=True)
    failed = []
    out, diffs = read_part(part, cfg, failed)
    results = {}
    for version in versions:
        changed = []
        if version == 'C':
            root = '.'
        else:
            try:
                root, changed = make_copy(part, version)
            except (OSError, RuntimeError) as e:
                failed.append(f'{part} {version}: no copy ({e})')
                continue
        for model in MODELS:
            res = alone(f'{part}/{version}/{model}', root, cfg, model, cfg['props'], True, failed)
            if res is None:
                continue
            cls, slow = res
            lemma = cfg['lemma'].get(version)
            if lemma:
                got = alone(f'{part}/{version}/{model}-lemma', root, cfg, model, lemma, False,
                            failed, strict=False)
                if got is not None:
                    lc, ls = got
                    print(f'{part} {version} at {model}: -wp-prop={lemma} alone: {len(lc)} goal(s): '
                          + ', '.join(f'{short(g)} {c}' for g, c in sorted(lc.items())))
                    cls.update(lc)
                    slow.update(ls)
            results[(version, model)] = (cls, slow, changed)
            print(f'\n##### {part} {version} at {model}, each prover alone: {len(cls)} goals; '
                  + counted(cls))
            for row in listed(cls):
                print(f'{part} {version} at {model}: {row}')
            print(f'{part} {version} at {model}: proofs over {SLOW:.0f} s: {slow_text(slow)}')
    if out:
        read_notice(part, cfg, out, diffs)
    for version in versions:
        rows = []
        for model in MODELS:
            if (version, model) not in results:
                rows.append(f'{model}: no result')
                continue
            cls, slow, changed = results[(version, model)]
            base = results.get(('C', model), (None,))[0]
            new = sorted(g for g in cls if base is not None and g not in base)
            gone = sorted(g for g in (base or {}) if g not in cls)
            moved = sorted((g, base[g], c) for g, c in cls.items()
                           if base is not None and g in base and base[g] != c)
            rows.append(f'{model}: {len(cls)} goals; {counted(cls)}; targets: '
                        + ', '.join(f'{t} {cls.get(P + t, "absent")}' for t in cfg['targets']))
            if version != 'C':
                rows.append(f'{model}: against C: {len(new)} new, {len(gone)} gone, '
                            f'{len(moved)} change class'
                            + ''.join(f'; new {short(g)} {cls[g]}' for g in new)
                            + ''.join(f'; {short(g)} {a} -> {b}' for g, a, b in moved)
                            + (f'; gone {" ".join(short(g) for g in gone)}' if gone else ''))
            else:
                rows += [f'{model}: {row}' for row in listed(cls)]
            rows.append(f'{model}: proofs over {SLOW:.0f} s: {slow_text(slow)}')
        if all((version, m) in results for m in MODELS):
            a, b = results[(version, 'x86_64')][0], results[(version, 'cortex_m4')][0]
            differ = sorted(g for g in set(a) | set(b) if a.get(g, 'absent') != b.get(g, 'absent'))
            text = (f'x86_64 against cortex_m4: {len(differ)} goal(s) of another class'
                    + ''.join(f'; {short(g)} {a.get(g, "absent")} -> {b.get(g, "absent")}'
                              for g in differ))
            rows.append(text)
            print(f'\n{part} {version}: {text}')
        notice(f'm4gap probe {part} {version}',
               f'{part} {version}, {cfg["versions"][version][0]}; each prover alone, as the '
               'agreement runs it:\n' + '\n'.join(rows))
    for f in failed:
        print(f'::error title=m4gap probe {part}::{f}')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
