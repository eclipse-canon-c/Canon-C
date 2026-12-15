#!/usr/bin/env python3
"""
leon.py -- the test suite on SPARC: LEON3, the processor of Europe's
spacecraft, on QEMU's model of it (VERIFY-207), and ERC32, the one before
it, on GDB's simulator of it, SIS (VERIFY-208).

SPARC V8: 32-bit, big-endian, register windows, and a trap on any
unaligned access. No package ships a compiler for it on bare metal, but
Ubuntu ships the sources of one, and tools/renesas/build.sh builds
binutils 2.42, GCC 13.3.0 (C) and newlib 4.4.0 for sparc-elf from them,
as for the Renesas cores: the author's choice of 2026-12-08, in place of
the LEON vendor's toolchain; the build gives GDB 15.1's simulator of
ERC32 too, sparc-elf-run. That toolchain is "ubuntu", the leon job's;
"bcc-2.3.1" is the vendor's, Gaisler's BCC2 2.3.1, GCC 13.2.1 and newlib
4.4.0, its tools on the PATH under the same names, sparc-elf-*, its own
board support package unused (the gaisler job, VERIFY-271), or used,
with --bsp, at LEON3 (VERIFY-272): BCC2's start files, trap table, system
calls, console and _exit in place of start.S, sys.c and leon3.ld, with
bsp_fpu.c turning the FPU on in BCC2's start-up, which keeps it as QEMU's
boot code leaves it, off (VERIFY-273, VERIFY-275), and bsp_exit.c's line
of the exit status before BCC2's _exit (VERIFY-274). --toolchain
names it, "ubuntu" if not; the first line of the compiler's --version
must be the one named. Each test of CMakeLists.txt is built with it and
run, with the support files here:

    start.S   the trap table, the window traps, `ta 3`'s flush, the set-up;
              at ERC32, the MEC's too (the watchdog off, 4 MB of RAM)
    sys.c     newlib's system calls: the UART for the output, a heap, no
              file system, _exit's status as a line of the output
    leon3.ld  64 MB of RAM at 0x40000000, the trap table first
    erc32.ld  4 MB of RAM at 0x02000000, the trap table first
    qemu.sh   QEMU's leon3_generic, on its own boot code, and the program's
              exit status from that line, QEMU's own being 0
    sis.sh    SIS, from the trap table's reset entry, and the exit status
              the same way
    bsp_exit.c  with --bsp, _exit wrapped: its status as sys.c's line,
              then BCC2's _exit
    bsp_fpu.c   with --bsp, the PSR's EF set in BCC2's start-up hook
              __bcc_init70: the FPU on before main

    leon3   -mcpu=leon3: SPARC V8 with the FPU (hard float) and CASA, on
            QEMU (qemu.sh)
    erc32   -mcpu=v7: SPARC V7, no multiply or divide instructions, with
            the FPU, on SIS (sis.sh); the support files built with
            -DCANON_ERC32

Built at the four build types of CMake: Debug (-O0), Release (-O3),
RelWithDebInfo (-O2) and MinSizeRel (-Os), with CANON_LIFETIME_NO_ATOMICS
defined: neither has a lock-free 64-bit atomic, which
CANON_LIFETIME_DEBUG's counter needs otherwise. A test passes when it
exits with status 0, within TIMEOUT seconds. Before the tests, a probe
checks that the simulator and its script carry a program's output and its
exit status, and prints the processor's version (PSR), its register
windows and FPU, SDIV's quotient of 10 by -2 at V8, the type sizes and the
byte order.

The tests that do not pass are pinned, with the reason, in pins.txt: each
line a test, the toolchains, cores and build types it holds for, and what
the test does there: "not-built", "fails N" (N the lines its output
begins with FAIL), or "times-out". A test the pins do not name must pass.
An outcome other than its pin's is a difference; with ENFORCE, a
difference fails the run, unless the run is --report-only. A run whose
compiler is not the toolchain named, that cannot configure, whose probe
fails, that finds no test, builds none, or builds a binary that is not
32-bit big-endian SPARC compiled with the core's flags, always fails.

    python3 tools/leon/leon.py run CORE [BUILD...] [--toolchain T] [--bsp] [--report-only]
    python3 tools/leon/leon.py check

CORE is leon3 or erc32, T ubuntu or bcc-2.3.1; --bsp only at leon3 with
bcc-2.3.1, its outcomes held against the same pins.

"run" writes its builds and its summaries to leon_out/, run from the
repository's root, with the toolchain on the PATH. CANON_LEON_TITLE, when
set, begins its notices' titles and its legs' lines in place of "leon":
the gaisler job's runs with Gaisler's BCC2 (VERIFY-270). CFLAGS, which
CMake reads, comes before the core's flags in the tests' compiles:
VERIFY-271's leg with -fno-ipa-sra. CANON_LEON_LINK, which leon.py sets,
gives toolchain.cmake the tests' link. The steps it shares
with tools/msp430/msp430.py and tools/cortexm/cortexm.py are those
scripts'. "check" is 8 · Records': each pin well formed, naming a test of
CMakeLists.txt and a toolchain, no two pins for the same test and leg,
and the support files there.
"""
import json
import os
import re
import shutil
import sys
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'cortexm'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'msp430'))
import cortexm  # noqa: E402  (the steps the runners share)
import msp430   # noqa: E402

