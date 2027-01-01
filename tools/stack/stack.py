#!/usr/bin/env python3
"""
stack.py -- how much stack each function of the library needs (VERIFY-425).

A program for a microcontroller gives each task a stack of a fixed size, and
has to know how much a call takes. GCC knows it of each function: the size of
its frame (-fstack-usage), and which functions it still calls once the others
are inlined (-fcallgraph-info). What a call needs is the frame of the function
and of those that it calls in turn, the deepest way down.

stack.py takes it from GCC for each of the library's functions, in the units
in which tools/size/size.py measures their code: each public header alone, a
generic module instantiated for u32, every function kept, for Cortex-M0+,
Cortex-M4 and RV32 at -Os and -O2, as shipped (NDEBUG) and with the run-time
checks off. And it holds two things of all of them, without which a stack has
no bound:

- no function calls itself, by itself or through others;
- each frame has one size, known when it is compiled: no array of variable
  length, no alloca.

Not counted, since GCC does not see them: what the C library's functions need
that the library calls (memcpy, strlen, fopen, ...), and what the program's own
need that it hands to the library (a comparator, a hash, a formatter, the
contract handler). A call that ends in a jump, where the caller's frame is gone
before the other begins, is counted as a call: the figures are upper bounds.

    python3 tools/stack/stack.py run [OUT]   measure, and compare with the pins;
                                             each function's figures in OUT/stack.csv
                                             (default stack_out)
    python3 tools/stack/stack.py pin DIR     write pins.txt from a run's stack.csv
    python3 tools/stack/stack.py check       pins.txt is well formed, its headers exist
    python3 tools/stack/stack.py table       docs/stack-use.md's table, from the pins

pins.txt holds, for each header that has functions, the most that one of them
needs at each of the twelve settings, and which one it is on the Cortex-M4 at
-Os as shipped. A figure that is not as pinned fails the job. A target whose
compiler is not installed is skipped, and said so.
"""
import collections
import concurrent.futures
import csv
import os
import re
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'size'))
import size  # noqa: E402  (the units, the targets and which functions are a header's own)

PINS = os.path.join(HERE, 'pins.txt')
NAMED = 'cortex-m4/-Os/release'      # the setting whose function is named
GRAPH = '-fcallgraph-info=su'
NODE = re.compile(r'node: \{ title: "([^"]*)" label: "([^"]*)"')
EDGE = re.compile(r'edge: \{ sourcename: "([^"]*)" targetname: "([^"]*)"')
FRAME = re.compile(r'\\n(\d+) bytes \(([^)]*)\)')


def graph(path):
    """({function: (frame, what GCC says of it)}, {function: those it calls});
    a function that is only declared has no frame. Names without the file that
    GCC puts before a static one's."""
    with open(path, encoding='utf-8') as f:
        text = f.read()
    short = {t: t.rsplit(':', 1)[-1] for t, _ in NODE.findall(text)}
    frames, calls = {}, collections.defaultdict(set)
    for title, label in NODE.findall(text):
        m = FRAME.search(label)
        if m:
            frames[short[title]] = (int(m[1]), m[2])
    for a, b in EDGE.findall(text):
        calls[short.get(a, a)].add(short.get(b, b))
    return frames, calls


def needs(frames, calls):
    """{function: (bytes, the way down, the functions called that have no body
    here)}, and the cycles found."""
    done, cycles = {}, set()

    def of(f, above):
        if f in above:
            cycles.add(' -> '.join(above[above.index(f):] + (f,)))
            return 0, (f,), frozenset()
        if f not in frames:
            return 0, (), frozenset((f,))
        if f not in done:
            most, way, out = 0, (), frozenset()
            for g in sorted(calls.get(f, ())):
                b, w, o = of(g, above + (f,))
                out |= o
                if b > most:
                    most, way = b, w
            done[f] = (frames[f][0] + most, (f,) + way, out)
        return done[f]

    for f in sorted(frames):
        of(f, ())
    return done, cycles


