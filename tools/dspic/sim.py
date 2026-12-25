#!/usr/bin/env python3
"""
sim.py -- the test suite on dsPIC33 under MPLAB X's simulator, measured
('69, VERIFY-358).

`2 · Platforms`' dspic job compiles Tier 0 for the 16-bit dsPIC core with
Microchip's XC-DSC and runs nothing: QEMU has no model of it. Microchip's
own simulator comes with MPLAB X, whose command-line debugger, MDB, drives
it from a file of commands (Microchip's guide DS-50002102). With MPLAB X
come the device family packs, which hold what XC-DSC needs to link for a
real device; with them XC-DSC also compiles for the dsPIC33A, whose core
has 32 bits, and with it a size_t that every tier of the library takes.

    python3 tools/dspic/sim.py look                   what MPLAB X brought
    python3 tools/dspic/sim.py probe DEVICE...        a program, three ways to end it
    python3 tools/dspic/sim.py suite DEVICE BUILD...  each test of CMakeLists.txt

MPLABX names MPLAB X's directory, and xc-dsc-gcc is on the PATH. "look"
prints MDB's commands, the packs for 16-bit devices, and where each of
DEVICES has its linker script. "probe" builds a program that prints the
device's type sizes, what its double does with a NaN, and counts a million
steps, and runs it: once ended by main's return, as XC-DSC's start code
ends it; once by sim.c's software breakpoint; once by a breakpoint of
MDB's on canon_dspic_done(). "suite" builds the tests with CMake and runs
each, linked with sim.c, in a session of MDB of its own, WORKERS at a
time. UART 1, where XC-DSC's C library writes stdout, goes to a file.

It measures, and scores nothing: it fails only where it cannot start, no
MPLAB X or no compiler. Its output is dspic_sim_out/ and the log.
"""
import concurrent.futures
import functools
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import threading
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'cortexm'))
import cortexm  # noqa: E402  (the steps the runners share)

OUT = os.path.abspath('dspic_sim_out')
GCC, NM = 'xc-dsc-gcc', 'xc-dsc-nm'
WAIT = 90             # seconds MDB waits for a test to halt
SESSION = 240         # seconds a session of MDB may take, start and all
WORKERS = 3           # sessions at a time in "suite"
BUILDS = cortexm.BUILDS
SMALL = '-mlarge-code -mlarge-data -mlarge-scalar'   # 16-bit devices
# The devices: MDB's name, the core, and the link's heap and least stack.
DEVICES = {
    '33CK256MP508': ('dsPIC33CK256MP508', 16, 4096, 1024),
    '33EP512MU810': ('dsPIC33EP512MU810', 16, 8192, 2048),
    '24EP512GU810': ('PIC24EP512GU810', 16, 8192, 2048),
    '33AK128MC106': ('dsPIC33AK128MC106', 32, 4096, 2048),
    '33AK512MPS512': ('dsPIC33AK512MPS512', 32, 16384, 4096),
}
# The watchdog, off or left to the program, as the families name it; the
# first the compiler takes at a device is linked there.
WATCHDOG = ('FWDTEN = ON_SW', 'FWDTEN = SWON', 'FWDTEN = OFF', 'WDTEN = SW', 'WDTEN = OFF',
            'WDTEN = SWDTEN')
PROBE = r'''#include <float.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

volatile int canon_number = 0x1234;
char canon_text[] = "a text in memory";

int main(void)
{
    volatile double nan_v = NAN, third = 1.0 / 3.0;
    volatile unsigned long steps = 0;
    double a = nan_v, b = nan_v;
    void *p = malloc(100);

    printf("dspic probe: int %u, long %u, long long %u, pointer %u, size_t %u, double %u "
           "(DBL_DIG %d), long double %u, char %s; malloc(100) %s; a NaN: != itself %d, "
           "== itself %d, isnan %d; 1/3 %.17g; %%llu %llu\n",
           (unsigned)sizeof(int), (unsigned)sizeof(long), (unsigned)sizeof(long long),
           (unsigned)sizeof(void *), (unsigned)sizeof(size_t), (unsigned)sizeof(double),
           (int)DBL_DIG, (unsigned)sizeof(long double), (CHAR_MIN == 0) ? "unsigned" : "signed",
           (p != NULL) ? "given" : "refused", a != b, a == b, isnan(a) ? 1 : 0, third,
           12345678901234567ULL);
    while (steps < 1000000UL) { steps++; }
    printf("dspic probe: %lu steps\n", steps);
    fprintf(stderr, "dspic probe: and stderr\n");
    canon_number = 0x5aa5;
    return 3;
}
'''
STATUS = re.compile(r'^canon-dspic: exit (-?\d+)$')
ABORT = re.compile(r'^canon-dspic: abort$')
sh, rel, shown = cortexm.sh, cortexm.rel, cortexm.shown