PINS = os.path.join(HERE, 'pins.txt')
OUT = 'leon_out'
TITLE = os.environ.get('CANON_LEON_TITLE') or 'leon'
ENFORCE = True        # from VERIFY-207's run 1: its pins measured before it
TIMEOUT = 120         # seconds a test, under the simulator
PINNED_TIMEOUT = 60   # seconds a test pinned to time out
SHOWN = 6             # differences named in a notice

GCC = 'sparc-elf-gcc'
READELF = 'sparc-elf-readelf'
CORES = {
    'leon3': {'flags': '-mcpu=leon3', 'board': '', 'ld': 'leon3.ld', 'run': 'qemu.sh',
              'simulator': 'qemu-system-sparc', 'version': ['qemu-system-sparc', '--version'],
              'what': "QEMU's leon3_generic"},
    'erc32': {'flags': '-mcpu=v7', 'board': '-DCANON_ERC32', 'ld': 'erc32.ld',
              'run': 'sis.sh', 'simulator': 'sparc-elf-run', 'version': None,
              'what': "GDB's ERC32 simulator, SIS"},
}
DEFINES = '-DCANON_LIFETIME_NO_ATOMICS'
# The toolchains, and what the first line of their GCC's --version holds:
# the one tools/renesas/build.sh builds from Ubuntu's sources (VERIFY-207),
# and Gaisler's BCC2 2.3.1, as VERIFY-270's run found it.
TOOLCHAINS = {
    'ubuntu': '(GCC) 13.3.0',
    'bcc-2.3.1': '(bcc-v2.3.1) 13.2.1',
}
BUILDS = cortexm.BUILDS
SUPPORT = ('start.S', 'sys.c', 'leon3.ld', 'erc32.ld', 'qemu.sh', 'sis.sh', 'bsp_exit.c',
           'bsp_fpu.c', 'toolchain.cmake', 'pins.txt', 'README.md')
# With --bsp: BCC2's board support package for LEON3, which its driver
# links unless told -nostartfiles, chosen by name though it is its default.
BSP = '-qbsp=leon3'
# The tests' tmpfile(), in memory (fmemopen), as at MSP430, RX and PowerPC:
# there is no file system here (sys.c).
TMPFILE_C = os.path.join(ROOT, 'tools', 'msp430', 'tmpfile.c')
PIN = re.compile(r'^(\w+)\s+(\S+)\s+(all|leon3|erc32)\s+(\S+)\s+(not-built|fails|times-out)'
                 r'(?:\s+(\d+))?$')
