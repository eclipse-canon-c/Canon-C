#!/usr/bin/env python3
"""
metrics.py -- Canon-C's functions as Frama-C's Metrics plug-in measures
them, header by header (VERIFY-081).

Metrics counts, for each function, its statements (Sloc), decision points,
ifs, loops, gotos, assignments, exit points, calls and pointer
dereferences, and its cyclomatic complexity, on the code as Frama-C
normalizes it (the CIL AST). These are syntactic: nothing is proved. A
statement is one of the normalized code: an initialized declaration is
one, and a function with several returns gets one, at a label, each
return becoming an assignment to the result and, unless the label comes
next, a goto to it, the two in a block.

The functions measured are those of tools/size/size.py, read from its
units, so that the two tools measure the same thing: each public header
alone, a generic module instantiated for u32 (the hashmap for a u64 key
and an int value), a function counted for the header whose module defines
it, the instantiation's functions found as the difference from the unit
without it, and Result<_Bool, Error>'s functions in a row of their own.
The setting is as shipped for release: NDEBUG, so require() is on and
ensure() off, at Frama-C's default machine model (x86_64).

tools/metrics/pins.txt holds each function's cyclomatic complexity and,
since VERIFY-248, its statements, the length rule 4 of NASA's Power of
Ten bounds at about 60. run compares what it measures with them: a
function whose complexity changed, or one measured and not pinned, or
pinned and not measured, is a difference, and fails the job since
VERIFY-081's run 2 (ENFORCE); its run 1 only reported, and CI's Frama-C 29
gave every function the complexity its pins, Frama-C 25's, held. A
function whose statements changed is a difference too, and fails the job
since VERIFY-249 (STATEMENTS_ENFORCED): VERIFY-248's run only reported,
and CI's Frama-C 29 gave every function the statements Frama-C 25 had
pinned. The other counts are printed and written to the CSV file, not
pinned. A pinned figure changes only with the change that moves it,
pinned again with `pin` from that change's run.

    python3 tools/metrics/metrics.py run [OUT]   measure every header, and compare
                                                 with the pins; the table to stdout,
                                                 metrics.csv to OUT (default metrics_out)
    python3 tools/metrics/metrics.py pin DIR     write pins.txt from DIR/metrics.csv
    python3 tools/metrics/metrics.py check       pins.txt is well formed, its headers exist

Needs frama-c on PATH for run.
"""
import concurrent.futures
import csv
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
PINS = os.path.join(HERE, 'pins.txt')
ENFORCE = True    # since VERIFY-081's run 2: a difference fails the job; run 1 only reported
STATEMENTS_ENFORCED = True  # since VERIFY-249: statements not as pinned fail the job; VERIFY-248's run only reported
CUT = 4000        # the runner cuts an annotation at 4096 characters

# Metrics' labels, and the CSV's columns for them.
LABELS = {
    'Sloc': 'sloc',
    'Decision point': 'decisions',
    'If': 'ifs',
    'Loop': 'loops',
    'Goto': 'gotos',
    'Assignment': 'assignments',
    'Exit point': 'exits',
    'Function call': 'calls',
    'Pointer dereferencing': 'derefs',
    'Cyclomatic complexity': 'cyclomatic',
}
FIELDS = list(LABELS.values())
BANDS = ((1, 1, '1'), (2, 5, '2 to 5'), (6, 10, '6 to 10'), (11, 20, '11 to 20'),
         (21, None, 'over 20'))
# A function's statements, by the bound rule 4 of NASA's Power of Ten sets (VERIFY-248).
STATEMENT_BANDS = ((0, 10, 'up to 10'), (11, 20, '11 to 20'), (21, 40, '21 to 40'),
                   (41, 60, '41 to 60'), (61, None, 'over 60'))
PIN_COLUMNS = ['header', 'function', 'cyclomatic', 'statements']
STATS = re.compile(r'Stats for function <(.+)/([^/<>]+)>')
FIELD = re.compile(r'^\s*([A-Za-z ]+?) = (\d+)\s*$')