def mplabx():
    root = os.environ.get('MPLABX', '')
    mdb = os.path.join(root, 'mplab_platform', 'bin', 'mdb.sh')
    if not root or not os.path.exists(mdb):
        raise RuntimeError(f'MPLABX ({root or "unset"}) holds no mplab_platform/bin/mdb.sh')
    return root, mdb


def session(commands, work, limit=SESSION, home=None):
    """One session of MDB, its commands from a file: (output, seconds,
    whether it was stopped at limit). home is a home directory of its
    own for the session, for more than one at a time."""
    os.makedirs(work, exist_ok=True)
    script = os.path.join(work, 'mdb.txt')
    with open(script, 'w', encoding='utf-8') as f:
        f.write('\n'.join(commands) + '\n')
    env = dict(os.environ)
    if home:
        os.makedirs(home, exist_ok=True)
        env.update(HOME=home, JAVA_TOOL_OPTIONS=(env.get('JAVA_TOOL_OPTIONS', '')
                                                 + f' -Duser.home={home}').strip())
    start, stopped = time.time(), False
    p = subprocess.Popen([mplabx()[1], script], cwd=work, env=env, stdin=subprocess.DEVNULL,
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, start_new_session=True)
    try:
        out = p.communicate(timeout=limit)[0]
    except subprocess.TimeoutExpired:
        stopped = True
        os.killpg(p.pid, 9)        # mdb.sh and the Java it starts
        out = p.communicate()[0]
    text = out.decode('utf-8', 'replace')
    with open(os.path.join(work, 'mdb.log'), 'w', encoding='utf-8') as f:
        f.write(text)
    return text, time.time() - start, stopped


def simulate(name, elf, work, breakpoint=None, after=(), home=None):
    """The ELF file at a device: what it wrote to UART 1, MDB's output, the
    seconds, and whether the session was stopped."""
    os.makedirs(work, exist_ok=True)
    text = os.path.join(work, 'uart.txt')
    if os.path.exists(text):
        os.remove(text)
    # MDB tells a file's kind by its name's end.
    run = os.path.join(work, 'program.elf')
    if os.path.abspath(elf) != run:
        shutil.copyfile(elf, run)
    commands = ['set uart1io.uartioenabled true', 'set uart1io.output file',
                f'set uart1io.outputfile {text}', f'Device {DEVICES[name][0]}', 'Hwtool SIM',
                f'Program "{run}"']
    if breakpoint:
        commands.append(f'Break {breakpoint}')
    commands += ['Run', f'Wait {WAIT * 1000}', 'Halt', *after, 'Quit']
    out, seconds, stopped = session(commands, work, home=home)
    got = ''
    if os.path.exists(text):
        with open(text, encoding='utf-8', errors='replace') as f:
            got = f.read()
    return got, out, seconds, stopped


def status(text):
    """What the program's own last line says: N, "abort", or None."""
    found = None
    for line in text.splitlines():
        m = STATUS.match(line.strip())
        if m:
            found = int(m.group(1))
        elif ABORT.match(line.strip()):
            found = 'abort'
    return found


@functools.lru_cache(None)
def pack_of(name):
    """The pack that holds the device's linker script: (its xc16 or xcdsc
    directory for -mdfp, the script), the newest where there are more."""
    root, _ = mplabx()
    hits = sorted(glob.glob(os.path.join(root, 'packs', 'Microchip', '*', '*', '*', '**',
                                         f'p{name}.gld'), recursive=True))
    if not hits:
        return None, None
    parts = hits[-1][len(os.path.join(root, 'packs', 'Microchip')) + 1:].split(os.sep)
    return os.path.join(root, 'packs', 'Microchip', *parts[:3]), hits[-1]