PROBE = r'''#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    static const unsigned char order[4] = {1, 2, 3, 4};
    uint32_t psr, wim, fsr, word;
    unsigned windows = 0;
    int quotient = 0, dividend = 10, divisor = -2;

    __asm__ volatile ("rd %%psr, %0" : "=r"(psr));
    __asm__ volatile ("rd %%wim, %0" : "=r"(wim));
    __asm__ volatile ("st %%fsr, [%1]\n\tld [%1], %0" : "=r"(fsr) : "r"(&word) : "memory");
    /* The start file checked that WIM has 8 bits, a window each. */
    windows = 8;
    /* SDIV with a negative divisor: QEMU 8.2's divides by it as unsigned,
       and gives 0 here (QEMU's issue 2319, fixed in 8.2.6 and 9.1). */
#if defined(__sparc_v8__)
    __asm__ volatile ("sra %1, 31, %%g1\n\twr %%g1, %%y\n\tnop\n\tnop\n\tnop\n\t"
                      "sdiv %1, %2, %0" : "=r"(quotient) : "r"(dividend), "r"(divisor) : "g1");
#else
    (void)dividend;
    (void)divisor;
#endif
    memcpy(&word, order, 4);
    printf("leon probe: PSR impl %lu version %lu, %u register windows (WIM 0x%02lx), "
           "FPU version %lu, SDIV 10 / -2 = %s, byte order %s, long %u, pointer %u, "
           "long double %u, char %s, 64-bit atomic lock-free %d\n",
           (unsigned long)(psr >> 28), (unsigned long)((psr >> 24) & 0xfu), windows,
           (unsigned long)wim, (unsigned long)((fsr >> 17) & 7u),
#if defined(__sparc_v8__)
           quotient == -5 ? "-5" : quotient == 0 ? "0" : "?",
#else
           "none (V7)",
#endif
           word == 0x01020304u ? "big-endian" : word == 0x04030201u ? "little-endian" : "?",
           (unsigned)sizeof(long), (unsigned)sizeof(void *), (unsigned)sizeof(long double),
#if defined(__CHAR_UNSIGNED__)
           "unsigned",
#else
           "signed",
#endif
           (int)__GCC_ATOMIC_LLONG_LOCK_FREE);
    return 3;
}
'''
PROBE_STATUS = 3

sh, rel, shown, described = cortexm.sh, cortexm.rel, cortexm.shown, cortexm.described
run_test, why_not_built = msp430.run_test, msp430.why_not_built


def runner(core):
    """The command before a binary: the core's script."""
    return ['bash', os.path.join(HERE, CORES[core]['run'])]


def read_pins():
    """[{line, test, toolchain, core, builds, outcome, fails}], and the problems."""
    pins, problems = [], []
    with open(PINS, encoding='utf-8') as f:
        for n, line in enumerate(f, 1):
            text = line.split('#', 1)[0].strip()
            if not text:
                continue
            m = PIN.match(text)
            if not m:
                problems.append(f'pins.txt:{n}: not "TEST TOOLCHAIN CORES BUILDS OUTCOME '
                                f'[FAILS]"')
                continue
            test, toolchain, core, builds, outcome, fails = m.groups()
            if toolchain != 'all' and toolchain not in TOOLCHAINS:
                problems.append(f'pins.txt:{n}: toolchain "all" or of {", ".join(TOOLCHAINS)}')
                continue
            builds = BUILDS if builds == 'all' else tuple(builds.split(','))
            if any(b not in BUILDS for b in builds):
                problems.append(f'pins.txt:{n}: build types "all" or of {", ".join(BUILDS)}')
                continue
            if (outcome == 'fails') != (fails is not None):
                problems.append(f'pins.txt:{n}: "fails" takes a count of FAIL lines, '
                                f'"not-built" and "times-out" none')
                continue
            pins.append({'line': n, 'test': test, 'toolchain': toolchain, 'core': core,
                         'builds': builds, 'outcome': outcome,
                         'fails': int(fails) if fails is not None else None})
    return pins, problems


def matching(pins, test, toolchain, core, build):
    return [p for p in pins if p['test'] == test and p['toolchain'] in ('all', toolchain)
            and p['core'] in ('all', core) and build in p['builds']]


def expected(pins, test, toolchain, core, build):
    m = matching(pins, test, toolchain, core, build)
    return (m[0]['outcome'], m[0]['fails']) if m else ('passes', None)