def measure_header(cc, nm, flags, h, tmp, k):
    """[(row, function, bytes, frame, way, outside)] and the problems, for header h."""
    own, shared = size.measure_header(cc, nm, flags + [GRAPH], h, tmp, k)
    frames, calls = graph(os.path.join(tmp, f'unit{k}.ci'))
    need, cycles = needs(frames, calls)
    problems = [f'{h}: calls itself: {c}' for c in sorted(cycles)]
    problems += [f'{h}: {f}: a frame of no fixed size ({what})'
                 for f, (_, what) in sorted(frames.items()) if what != 'static']
    rows = []
    for row, functions in [(h, own)] + sorted(shared.items()):
        for f in sorted(functions):
            if f not in need:
                problems.append(f'{h}: GCC gives no frame for {f}')
                continue
            b, way, out = need[f]
            rows.append((row, f, b, frames[f][0], ' > '.join(way), ' '.join(sorted(out))))
    return rows, problems


def measure():
    """(the rows of stack.csv, the targets left out, the problems)"""
    rows, skipped, problems = [], [], set()
    hs = size.headers()
    for target, prefix, tflags in size.TARGETS:
        cc, nm = prefix + 'gcc', prefix + 'nm'
        if subprocess.run(['which', cc], capture_output=True).returncode:
            skipped.append(target)
            print(f'stack: {target}: {cc} not installed, skipped')
            continue
        for level in size.LEVELS:
            for name, cflags in size.CHECKS:
                flags = tflags + [level] + size.FLAGS + cflags
                with tempfile.TemporaryDirectory(prefix='canon_stack_') as tmp, \
                        concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 2) as pool:
                    found = list(pool.map(lambda kh: measure_header(cc, nm, flags, kh[1], tmp, kh[0]),
                                          enumerate(hs)))
                seen = set()          # a shared type's functions once, as size.py counts them
                for r, bad in found:
                    problems |= {f'{target} {level} {name}: {b}' for b in bad}
                    fresh = [x for x in r if (x[0], x[1]) not in seen]
                    seen |= {(x[0], x[1]) for x in fresh}
                    rows += [(target, level, name, *x) for x in fresh]
    return rows, skipped, sorted(problems)


HEAD = ['target', 'level', 'checks', 'header', 'function', 'bytes', 'frame', 'way', 'outside']


def figures(rows):
    """{header: {setting: most, 'function': name}}"""
    cur, named = collections.defaultdict(dict), {}
    for t, lv, cn, h, f, b, *_ in rows:
        col, b = f'{t}/{lv}/{cn}', int(b)
        if b > cur[h].get(col, -1):
            cur[h][col] = b
            if col == NAMED:
                named[h] = f
    for h in cur:
        cur[h]['function'] = named.get(h, '-')
    return cur


def columns():
    return size.columns() + ['function']


def read_pins():
    """({header: {column: value}}, problems)"""
    pins, problems, cols = {}, [], None
    if not os.path.exists(PINS):
        return pins, ['tools/stack/pins.txt: missing']
    with open(PINS, encoding='utf-8') as f:
        for n, line in enumerate(f, 1):
            cells = line.split('#', 1)[0].split()
            if not cells:
                continue
            if cells[0] == 'header':
                cols = cells[1:]
                if cols != columns():
                    problems.append(f'pins.txt:{n}: the columns are not stack.py\'s')
                continue
            if cols is None or len(cells) != len(cols) + 1 or not all(c.isdigit() for c in cells[1:-1]):
                problems.append(f'pins.txt:{n}: not a row of the columns: {line.strip()}')
                continue
            if cells[0] in pins:
                problems.append(f'pins.txt:{n}: {cells[0]} pinned twice')
            pins[cells[0]] = {c: v if c == 'function' else int(v) for c, v in zip(cols, cells[1:])}
    return pins, problems


def run(out):
    os.makedirs(out, exist_ok=True)
    rows, skipped, problems = measure()
    with open(os.path.join(out, 'stack.csv'), 'w', newline='', encoding='utf-8') as f:
        w = csv.writer(f)
        w.writerow(HEAD)
        w.writerows(rows)
    cur = figures(rows)
    for t, _, _ in size.TARGETS:
        here = sorted((-r[5], r[4], r[3], r[7]) for r in rows if r[:3] == (t, '-Os', 'release'))
        if not here:
            continue
        over = sum(-b > 128 for b, *_ in here)
        print(f'\n{t}, -Os, as shipped: {len(here)} functions; over 128 bytes: {over}')
        for b, f, h, way in here[:20]:
            print(f'  {-b:5d}  {f}  ({h}): {way}')
        print(f'::notice title=stack {t}::{t} at -Os as shipped: {len(here)} functions, none calls itself, each '
              f'frame of a fixed size; {over} need more than 128 bytes; the most: '
              + '; '.join(f'{f} {-b}' for b, f, _, _ in here[:12]))
    outside = sorted({x for r in rows for x in r[8].split()})
    print('\nCalled, and not counted: ' + ' '.join(outside))
    return compare(cur, skipped, problems)