def flags(name):
    dfp, _ = pack_of(name)
    f = [f'-mcpu={name}', f'-mdfp={dfp}', '-fno-short-double']
    return f + (SMALL.split() if DEVICES[name][1] == 16 else [])


def link_flags(name):
    _, _, heap, stack = DEVICES[name]
    return [f'-Wl,--script=p{name}.gld,--heap={heap},--stack={stack}']


def compiled(cmd, what):
    r = sh(cmd)
    text = '\n'.join(line for line in (r.stdout + r.stderr).splitlines() if line.strip())
    print(f'  {what}: status {r.returncode}' + (', no message' if not text else ''))
    shown('\n'.join(rel(line) for line in text.splitlines()[:20]))
    return r.returncode == 0


def watchdog(name, work):
    """config.o, the watchdog's bits as the device names them, or None."""
    src, obj = os.path.join(work, 'config.c'), os.path.join(work, 'config.o')
    for bits in WATCHDOG:
        with open(src, 'w', encoding='utf-8') as f:
            f.write(f'#pragma config {bits}\n#include <xc.h>\n')
        r = sh([GCC, *flags(name), '-c', src, '-o', obj])
        said = (r.stdout + r.stderr).strip()
        if r.returncode == 0 and not said:
            print(f'  the watchdog: #pragma config {bits}')
            return obj
        print(f'  #pragma config {bits}: status {r.returncode}: '
              + ' | '.join(rel(line) for line in said.splitlines()[:2]))
    return None


def support(name, work, define=()):
    """sim.o, and the link flags of a test."""
    os.makedirs(work, exist_ok=True)
    obj = os.path.join(work, 'sim.o')
    if not compiled([GCC, *flags(name), *define, '-std=c99', '-g', '-O1', '-c',
                     os.path.join(HERE, 'sim.c'), '-o', obj], 'sim.c'):
        return None
    objects = [obj] + [o for o in [watchdog(name, work)] if o]
    return objects + ['-Wl,--wrap=main', '-Wl,--wrap=exit', '-Wl,--wrap=abort'] + link_flags(name)


def look():
    root, _ = mplabx()
    print(f'MPLAB X: {root}: ' + ' '.join(sorted(os.listdir(root))))
    licences = sorted(f for f in glob.glob(os.path.join(root, '**', '*[Ll][Ii][Cc][Ee][Nn][SsCc][Ee]*'),
                                           recursive=True)
                      if os.path.isfile(f) and f[len(root):].count(os.sep) <= 4)
    print(f'--- files named for a licence: {len(licences)}')
    for f in licences[:12]:
        print(f'    {f[len(root):]}, {os.path.getsize(f)} bytes')
    texts = [f for f in licences if f.lower().endswith(('.txt', '.md', '.rtf', '.htm', '.html'))]
    for f in texts[:2]:
        print(f'--- {f[len(root):]}, as it is, 400 lines at most')
        with open(f, encoding='utf-8', errors='replace') as t:
            shown('\n'.join(line.rstrip()[:400] for line in t.read().splitlines()[:400]))
    out, seconds, stopped = session(['help', 'Quit'], os.path.join(OUT, 'look'))
    print(f'--- mdb.sh, "help": {seconds:.0f} s' + (', stopped' if stopped else ''))
    shown('\n'.join(out.splitlines()[:150]))
    packs = os.path.join(root, 'packs', 'Microchip')
    names = sorted(os.listdir(packs)) if os.path.isdir(packs) else []
    print(f'--- {len(names)} packs in packs/Microchip; those of 16-bit and dsPIC33A devices:')
    for n in names:
        if re.match(r'(ds)?PIC(24|30|33)|SIM', n, re.I):
            print(f'    {n}: ' + ' '.join(sorted(os.listdir(os.path.join(packs, n)))))
    r = sh([GCC, '--version'])
    print((r.stdout.splitlines() or [f'{GCC}: not found'])[0])
    found = []
    for name in DEVICES:
        dfp, script = pack_of(name)
        print(f'    {name}: ' + (f'{rel(dfp)}; {rel(script)}' if dfp else 'no linker script'))
        if dfp:
            found.append(name)
    print(f'::notice title=dspic-sim look::MPLAB X at {root}: MDB answered in {seconds:.0f} s; '
          f'{len(names)} packs; a linker script for {", ".join(found) or "none"} of '
          f'{", ".join(DEVICES)}')