def versions(core):
    out = []
    for cmd in ([GCC, '--version'], CORES[core]['version']):
        if cmd is None:
            continue
        r = sh(cmd)
        out.append(r.stdout.splitlines()[0] if r.returncode == 0 and r.stdout
                   else f'{cmd[0]}: not found')
    r = sh([GCC, '-print-multi-lib'])
    out.append('multilibs: ' + ' '.join(r.stdout.split()) if r.returncode == 0 else 'multilibs: ?')
    return out


def facts(core):
    """newlib's version, the multilib GCC links, the core's macros, and
    newlib's: whether its printf has long long (hashmap_test's %llu) and
    multibyte support (stringbuf_test's %ls)."""
    flags = CORES[core]['flags'].split()
    r = sh([GCC, *flags, '-E', '-dM', '-x', 'c', '-'], input='#include <stdio.h>\n')
    macros = dict(re.findall(r'^#define (\w+)(?: (.*))?$', r.stdout, re.M))
    keys = ('__sparc__', '__sparc_v8__', '__leon__', '__BYTE_ORDER__', '__GCC_ATOMIC_INT_LOCK_FREE',
            '__GCC_ATOMIC_LLONG_LOCK_FREE', '__SIZEOF_LONG_DOUBLE__', '_SOFT_FLOAT',
            '_WANT_IO_LONG_LONG', '_MB_CAPABLE')
    sizes = ', '.join(f'{k} {macros.get(k, "undefined")}' for k in keys)
    version = macros.get('_NEWLIB_VERSION', '?').strip('"')
    multi = sh([GCC, *flags, '-print-multi-directory']).stdout.strip()
    return f'newlib {version}; libraries {multi or "?"}; {sizes}'


def support(core, out, bsp=False):
    """start.S, sys.c and tools/msp430/tmpfile.c compiled for the core, its
    board's define with them, and its linker script beside them, link.ld;
    with bsp, bsp_exit.c, bsp_fpu.c and tmpfile.c, BCC2 giving the rest."""
    d = os.path.abspath(os.path.join(out, 'support', core + ('-bsp' if bsp else '')))
    os.makedirs(d, exist_ok=True)
    sources = ((os.path.join(HERE, 'bsp_exit.c'), os.path.join(HERE, 'bsp_fpu.c'), TMPFILE_C)
               if bsp else
               (os.path.join(HERE, 'start.S'), os.path.join(HERE, 'sys.c'), TMPFILE_C))
    for src in sources:
        r = sh([GCC, *CORES[core]['flags'].split(), *CORES[core]['board'].split(), '-std=c99',
                '-O2', '-Wall', '-Wextra', '-Werror', '-c', src, '-o',
                os.path.join(d, os.path.splitext(os.path.basename(src))[0] + '.o')])
        if r.returncode != 0:
            shown(r.stdout + r.stderr)
            raise RuntimeError(f'{core}: {rel(src)} does not compile')
    if not bsp:
        shutil.copy(os.path.join(HERE, CORES[core]['ld']), os.path.join(d, 'link.ld'))
    return d


def link_flags(sup, bsp=False):
    """The tests' link, which toolchain.cmake reads from CANON_LEON_LINK:
    start.o, sys.o and link.ld, without the toolchain's start files; or,
    with bsp, BCC2's board support package, its start files, system calls
    and linker script, bsp_fpu.o's start-up hook turning the FPU on, and
    bsp_exit.o's _exit wrapped round BCC2's. Both
    with tmpfile.o's tmpfile(). The C library by name after them, as
    CMAKE_C_STANDARD_LIBRARIES gives it there."""
    if bsp:
        return [BSP, os.path.join(sup, 'bsp_fpu.o'), os.path.join(sup, 'bsp_exit.o'),
                os.path.join(sup, 'tmpfile.o'), '-Wl,--wrap=tmpfile', '-Wl,--wrap=_exit']
    return ['-nostartfiles', '-T', os.path.join(sup, 'link.ld'),
            os.path.join(sup, 'start.o'), os.path.join(sup, 'sys.o'),
            os.path.join(sup, 'tmpfile.o'), '-Wl,--wrap=tmpfile']