def load_size():
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location(
        'size', os.path.join(ROOT, 'tools', 'size', 'size.py'))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def notice(title, msg):
    print(f'::notice title={title}::{msg[:CUT]}', flush=True)


def metrics_of(text, tmp):
    """{function: (file, {field: value})} for the unit text: the file
    relative to the repository, or '<unit>' for the unit itself."""
    os.makedirs(tmp, exist_ok=True)
    unit = os.path.join(tmp, 'canon_tu.c')
    with open(unit, 'w') as f:
        f.write(text)
    # -no-annot: Metrics reads no annotation, and some headers' refer to
    # names only their verification drivers define.
    cmd = ['frama-c', '-c11', '-no-annot', f'-cpp-extra-args=-I{ROOT} -DNDEBUG',
           '-metrics', '-metrics-by-function', unit]
    p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    out = p.stdout + p.stderr
    if p.returncode != 0:
        raise RuntimeError(f'frama-c exit {p.returncode}: ' + ' | '.join(out.splitlines()[-8:]))
    fns, cur, label = {}, None, None
    for line in out.splitlines():
        # Frama-C wraps a long label onto the lines after it: join them.
        if label is not None:
            label += line.strip()
            if '>' not in line:
                continue
            line, label = label, None
        elif 'Stats for function <' in line and '>' not in line:
            label = line.strip()
            continue
        m = STATS.search(line)
        if m:
            path = os.path.normpath(os.path.join(ROOT, m.group(1)))
            if path == os.path.normpath(unit):
                path = '<unit>'
            else:
                path = os.path.relpath(path, ROOT).replace(os.sep, '/')
            cur = {}
            fns[m.group(2)] = (path, cur)
            continue
        m = FIELD.match(line)
        if m and cur is not None and m.group(1) in LABELS:
            cur[LABELS[m.group(1)]] = int(m.group(2))
            if m.group(1) == 'Cyclomatic complexity':
                # A function's block ends here. Frama-C then prints the whole
                # unit's totals in the same form, which no function owns.
                cur = None
    for name, (_, vals) in fns.items():
        if set(vals) != set(FIELDS):
            raise RuntimeError(f'{name}: Metrics gave {sorted(vals)}, not every field')
    return fns


def measure_header(size, header, tmp):
    """(own, shared): the header's functions, and the shared types' (size.py's)."""
    unit, base = size.units(header)
    fns = metrics_of(unit, os.path.join(tmp, 'unit'))
    base_fns = metrics_of(base, os.path.join(tmp, 'base')) if base is not None else None
    own, shared = {}, {}
    for name, (path, vals) in fns.items():
        if size.shared_row(name):
            shared[name] = vals
        elif size.owns(header, path) or (path == '<unit>' and base_fns is not None
                                         and name not in base_fns):
            own[name] = vals
    return own, shared


def band(c, bands=BANDS):
    return next(label for lo, hi, label in bands if c >= lo and (hi is None or c <= hi))


def read_pins():
    """({(row, function): (cyclomatic, statements)}, problems)."""
    pins, problems = {}, []
    if not os.path.exists(PINS):
        return pins, ['tools/metrics/pins.txt: missing']
    with open(PINS) as f:
        for n, line in enumerate(f, 1):
            text = line.split('#', 1)[0].strip()
            if not text:
                continue
            cells = text.split()
            if cells == PIN_COLUMNS:
                continue
            if len(cells) != 4 or not (cells[2].isdigit() and cells[3].isdigit()):
                problems.append(f'pins.txt:{n}: not "{" ".join(PIN_COLUMNS)}": {line.strip()}')
                continue
            key = (cells[0], cells[1])
            if key in pins:
                problems.append(f'pins.txt:{n}: {cells[0]} {cells[1]} pinned twice')
            pins[key] = (int(cells[2]), int(cells[3]))
    return pins, problems