def probe(name):
    work = os.path.join(OUT, 'probe-' + name)
    os.makedirs(work, exist_ok=True)
    print(f'::group::{name}')
    said = []
    dfp, script = pack_of(name)
    if not dfp:
        print('  no linker script in any pack')
        print('::endgroup::')
        return f'{name}: no pack'
    print(f'  pack {dfp}\n  flags {" ".join(flags(name))} {" ".join(link_flags(name))}')
    src = os.path.join(work, 'probe.c')
    with open(src, 'w', encoding='utf-8') as f:
        f.write(PROBE)
    ends = (('return', None, None),
            ('software breakpoint', (), None),
            ('MDB breakpoint', ('-DCANON_DSPIC_NO_SOFTWARE_BREAKPOINT',), 'canon_dspic_done'))
    for what, define, stop in ends:
        d = os.path.join(work, what.replace(' ', '-'))
        os.makedirs(d, exist_ok=True)
        elf = os.path.join(d, 'probe.elf')
        print(f'  == ended by {what}')
        if define is None:
            wd = watchdog(name, d)
            link = ([wd] if wd else []) + link_flags(name)
        else:
            link = support(name, d, define)
        if link is None or not compiled([GCC, *flags(name), '-std=c99', '-g', '-O1', '-Wall', src,
                                         *link, '-o', elf, '-lm'], 'the probe'):
            said.append(f'{what}: not built')
            continue
        after = ['Print canon_number', 'Print /x canon_number', 'Print /s canon_text', 'Print PC']
        got, out, seconds, stopped = simulate(name, elf, d, stop, after)
        print(f'  UART 1, {len(got)} byte(s):')
        shown(got)
        print(f'  MDB, {seconds:.0f} s' + (', stopped at the limit' if stopped else '') + ':')
        shown('\n'.join(out.splitlines()[:90 if what == 'return' else 45]))
        lines = [line for line in got.splitlines() if line.strip()]
        said.append(f'{what}: {len(lines)} line(s), status {status(got)}, {seconds:.0f} s')
        if what == 'return' and lines:
            said.append(lines[0].strip())
    print('::endgroup::')
    return f'{name}: ' + '; '.join(said)