def probe(core, out, sup, bsp=False):
    """Build and run a program that prints the processor's facts and exits
    with PROBE_STATUS: the simulator and the core's script must carry
    both, or no test's result means anything. Returns its line of
    output."""
    d = os.path.abspath(os.path.join(out, 'probe-' + core))
    os.makedirs(d, exist_ok=True)
    src, elf = os.path.join(d, 'probe.c'), os.path.join(d, 'probe')
    with open(src, 'w', encoding='utf-8') as f:
        f.write(PROBE)
    r = sh([GCC, *CORES[core]['flags'].split(), '-std=c99', '-O1', src, *link_flags(sup, bsp),
            '-lc', '-o', elf])
    if r.returncode != 0:
        shown(r.stdout + r.stderr)
        raise RuntimeError(f'{core}: the probe does not build')
    got = run_test({'command': runner(core) + [elf], 'cwd': d}, 60)
    lines = [line for line in got['tail'] if line.startswith('leon probe:')]
    if got['outcome'] == 'times-out' or got['rc'] != PROBE_STATUS or not lines:
        shown('\n'.join(got['tail']))
        raise RuntimeError(f'{core}: the probe exits with {got["rc"]}, not {PROBE_STATUS}, '
                           f'or prints no line: {CORES[core]["run"]} does not carry a '
                           f'program\'s output and exit status')
    if 'byte order big-endian' not in lines[0]:
        raise RuntimeError(f'{core}: the probe did not run big-endian: {lines[0]}')
    return lines[0]


def environment(core, sup, bsp=False):
    env = dict(os.environ)
    env['CANON_LEON_FLAGS'] = (CORES[core]['flags'] + ' ' + DEFINES).strip()
    env['CANON_LEON_LINK'] = ' '.join(link_flags(sup, bsp))
    env['CANON_LEON_RUN'] = ';'.join(runner(core))
    return env


def configure_and_build(core, build, out, env):
    b = os.path.abspath(os.path.join(out, f'{core}-{build}'))
    shutil.rmtree(b, ignore_errors=True)
    r = sh(['cmake', '-S', ROOT, '-B', b, '-G', 'Unix Makefiles',
            '-DCMAKE_TOOLCHAIN_FILE=' + os.path.join(HERE, 'toolchain.cmake'),
            '-DCMAKE_BUILD_TYPE=' + build], env=env)
    if r.returncode != 0:
        shown('\n'.join((r.stdout + r.stderr).splitlines()[-30:]))
        raise RuntimeError(f'{core} {build}: CMake does not configure')
    # -k: the tests that build are built, whatever does not.
    r = sh(['cmake', '--build', b, '--parallel', str(os.cpu_count() or 2), '--', '-k'], env=env)
    with open(b + '.build.log', 'w') as f:
        f.write(r.stdout + r.stderr)
    return b


def attributes(b, name, binary, core):
    """The binary's class, byte order and machine, and whether its test was
    compiled with the core's flags (CMake's flags.make); and their
    problems."""
    r = sh([READELF, '-h', binary])
    head = dict(re.findall(r'^\s*(Class|Data|Machine):\s*(.*?)\s*$', r.stdout, re.M))
    problems = []
    if head.get('Class') != 'ELF32' or 'big endian' not in head.get('Data', '') \
            or not head.get('Machine', '').startswith('Sparc'):
        problems.append(f'it is {head.get("Class")}, {head.get("Data")}, {head.get("Machine")}')
    flags = os.path.join(b, 'CMakeFiles', name + '.dir', 'flags.make')
    text = open(flags, encoding='utf-8').read() if os.path.exists(flags) else ''
    if CORES[core]['flags'] not in text:
        problems.append(f'its flags.make has no {CORES[core]["flags"]}')
    return (f'{head.get("Class")}, {head.get("Data")}, {head.get("Machine")}; '
            f'compiled with {CORES[core]["flags"]}'), problems


