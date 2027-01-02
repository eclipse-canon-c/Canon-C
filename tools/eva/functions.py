#!/usr/bin/env python3
"""
functions.py -- which functions' contracts E-ACSL must leave out (VERIFY-453;
VERIFY-456).

E-ACSL (tools/eva/eacsl.py) translates a whole program or none of it: one
contract that it cannot translate leaves the program without any check, and
its message names the first such contract, by a line at the best. This asks
each function of a program alone (Frama-C's -e-acsl-functions, one run a
function), one that is only declared too, and leaves out those that stop. Then
it takes the program as eacsl.py does, and leaves out besides:

    together   a function that is translated alone, and not with the others: halves
               of them are asked, and halves of these, until each one is found
    compile    a function whose checks GCC refuses, as E-ACSL wrote them
    run        a function with an annotation that fails as the program runs:
               to be read, for it may be E-ACSL's translation or the contract

until the program runs to its end, or nothing more is to be left out. Where it
does not, it is taken once more with -variadic-no-translation: a function that
takes "..." is then left as it is written, where Frama-C else writes it anew, with
one va_list assigned to another, which GCC refuses.

E-ACSL can also take every number for a big one (-e-acsl-gmp-only), and then
none of them stands beside a C integer, which is what most of the stops are. It
is not done here: with Frama-C 25 such a program reads a big number that it has
freed, and crashes.

    python3 tools/eva/functions.py [PROGRAM...]
        The programs that tools/eva/eacsl_pins.txt does not say run, whole or
        without some contracts, or those named. Prints each function left out,
        and why, each program's result without them, and its line for the pins.
        It reports, and holds nothing: its exit status tells only whether the
        search itself worked. FUNCTION_SECONDS limits
        one function's run (default 60); eacsl.py's EACSL_SECONDS and
        EACSL_GCC are the program's.
"""
import collections
import os
import re
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import eacsl  # noqa: E402  (how a program is instrumented, compiled and run)
import eva  # noqa: E402  (the programs and their preprocessing)

SECONDS = int(os.environ.get('FUNCTION_SECONDS', '60'))
ROUNDS = 8        # of leaving out what does not compile, or fails
MOST = 25         # of a program's places without a sound verdict, printed
NOTICES = 'notices_functions.txt'
AS_WRITTEN = ['-variadic-no-translation']
AT = re.compile(r'^\[kernel\] (\S+:\d+): (?:Failure|User Error)|^\[kernel\] Current source was: (\S+:\d+)', re.M)
IN_C = re.compile(r"In function [`'‘](?:__gen_e_acsl_)?(\w+)['’]")
FAILED_IN = re.compile(r"In function '(\w+)'\s*\n(\S+?:\d+): "
                       r"(?:Error: (.+) failed|Warning: no sound verdict for (.+) \(guess: FAIL\))")


def frama_c(program, *options):
    """Frama-C on PROGRAM with OPTIONS, E-ACSL's among them: its output, or
    None if it was not done in time."""
    cmd = ['frama-c', '-machdep', 'gcc_x86_64', '-cpp-extra-args=-std=c11 ' + eva.cpp_of(program),
           '-remove-unused-specified-functions', *eacsl.FRAMA_C, *options]
    try:
        p = subprocess.run(cmd, cwd=eacsl.ROOT, capture_output=True, text=True, timeout=SECONDS)
    except subprocess.TimeoutExpired:
        return None
    return p.stdout + p.stderr


def defined(program):
    """The functions of PROGRAM that an annotation is at or in, from the program
    as Frama-C prints it: each begins at the margin, a definition's braces are
    lines of their own, and a declaration ends with its line, or some lines on.
    What the C library declares is printed as the #include that it came from."""
    names, seen, head = [], False, ''
    for line in (frama_c(program, eva.source(program), '-print') or '').splitlines():
        seen = seen or '/*@' in line or '//@' in line
        if line[:1].isalpha() or line[:1] == '_':
            head = line
        elif head and line[:1] == ' ' and not head.endswith((';', '{')):
            head += ' ' + line.strip()      # a long head goes on, indented
        if line == '}' or head.endswith(';'):
            m = re.search(r'([A-Za-z_]\w*)\(', re.sub(r'__attribute__\s*\(\(.*?\)\)', '', head))
            if m and seen and not head.startswith('typedef') and '=' not in head.split('(')[0]:
                names.append(m.group(1))
            seen, head = False, ''
        elif line == '{':
            head += '{'
    return list(dict.fromkeys(names))


def ask(program, name):
    """What E-ACSL says of PROGRAM with NAME's contract alone: '' if it
    translates it, else why it stops, and where."""
    log = frama_c(program, '-e-acsl-functions=' + name, '-e-acsl', eva.source(program))
    if log is None:
        return f'translate: not done in {SECONDS} s'
    if 'translation done' in log:
        return ''
    at = [a or b for a, b in AT.findall(log)]
    return 'translate: ' + (eacsl.stopped(log) or 'it says nothing') + (f' [{at[0]}]' if at else '')