def write_pins(cur):
    rows = sorted(cur)
    w0 = max(len(r) for r, _ in rows)
    w1 = max(len(f) for _, f in rows)
    with open(PINS, 'w') as out:
        out.write('# Each function\'s cyclomatic complexity and statements, as Frama-C\'s\n'
                  '# Metrics gives them for the code as shipped (NDEBUG), header by header as\n'
                  '# tools/size/size.py measures them (VERIFY-081; the statements since\n'
                  '# VERIFY-248). Written by `metrics.py pin` from a run\'s metrics.csv;\n'
                  '# compared by `metrics.py run` in 2 · Platforms\' metrics job.\n')
        out.write(f'{"header".ljust(w0)} {"function".ljust(w1)} cyclomatic statements\n')
        for r, fn in rows:
            c, s = cur[(r, fn)]
            out.write(f'{r.ljust(w0)} {fn.ljust(w1)} {c:>10} {s:>10}\n')


def compare(cur):
    """(differences, statements' differences): a function measured and not
    pinned, or pinned and not measured, or whose complexity is not as
    pinned; and one whose statements are not."""
    pins, problems = read_pins()
    diffs, stmts = list(problems), []
    for key in sorted(set(cur) | set(pins)):
        r, fn = key
        if key not in pins:
            diffs.append(f'{r} {fn}: measured, complexity {cur[key][0]} and '
                         f'{cur[key][1]} statements, no pin')
        elif key not in cur:
            diffs.append(f'{r} {fn}: pinned, complexity {pins[key][0]} and '
                         f'{pins[key][1]} statements, not measured')
        else:
            if pins[key][0] != cur[key][0]:
                diffs.append(f'{r} {fn}: complexity pinned {pins[key][0]}, measured {cur[key][0]}')
            if pins[key][1] != cur[key][1]:
                stmts.append(f'{r} {fn}: statements pinned {pins[key][1]}, measured {cur[key][1]}')
    return diffs, stmts