def leg(toolchain, core, build, out, env, pins, bsp=False):
    """One build type: (notice line, differences, data), or raises."""
    t0 = time.time()
    b = configure_and_build(core, build, out, env)
    tests = cortexm.listed(b)
    if not tests:
        raise RuntimeError(f'{core} {build}: CTest lists no test')
    rows = []
    for t in tests:
        want = expected(pins, t['name'], toolchain, core, build)
        if os.path.exists(t['command'][-1]):
            got = run_test(t, PINNED_TIMEOUT if want[0] == 'times-out' else TIMEOUT)
        else:
            got = {'outcome': 'not-built', 'rc': None, 'fails': None, 'fail_lines': [],
                   'why': why_not_built(b, t['name'], env), 'seconds': None}
        rows.append({'name': t['name'], 'got': got, 'want': want})
    built = [t for t in tests if os.path.exists(t['command'][-1])]
    if not built:
        raise RuntimeError(f'{core} {build}: no test built')
    attrs, attr_problems = attributes(b, built[0]['name'], built[0]['command'][-1], core)
    if attr_problems:
        raise RuntimeError(f'{core} {build}: {built[0]["name"]} is not the {core}\'s: '
                           + '; '.join(attr_problems))
    names = {t['name'] for t in tests}
    diffs = []
    for r in rows:
        got = (r['got']['outcome'], r['got']['fails'])
        if got != r['want']:
            diffs.append(f'{r["name"]} (pinned {described(*r["want"])}, {described(*got)})')
    for p in pins:
        if p['test'] not in names:
            diffs.append(f'{p["test"]} (pinned at pins.txt:{p["line"]}, not a test)')
    passed = [r for r in rows if r['got']['outcome'] == 'passes']
    failed = [r for r in rows if r['got']['outcome'] in ('fails', 'times-out')]
    unbuilt = [r for r in rows if r['got']['outcome'] == 'not-built']
    minutes = (time.time() - t0) / 60
    line = (f'{TITLE} {core} {build}: {len(rows)} tests, {len(passed)} passed, '
            f'{len(failed)} failed')
    if failed:
        line += ' (' + ', '.join(f'{r["name"]} {described(r["got"]["outcome"], r["got"]["fails"])}'
                                 .replace(' fails ', ' ') for r in failed) + ')'
    line += f', {len(unbuilt)} not built'
    if unbuilt:
        line += ' (' + ', '.join(r['name'] for r in unbuilt) + ')'
    line += '; as pinned' if not diffs else (
        f'; {len(diffs)} difference(s): ' + ', '.join(diffs[:SHOWN])
        + (f', and {len(diffs) - SHOWN} more' if len(diffs) > SHOWN else ''))
    line += f'; {minutes:.1f} minutes'
    print(line)
    print(f'--- {core} {build}: {built[0]["name"]}: {attrs}')
    ran = sorted((r for r in rows if r['got']['seconds'] is not None),
                 key=lambda r: -r['got']['seconds'])
    print(f'--- {core} {build}: seconds: '
          + ', '.join(f'{r["name"]} {r["got"]["seconds"]}' for r in ran[:10]))
    for r in failed:
        g = r['got']
        print(f'--- {r["name"]}: {g["outcome"]}, exit {g["rc"]}, '
              f'{len(g["fail_lines"])} FAIL line(s) ---')
        shown('\n'.join(g['fail_lines'][:25] + (['...'] if len(g['fail_lines']) > 25 else [])
                        + ['(the last other lines)'] + g['tail']))
    reasons = {}
    for r in unbuilt:
        reasons.setdefault(r['got']['why'][0], []).append(r['name'])
    for why, which in sorted(reasons.items(), key=lambda kv: -len(kv[1])):
        print(f'--- not built ({len(which)}): {", ".join(which)}')
        shown(why)
    if diffs:
        print(f'--- {core} {build}: differences from the pins ({len(diffs)}) ---')
        shown('\n'.join(diffs))
    data = {'toolchain': toolchain, 'bsp': bsp, 'core': core, 'build': build,
            'minutes': round(minutes, 1),
            'tests': len(rows), 'passed': [r['name'] for r in passed],
            'failed': {r['name']: described(r['got']['outcome'], r['got']['fails'])
                       for r in failed},
            'seconds': {r['name']: r['got']['seconds'] for r in rows
                        if r['got']['seconds'] is not None},
            'not_built': {r['name']: r['got']['why'] for r in unbuilt},
            'differences': diffs, 'attributes': attrs, 'line': line}
    with open(b + '.json', 'w') as f:
        json.dump(data, f, indent=1)
    return line, diffs, data