def compare(cur, skipped, problems):
    pins, bad = read_pins()
    problems = problems + bad
    cols = [c for c in size.columns() if c.split('/')[0] not in skipped]
    cols += ['function'] if NAMED in cols else []
    diffs = []
    for h in sorted(set(cur) | set(pins)):
        if h not in pins or h not in cur:
            diffs.append(f'{h}: ' + ('measured, no pin' if h in cur else 'pinned, not measured'))
            continue
        diffs += [f'{h} {c}: {cur[h].get(c)}, pinned {pins[h].get(c)}' for c in cols if cur[h].get(c) != pins[h].get(c)]
    for p in problems:
        print(f'::error title=stack::{p}')
    for d in diffs:
        print('  ' + d)
    if diffs:
        print(f'::error title=stack::not as pinned: {len(diffs)} difference(s): ' + '; '.join(diffs[:12])
              + (' ...' if len(diffs) > 12 else ''))
    else:
        print(f'::notice title=stack pins::as pinned: {len(cur)} rows, {len(cur) * len(cols)} figures'
              + (f' ({", ".join(skipped)} not measured)' if skipped else ''))
    return 1 if diffs or problems else 0


def pin(src):
    with open(os.path.join(src, 'stack.csv'), encoding='utf-8') as f:
        cur = figures([tuple(r[c] for c in HEAD) for r in csv.DictReader(f)])
    if any(c not in row for row in cur.values() for c in columns()):
        print('stack.py pin: a setting has no figures; pin from a run that measures all of them')
        return 1
    width = max(len(h) for h in cur)
    with open(PINS, 'w', encoding='utf-8') as out:
        out.write('# The most stack that a function of each header needs, in bytes, with what it calls in\n'
                  '# the library (VERIFY-425), at each target/level/setting of tools/size/size.py, and the\n'
                  f'# function that needs it at {NAMED}. Written by `stack.py pin` from a run\'s\n'
                  '# stack.csv; compared by `stack.py run` in the embedded job. docs/stack-use.md\n')
        out.write(' '.join(['header'.ljust(width)] + columns()) + '\n')
        for h in sorted(cur):
            out.write(' '.join([h.ljust(width)] + [str(cur[h][c]).rjust(len(c)) for c in size.columns()]
                               + [cur[h]['function']]) + '\n')
    print(f'wrote tools/stack/pins.txt: {len(cur)} rows')
    return 0


def check():
    pins, problems = read_pins()
    problems += [f'{h}: no such header' for h in pins
                 if h not in size.SHARED_ROWS and not os.path.exists(os.path.join(ROOT, h))]
    for p in problems:
        print(p)
    print(f'stack pins: {len(pins)} rows; {len(problems)} problem(s)')
    return 1 if problems else 0


def table():
    """docs/stack-use.md's table, as Markdown, from the pins."""
    pins, problems = read_pins()
    if problems:
        print('\n'.join(problems))
        return 1
    print('| header | the function that needs most | Cortex-M0+ | Cortex-M4 | RV32 | Cortex-M4, checks off '
          '| Cortex-M4, -O2 |')
    print('|--------|------------------------------|-----------:|----------:|-----:|---------------------:'
          '|---------------:|')
    for h in sorted(pins, key=lambda k: (k in size.SHARED_ROWS, k)):
        r = pins[h]
        name = f'{size.SHARED_ROWS[h]}, shared' if h in size.SHARED_ROWS else f'`{h}`'
        print(f'| {name} | `{r["function"]}` | ' + ' | '.join(str(r[c]) for c in (
            'cortex-m0plus/-Os/release', 'cortex-m4/-Os/release', 'rv32imac/-Os/release',
            'cortex-m4/-Os/checks-off', 'cortex-m4/-O2/release')) + ' |')
    return 0


def main(argv):
    if len(argv) in (2, 3) and argv[1] == 'run':
        return run(argv[2] if len(argv) == 3 else 'stack_out')
    if len(argv) == 3 and argv[1] == 'pin':
        return pin(argv[2])
    if argv[1:] == ['check']:
        return check()
    if argv[1:] == ['table']:
        return table()
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