def run(out_dir):
    size = load_size()
    os.makedirs(out_dir, exist_ok=True)
    headers = size.headers()
    tmp = tempfile.mkdtemp(prefix='canon_metrics_')
    results, failed = {}, {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=os.cpu_count() or 2) as pool:
        jobs = {pool.submit(measure_header, size, h, os.path.join(tmp, str(k))): h
                for k, h in enumerate(headers)}
        for job in concurrent.futures.as_completed(jobs):
            h = jobs[job]
            try:
                results[h] = job.result()
            except RuntimeError as e:
                failed[h] = str(e)
    shutil.rmtree(tmp, ignore_errors=True)

    rows, shared, clash = {}, {}, []
    for h in headers:
        if h not in results:
            continue
        own, sh = results[h]
        for fn, vals in own.items():
            rows[(h, fn)] = vals
        for fn, vals in sh.items():
            if fn in shared and shared[fn] != vals:
                clash.append(fn)
            shared.setdefault(fn, vals)
    for fn, vals in shared.items():
        rows[(size.shared_row(fn), fn)] = vals

    with open(os.path.join(out_dir, 'metrics.csv'), 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['header', 'function'] + FIELDS)
        for (h, fn) in sorted(rows):
            w.writerow([h, fn] + [rows[(h, fn)][c] for c in FIELDS])

    # The table: one line a header, with its most complex function and its
    # longest, each after its figure.
    table = {}
    for h in sorted({h for h, _ in rows}):
        fns = {fn: v for (r, fn), v in rows.items() if r == h}
        top = max(fns, key=lambda fn: (fns[fn]['cyclomatic'], fn))
        longest = max(fns, key=lambda fn: (fns[fn]['sloc'], fn))
        table[h] = (fns, top, longest)
    w = max([len('the most complex') - 4] + [len(top) for _, top, _ in table.values()])
    print(f'{"header":<36} {"functions":>9} {"statements":>10}  '
          f'{"the most complex":<{w + 4}}  the longest')
    for h, (fns, top, longest) in table.items():
        print(f'{h:<36} {len(fns):>9} {sum(v["sloc"] for v in fns.values()):>10}  '
              f'{fns[top]["cyclomatic"]:>3} {top:<{w}}  {fns[longest]["sloc"]:>3} {longest}')
    for h, why in sorted(failed.items()):
        print(f'{h}: not measured: {why}')
    for fn in clash:
        print(f'{fn}: a shared type\'s function measured differently by two headers')

    cyc = {k: v['cyclomatic'] for k, v in rows.items()}
    stm = {k: v['sloc'] for k, v in rows.items()}
    counts = {label: 0 for _, _, label in BANDS}
    for c in cyc.values():
        counts[band(c)] += 1
    ranked = sorted(cyc, key=lambda k: (-cyc[k], k))
    highest = '; '.join(f'{fn} ({h}) {cyc[(h, fn)]}' for h, fn in ranked[:10])
    notice('metrics',
           f'metrics: {len(cyc)} functions of {len(results)} of {len(headers)} headers, as shipped '
           f'(NDEBUG); cyclomatic complexity ' + '; '.join(f'{b}: {counts[b]}' for _, _, b in BANDS)
           + f'; statements {sum(v["sloc"] for v in rows.values())} in all')
    notice('metrics highest', f'metrics, the ten most complex: {highest}')
    # Rule 4 of NASA's Power of Ten: a function no longer than a page, about
    # 60 lines, one a statement (VERIFY-248).
    lengths = {label: 0 for _, _, label in STATEMENT_BANDS}
    for s in stm.values():
        lengths[band(s, STATEMENT_BANDS)] += 1
    ranked = sorted(stm, key=lambda k: (-stm[k], k))
    notice('metrics statements',
           'metrics, each function\'s statements (NASA\'s Power of Ten, rule 4: no more than '
           'about 60 lines, one a statement): '
           + '; '.join(f'{b}: {lengths[b]}' for _, _, b in STATEMENT_BANDS))
    notice('metrics longest', 'metrics, the ten longest: '
           + '; '.join(f'{fn} ({h}) {stm[(h, fn)]}' for h, fn in ranked[:10]))

    diffs, stmts = compare({k: (cyc[k], stm[k]) for k in rows})
    if failed:
        notice('metrics', 'not measured: ' + '; '.join(f'{h}: {why}' for h, why in sorted(failed.items())))
    if clash:
        notice('metrics', 'a shared type measured differently: ' + ' '.join(clash))
    if diffs or stmts:
        print('\n'.join(diffs + stmts))
        said = []
        if diffs:
            said.append(f'{len(diffs)} difference(s)' + ('' if ENFORCE else ', report-only')
                        + ': ' + '; '.join(diffs))
        if stmts:
            said.append(f'{len(stmts)} in statements' + ('' if STATEMENTS_ENFORCED else ', report-only')
                        + ': ' + '; '.join(stmts))
        notice('metrics pins', 'metrics pins: ' + '. '.join(said))
    else:
        notice('metrics pins', f'metrics pins: as pinned, {len(cyc)} functions, complexity and statements')
    if failed or clash:
        return 1
    return 1 if (diffs and ENFORCE) or (stmts and STATEMENTS_ENFORCED) else 0


def pin(src):
    path = os.path.join(src, 'metrics.csv')
    cur = {}
    with open(path) as f:
        for row in csv.DictReader(f):
            cur[(row['header'], row['function'])] = (int(row['cyclomatic']), int(row['sloc']))
    write_pins(cur)
    print(f'pins.txt: {len(cur)} functions, from {path}')
    return 0


def check():
    size = load_size()
    pins, problems = read_pins()
    for h in sorted({h for h, _ in pins}):
        if h not in size.SHARED_ROWS and not os.path.exists(os.path.join(ROOT, h)):
            problems.append(f'{h}: no such header')
    for p in problems:
        print(p)
    print(f'metrics pins: {len(pins)} functions in {len({h for h, _ in pins})} rows; '
          f'{len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    if len(argv) >= 1 and argv[0] == 'run':
        return run(argv[1] if len(argv) > 1 else 'metrics_out')
    if len(argv) == 2 and argv[0] == 'pin':
        return pin(argv[1])
    if argv == ['check']:
        return check()
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