def check():
    pins, problems = read_pins()
    tests = set(cortexm.cmake_tests())
    for p in pins:
        if p['test'] not in tests:
            problems.append(f'pins.txt:{p["line"]}: {p["test"]} is not a test of CMakeLists.txt')
    for toolchain in TOOLCHAINS:
        for core in CORES:
            for build in BUILDS:
                for t in sorted({p['test'] for p in pins}):
                    m = matching(pins, t, toolchain, core, build)
                    if len(m) > 1:
                        problems.append(f'pins.txt:{m[0]["line"]},{m[1]["line"]}: {t} pinned '
                                        f'twice for {toolchain} {core} {build}')
    for f in SUPPORT:
        if not os.path.exists(os.path.join(HERE, f)):
            problems.append(f'tools/leon/{f}: no such file')
    for p in problems:
        print('  ' + p)
    print(f'leon check: {len(pins)} pins, {len(tests)} tests in CMakeLists.txt; '
          f'{len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    if argv[:1] == ['check'] and len(argv) == 1:
        return check()
    args, toolchain, report_only, bsp = [], 'ubuntu', False, False
    rest = list(argv)
    while rest:
        a = rest.pop(0)
        if a == '--toolchain' and rest:
            toolchain = rest.pop(0)
        elif a == '--report-only':
            report_only = True
        elif a == '--bsp':
            bsp = True
        else:
            args.append(a)
    if len(args) < 2 or args[0] != 'run' or args[1] not in CORES \
            or toolchain not in TOOLCHAINS or any(b not in BUILDS for b in args[2:]) \
            or (bsp and (args[1] != 'leon3' or toolchain != 'bcc-2.3.1')):
        print(__doc__)
        return 2
    core, builds = args[1], args[2:] or list(BUILDS)
    first = versions(core)
    for v in first:
        print(v)
    print(f'C library and core: {facts(core)}')
    print(f'Toolchain: {toolchain}; core: {core}; flags: {CORES[core]["flags"]} {DEFINES}'
          + (f'; CFLAGS before them: {os.environ["CFLAGS"]}' if os.environ.get('CFLAGS') else ''))
    if bsp:
        print(f'Board support package: BCC2\'s, {BSP}: its start files, trap table, system '
              f'calls, console and _exit; tools/leon/bsp_fpu.c\'s __bcc_init70 turning the '
              f'FPU on, tools/leon/bsp_exit.c\'s line before BCC2\'s _exit')
    print(f'Run on {CORES[core]["what"]}, through ' + ' '.join(runner(core)))
    pins, problems = read_pins()
    os.makedirs(OUT, exist_ok=True)
    all_diffs = list(problems)
    try:
        for name in (GCC, CORES[core]['simulator'], READELF, 'bash'):
            if not shutil.which(name):
                raise RuntimeError(f'{name} must be on the PATH')
        if TOOLCHAINS[toolchain] not in first[0]:
            raise RuntimeError(f'{GCC} is not {toolchain}\'s, whose --version says '
                               f'"{TOOLCHAINS[toolchain]}": {first[0]}')
        sup = support(core, OUT, bsp)
        line = probe(core, OUT, sup, bsp)
        print(line)
        print(f'::notice title={TITLE} {core} probe::{line}')
        env = environment(core, sup, bsp)
        for build in builds:
            line, diffs, _ = leg(toolchain, core, build, OUT, env, pins, bsp)
            print(f'::notice title={TITLE} {core} {build}::{line}')
            all_diffs += diffs
    except RuntimeError as e:
        print(f'::error title={TITLE} {core}::{e}')
        return 1
    if all_diffs and ENFORCE and not report_only:
        print(f'::error title={TITLE} {core}::{len(all_diffs)} difference(s) from '
              f'tools/leon/pins.txt')
        return 1
    if all_diffs:
        print(f'REPORT-ONLY: {len(all_diffs)} difference(s) from the pins, not failing '
              f'({"--report-only" if report_only else "ENFORCE is off"})')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