def together(program, names, more):
    """Of NAMES, each of which E-ACSL translates alone, those that it does not
    translate with the others, and what it says then."""
    kept, left = [], {}

    def take(some):
        log = frama_c(program, *more, '-e-acsl-functions=' + ','.join(kept + some), '-e-acsl', eva.source(program))
        if log is not None and 'translation done' in log:
            kept.extend(some)
        elif len(some) == 1:
            left[some[0]] = 'together: ' + ('not done in time' if log is None else eacsl.stopped(log) or 'it says nothing')
        else:
            take(some[:len(some) // 2])
            take(some[len(some) // 2:])
    if names:
        take(list(names))
    return left


def read(path):
    try:
        with open(path, encoding='utf-8', errors='replace') as f:
            return f.read()
    except OSError:
        return ''


def refused(log):
    """The functions of whose code GCC says an error, each with its first."""
    found, at = {}, None
    for line in log.splitlines():
        m = IN_C.search(line)
        if m:
            at = m.group(1)
        elif ' error: ' in line and at:
            found.setdefault(at, ' '.join(line.split(' error: ', 1)[1].split())[:120])
    return found


def rest(program, markers, names, out, more):
    """PROGRAM's run without the functions OUT, which are added to until it
    runs to its end: eacsl.py's summary of the last run. MORE is what Frama-C
    is told besides, and NAMES the functions that may be left out."""
    stem, asked = os.path.join(eacsl.OUT, program), False
    for _ in range(ROUNDS):
        s = eacsl.one(program, markers, more, names=out)
        if s['ok'] or not s['instrumented'] and asked:
            break
        if not s['instrumented']:
            asked, new = True, together(program, [n for n in names if n not in out], more)
        elif s['compiled']:
            new = {n: f'run: {kind or doubt} at {at}'
                   for n, at, kind, doubt in reversed(FAILED_IN.findall(read(stem + '.err')))}
        else:
            new = {n: 'compile: ' + e for n, e in refused(read(stem + '.log')).items()}
        new = {n: r for n, r in new.items() if n in names and n not in out}
        if not new:
            break
        out.update(new)
    return s


def first(program, markers, names, stops):
    """PROGRAM without the functions of STOPS and what else must go; and if it
    does not end so, as its "..." are written: the functions left out, the
    last summary, and what either try gave."""
    tries = []
    for more in ([], AS_WRITTEN):
        out = dict(stops)
        s = rest(program, markers, names, out, more)
        tries.append(f'{"as written, " if more else ""}{len(out)} of {len(names)} left out, and the rest {result(s)}')
        if s['ok']:
            break
    return out, s, '; '.join(tries)


def result(s):
    """A run's result in words, with its checks."""
    r = eacsl.result_of(s)
    return f'runs, {s["checks"]} checks' if r == 'runs' else f'gives "{r}"' + (
        f' ({s["reason"] or str(len(s["failed"])) + " failed, " + str(len(s["unsound"])) + " not sound"})'
        if s['compiled'] else '')


def main(programs):
    pins, _ = eacsl.read_pins()
    programs = programs or [p for p in sorted(eva.PROGRAMS)
                            if pins.get(p) != 'runs' and not eacsl.left_out(pins.get(p))]
    unknown = [p for p in programs if p not in eva.PROGRAMS]
    if unknown:
        print('no such program: ' + ', '.join(unknown))
        return 2
    os.makedirs(eacsl.OUT, exist_ok=True)
    markers = os.path.abspath(os.path.join(eacsl.OUT, 'eacsl_markers.o'))
    c = subprocess.run(['gcc', '-std=c11', '-O2', '-c', eacsl.MARKERS, '-o', markers],
                       capture_output=True, text=True)
    if c.returncode != 0:
        print(c.stdout + c.stderr)
        return 1
    start = time.time()
    with ThreadPoolExecutor(max_workers=max(1, os.cpu_count() or 1)) as pool:
        def each(f, xs):
            return dict(zip(xs, pool.map(f, xs)))
        names = each(defined, programs)
        for p in [p for p in programs if not names[p]]:
            print(f'{p}: no function found: {eacsl.stopped(frama_c(p, eva.source(p), "-print") or "") or "nothing said"}')
        pairs = [(p, n) for p in programs for n in names[p]]
        said = each(lambda x: ask(*x), pairs)
        runs = each(lambda p: first(p, markers, names[p], {n: said[p, n] for n in names[p] if said[p, n]}), programs)
        out = {p: runs[p][0] for p in programs}

    why = {}                       # a function and its reason, and the programs that have it
    for p in programs:
        for n, r in out[p].items():
            why.setdefault((n, r), []).append(p)
    for (n, r), ps in sorted(why.items()):
        print(f'left out: {n}: {r}; in {" ".join(ps)}')
    for p in programs:
        for f in runs[p][1]['failed']:
            print(f'failed: {p}: {f["file"]}:{f["line"]} {f["kind"]}: {f["predicate"]}')
        if runs[p][1]['unsound']:
            doubts = collections.Counter(FAILED_IN.findall(read(os.path.join(eacsl.OUT, p + '.err'))))
            for (n, at, kind, doubt), k in doubts.most_common(MOST):
                print(f'no verdict: {p}: in {n} at {at}: {kind or doubt}, {k} times')
    lines = [f'{p}: {runs[p][2]}' for p in programs]
    for line in lines:
        print(line)
    for p in programs:
        print(f'pin: {p:<15} {eacsl.result_of(runs[p][1])}'
              + (f', without: {" ".join(sorted(out[p]))}' if out[p] and not runs[p][1]['ok'] else ''))
    good = [p for p in programs if runs[p][1]['ok']]
    head = (f'{len(good)} of {len(programs)} programs run, {sum(runs[p][1]["checks"] for p in good)} checks; '
            f'{len({n for p in programs for n in out[p]})} functions left out of one or more; '
            f'{len(pairs)} asked alone, {round(time.time() - start)} s')
    print(head)
    with open(NOTICES, 'w', encoding='utf-8') as f:
        f.write(f'::notice title=e-acsl by function::{head}\n')
        f.write(f'::notice title=e-acsl without them::{"; ".join(lines)[:eacsl.CUT]}\n')
        f.write('::notice title=e-acsl left out::'
                + '; '.join(f'{n} ({r[:70]})' for n, r in sorted(why))[:eacsl.CUT] + '\n')
    return 0 if all(names[p] for p in programs) else 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