def suite(name, build):
    t0 = time.time()
    work = os.path.join(OUT, f'{name}-{build}')
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    print(f'::group::{name} {build}: build')
    link = support(name, work)
    if link is None:
        print('::endgroup::')
        return f'{name} {build}: sim.c does not compile'
    defines = ['-DCANON_LIFETIME_NO_ATOMICS']
    env = dict(os.environ, CANON_DSPIC_FLAGS=' '.join(flags(name) + defines),
               CANON_DSPIC_LINK=' '.join(link))
    b = os.path.join(work, 'build')
    r = sh(['cmake', '-S', ROOT, '-B', b, '-G', 'Unix Makefiles',
            '-DCMAKE_TOOLCHAIN_FILE=' + os.path.join(HERE, 'toolchain.cmake'),
            '-DCMAKE_BUILD_TYPE=' + build], env=env)
    if r.returncode != 0:
        shown('\n'.join((r.stdout + r.stderr).splitlines()[-30:]))
        print('::endgroup::')
        return f'{name} {build}: CMake does not configure'
    r = sh(['cmake', '--build', b, '--parallel', str(os.cpu_count() or 2), '--', '-k'], env=env)
    with open(work + '.build.log', 'w', encoding='utf-8') as f:
        f.write(r.stdout + r.stderr)
    tests = cortexm.listed(b)
    built = [t for t in tests if os.path.exists(t['command'][-1])]
    reasons = {}
    for t in tests:
        if t not in built:
            why = why_not_built(b, t['name'], env)
            reasons.setdefault(why, []).append(t['name'])
    for why, which in sorted(reasons.items(), key=lambda kv: -len(kv[1])):
        print(f'  not built ({len(which)}): {", ".join(which)}\n      {why}')
    print('::endgroup::')
    minutes_built = (time.time() - t0) / 60

    slots, lock = list(range(WORKERS)), threading.Lock()

    def one(t, home):
        d = os.path.join(work, 'run', t['name'])
        got, out, seconds, stopped = simulate(name, t['command'][-1], d, 'canon_dspic_done',
                                              home=home)
        return {'name': t['name'], 'status': status(got), 'seconds': round(seconds, 1),
                'stopped': stopped, 'lines': [rel(line.rstrip()) for line in got.splitlines()],
                'mdb': out.splitlines()[-25:]}

    def at_a_time(t):
        with lock:
            slot = slots.pop()
        try:
            return one(t, os.path.join(work, f'home-{slot}'))
        finally:
            with lock:
                slots.append(slot)

    # The first few alone: where none of them ends, neither would the rest.
    rows, first = [], 2 * WORKERS
    with concurrent.futures.ThreadPoolExecutor(WORKERS) as pool:
        for part in (built[:first], built[first:]):
            if rows and all(r['status'] is None for r in rows):
                print(f'  none of the first {len(rows)} ended: the other {len(part)} not run')
                break
            rows += pool.map(at_a_time, part)
    # A test with no last line of its own, once more, alone, ten at most:
    # sessions beside each other may not be what the test did.
    again = [r['name'] for r in rows if r['status'] is None][:10]
    for i, r in enumerate(rows):
        if r['name'] in again:
            t = next(t for t in built if t['name'] == r['name'])
            alone = one(t, None)
            alone['before'] = {k: r[k] for k in ('status', 'seconds', 'stopped')}
            rows[i] = alone
    passed = [r for r in rows if r['status'] == 0]
    rest = [r for r in rows if r['status'] != 0]
    print(f'::group::{name} {build}: run')
    print('  passed: ' + (', '.join(f'{r["name"]} {r["seconds"]}' for r in passed) or 'none'))
    for r in rest:
        fails = [line for line in r['lines'] if cortexm.FAIL_LINE.match(line)]
        print(f'  --- {r["name"]}: status {r["status"]}, {len(fails)} FAIL line(s), '
              f'{r["seconds"]} s' + (', stopped' if r['stopped'] else '')
              + (f'; before, beside others: {r["before"]}' if 'before' in r else ''))
        shown('\n'.join(fails[:12] + ['(the last lines)'] + r['lines'][-8:]))
        if r['status'] is None:
            print('    (MDB)')
            shown('\n'.join(r['mdb'][-14:]))
    print('::endgroup::')
    with open(work + '.json', 'w', encoding='utf-8') as f:
        json.dump({'device': name, 'build': build, 'rows': rows, 'not_built': reasons}, f, indent=1)

    def said(r):
        n = sum(1 for line in r['lines'] if cortexm.FAIL_LINE.match(line))
        return f'{r["name"]} ' + (f'fails {n}' if isinstance(r['status'], int)
                                  else str(r['status'] or 'no status'))
    return (f'{name} {build}: {len(tests)} tests, {len(tests) - len(built)} not built, '
            f'{len(rows)} run, {len(passed)} passed, {len(rest)} not'
            + (f' ({", ".join(said(r) for r in rest[:12])}'
               + (f', and {len(rest) - 12} more' if len(rest) > 12 else '') + ')' if rest else '')
            + f'; {minutes_built:.1f} minutes to build, {(time.time() - t0) / 60:.1f} in all')


def why_not_built(b, name, env):
    r = sh(['cmake', '--build', b, '--target', name], env=env)
    for line in (r.stdout + r.stderr).splitlines():
        if (re.search(r'error:|Error:|undefined reference|will not fit|overflow|not enough|'
                      r'Link Error|out of range|cannot (find|open)', line, re.I)
                and not re.search(r'collect2|ld returned|\*\*\*', line)):
            return re.sub(r'^\S*ld(\.\w+)?: ', '', rel(line.strip()))[:300]
    return '(no error line found)'


def main(argv):
    try:
        if argv == ['look']:
            look()
        elif argv[:1] == ['probe'] and argv[1:] and all(n in DEVICES for n in argv[1:]):
            for name in argv[1:]:
                line = probe(name)
                print(f'::notice title=dspic-sim probe {name}::{line}')
        elif argv[:1] == ['suite'] and len(argv) > 2 and argv[1] in DEVICES \
                and all(b in BUILDS for b in argv[2:]):
            for build in argv[2:]:
                line = suite(argv[1], build)
                print(f'::notice title=dspic-sim {argv[1]} {build}::{line}')
        else:
            print(__doc__)
            return 2
    except RuntimeError as e:
        print(f'::error title=dspic-sim::{e}')
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
