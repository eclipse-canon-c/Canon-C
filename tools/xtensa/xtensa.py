#!/usr/bin/env python3
"""
xtensa.py -- the test suite on ESP8266's core, Xtensa's LX106, on QEMU's
sim machine (VERIFY-210).

The LX106: little-endian, the CALL0 ABI (no register windows), no FPU,
no divide instruction, and a trap on any unaligned access. Ubuntu ships
its compiler and C library: gcc-xtensa-lx106 (GCC 13.2.0, its core's
configuration built in) and picolibc-xtensa-lx106-elf (picolibc 1.8.6):
the author's choice of 2026-12-08, among ESP8266's core, a windowed Xtensa
from Ubuntu's sources and ESP32 with Espressif's own tools; ESP32's core
is in neither Ubuntu nor QEMU 8.2. That libgcc lacks 24 routines,
among them 32-bit division, 64-bit multiply and division, and the
soft-float addition, multiply and conversions: twenty are built here from
GCC's own sources, libgcc/config/xtensa/lib1funcs.S, in the release
tarball Ubuntu's gcc-13-source ships (GCC 13.3.0), with the compiler's
own definition of its core, and four, the 64-bit multiply and divisions,
are libgcc.c's. Each test of CMakeLists.txt is built and run, with the
support files here:

    start.S    the reset vector, in the sim machine's system ROM; the
               stack, VECBASE at the vector table and PS; the vectors,
               any exception ending the run, its cause on the output, with
               exit status 70; then picolibc's start, _start
    sys.c      picolibc's streams and system calls through QEMU's
               semihosting (SIMCALL): the output, the host's files, the
               exit status; no unlink, so no remove
    libgcc.c   the 64-bit multiply and divisions libgcc lacks
    xtensa.ld  the program in 64 MB of the system RAM at 0x60000000,
               literals before their code, the stack at the top
    qemu.sh    QEMU's sim machine with the lx106 CPU, semihosting on;
               QEMU's exit status, the program's

    lx106   Ubuntu's xtensa-lx106-elf-gcc with picolibc's specs

Built at the four build types of CMake: Debug (-O0), Release (-O3),
RelWithDebInfo (-O2) and MinSizeRel (-Os), with CANON_LIFETIME_NO_ATOMICS
defined: the LX106 has no lock-free atomic at all. A test passes when it
exits with status 0, within TIMEOUT seconds. Before the tests, a probe
checks that QEMU and qemu.sh carry a program's output and its exit
status, and prints the byte order, the type sizes, a 64-bit division and
a double's quotient, which take the routines built here, and whether a
file written through semihosting reads back.

The tests that do not pass are pinned, with the reason, in pins.txt: each
line a test, the cores and build types it holds for, and what the test
does there: "not-built", "fails N" (N the lines its output begins with
FAIL), or "times-out". A test the pins do not name must pass. An outcome
other than its pin's is a difference; with ENFORCE, a difference fails the
run, unless the run is --report-only. A run that cannot configure, whose
probe fails, that finds no test, builds none, or builds a binary that is
not 32-bit little-endian Xtensa compiled with the core's flags, always
fails.

    python3 tools/xtensa/xtensa.py run lx106 [BUILD...] [--report-only]
    python3 tools/xtensa/xtensa.py check

"run" writes its builds and its summaries to xtensa_out/, run from the
repository's root; GCC's release tarball is found in /usr/src/gcc-13, as
gcc-13-source installs it, or where CANON_GCC_TARBALL names. The steps it
shares with tools/msp430/msp430.py and tools/cortexm/cortexm.py are those
scripts'. "check" is 8 · Records': each pin well formed, naming a test of
CMakeLists.txt, no two pins for the same test and leg, and the support
files there.
"""
import glob
import json
import os
import re
import shutil
import sys
import tarfile
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'cortexm'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'msp430'))
import cortexm  # noqa: E402  (the steps the runners share)
import msp430   # noqa: E402

PINS = os.path.join(HERE, 'pins.txt')
OUT = 'xtensa_out'
ENFORCE = True        # from VERIFY-210's run 1: its pins measured before it
TIMEOUT = 120         # seconds a test, under QEMU
PINNED_TIMEOUT = 60   # seconds a test pinned to time out
SHOWN = 6             # differences named in a notice

GCC = 'xtensa-lx106-elf-gcc'
READELF = 'xtensa-lx106-elf-readelf'
QEMU = 'qemu-system-xtensa'
SPECS = '/usr/lib/xtensa-lx106-elf/picolibc.specs'
CORES = {
    'lx106': {'flags': f'--specs={SPECS}', 'what': "QEMU's sim machine with the lx106 CPU"},
}
DEFINES = '-DCANON_LIFETIME_NO_ATOMICS'
BUILDS = cortexm.BUILDS
SUPPORT = ('start.S', 'sys.c', 'libgcc.c', 'xtensa.ld', 'qemu.sh', 'toolchain.cmake',
           'pins.txt', 'README.md')
PIN = re.compile(r'^(\w+)\s+(all|lx106)\s+(\S+)\s+(not-built|fails|times-out)'
                 r'(?:\s+(\d+))?$')
# The routines Ubuntu's libgcc for xtensa-lx106 lacks, by the member of
# GCC's lib1funcs.S that gives them, and libgcc.c's.
LIB1 = {
    'divsi3': ['__divsi3'], 'udivsi3': ['__udivsi3'], 'umodsi3': ['__umodsi3'],
    'umulsidi3': ['__umulsidi3'], 'addsubsf3': ['__addsf3', '__subsf3'],
    'mulsf3': ['__mulsf3'], 'fixunssfsi': ['__fixunssfsi'],
    'floatsisf': ['__floatsisf', '__floatunsisf'], 'addsubdf3': ['__adddf3', '__subdf3'],
    'muldf3': ['__muldf3'], 'divdf3': ['__divdf3'], 'fixdfsi': ['__fixdfsi'],
    'fixunsdfsi': ['__fixunsdfsi'], 'floatsidf': ['__floatsidf', '__floatunsidf'],
    'truncdfsf2': ['__truncdfsf2'], 'extendsfdf2': ['__extendsfdf2'],
}
LIBGCC_C = ['__muldi3', '__divdi3', '__udivdi3', '__umoddi3']
LIB1_FILES = ('lib1funcs.S', 'ieee754-df.S', 'ieee754-sf.S', 'xtensa-config-builtin.h')
PROBE = r'''#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    static const unsigned char order[4] = {1, 2, 3, 4};
    volatile unsigned long long big = 1ULL << 60;
    volatile unsigned long long seven = 7;
    volatile double one = 1.0, three = 3.0;
    uint32_t word;
    char back[8] = "";
    FILE *f;
    int files, removed;

    memcpy(&word, order, 4);
    f = fopen("probe.txt", "w+");
    files = f != NULL && fputs("probe", f) >= 0 && fseek(f, 0L, SEEK_SET) == 0
            && fread(back, 1, 5, f) == 5 && memcmp(back, "probe", 5) == 0;
    if (f != NULL)
        fclose(f);
    removed = remove("probe.txt") == 0;
    printf("xtensa probe: byte order %s, long %u, pointer %u, long double %u, char %s, "
           "64-bit atomic lock-free %d, 2^60 / 7 = %llu, 1.0 / 3 = %.10f, "
           "a file through semihosting %s, remove %s\n",
           word == 0x01020304u ? "big-endian" : word == 0x04030201u ? "little-endian" : "?",
           (unsigned)sizeof(long), (unsigned)sizeof(void *), (unsigned)sizeof(long double),
#if defined(__CHAR_UNSIGNED__)
           "unsigned",
#else
           "signed",
#endif
           (int)__GCC_ATOMIC_LLONG_LOCK_FREE, big / seven, one / three,
           files ? "yes" : "no", removed ? "yes" : "no");
    return 3;
}
'''
PROBE_STATUS = 3

sh, rel, shown, described = cortexm.sh, cortexm.rel, cortexm.shown, cortexm.described
run_test, why_not_built = msp430.run_test, msp430.why_not_built


def runner(core):
    """The command before a binary: qemu.sh."""
    return ['bash', os.path.join(HERE, 'qemu.sh')]


def read_pins():
    """[{line, test, core, builds, outcome, fails}], and the problems."""
    pins, problems = [], []
    with open(PINS, encoding='utf-8') as f:
        for n, line in enumerate(f, 1):
            text = line.split('#', 1)[0].strip()
            if not text:
                continue
            m = PIN.match(text)
            if not m:
                problems.append(f'pins.txt:{n}: not "TEST CORES BUILDS OUTCOME [FAILS]"')
                continue
            test, core, builds, outcome, fails = m.groups()
            builds = BUILDS if builds == 'all' else tuple(builds.split(','))
            if any(b not in BUILDS for b in builds):
                problems.append(f'pins.txt:{n}: build types "all" or of {", ".join(BUILDS)}')
                continue
            if (outcome == 'fails') != (fails is not None):
                problems.append(f'pins.txt:{n}: "fails" takes a count of FAIL lines, '
                                f'"not-built" and "times-out" none')
                continue
            pins.append({'line': n, 'test': test, 'core': core, 'builds': builds,
                         'outcome': outcome,
                         'fails': int(fails) if fails is not None else None})
    return pins, problems


def matching(pins, test, core, build):
    return [p for p in pins if p['test'] == test and p['core'] in ('all', core)
            and build in p['builds']]


def expected(pins, test, core, build):
    m = matching(pins, test, core, build)
    return (m[0]['outcome'], m[0]['fails']) if m else ('passes', None)


def versions(core):
    out = []
    for cmd in ([GCC, '--version'], [QEMU, '--version']):
        r = sh(cmd)
        out.append(r.stdout.splitlines()[0] if r.returncode == 0 and r.stdout
                   else f'{cmd[0]}: not found')
    return out


def facts(core):
    """picolibc's version, and the core's macros."""
    flags = CORES[core]['flags'].split()
    r = sh([GCC, *flags, '-E', '-dM', '-x', 'c', '-'], input='#include <stdio.h>\n')
    macros = dict(re.findall(r'^#define (\w+)(?: (.*))?$', r.stdout, re.M))
    keys = ('__XTENSA_CALL0_ABI__', '__XTENSA_WINDOWED_ABI__', '__XTENSA_EL__',
            '__XTENSA_SOFT_FLOAT__', '__XCHAL_HAVE_DIV32', '__XCHAL_HAVE_MUL32',
            '__CHAR_UNSIGNED__', '__GCC_ATOMIC_INT_LOCK_FREE', '__GCC_ATOMIC_LLONG_LOCK_FREE',
            '__SIZEOF_LONG_DOUBLE__')
    sizes = ', '.join(f'{k} {macros.get(k, "undefined")}' for k in keys)
    version = macros.get('__PICOLIBC_VERSION__', '?').strip('"')
    return f'picolibc {version}; {sizes}'


def libgcc_report():
    """How many of the routines built here Ubuntu's libgcc lacks."""
    path = sh([GCC, '-print-libgcc-file-name']).stdout.strip()
    r = sh([GCC.replace('-gcc', '-nm'), path])
    defined = set(re.findall(r'^[0-9a-f]+ T (\S+)$', r.stdout, re.M))
    wanted = [s for names in LIB1.values() for s in names] + LIBGCC_C
    missing = [s for s in wanted if s not in defined]
    return (f'Ubuntu\'s libgcc lacks {len(missing)} of the {len(wanted)} routines built here '
            f'({len(LIB1)} members of GCC\'s lib1funcs.S, and libgcc.c)')


def gcc_tarball():
    """GCC's release tarball, as gcc-13-source installs it."""
    named = os.environ.get('CANON_GCC_TARBALL')
    found = [named] if named else sorted(glob.glob('/usr/src/gcc-13/gcc-13.*.tar.xz'))
    if len(found) != 1 or not os.path.exists(found[0]):
        raise RuntimeError('GCC\'s release tarball: install gcc-13-source, or set '
                           f'CANON_GCC_TARBALL (found: {found})')
    return found[0]


def support(core, out):
    """start.S, sys.c and libgcc.c compiled; libgcc's missing routines
    built from GCC's lib1funcs.S into libcanon_libgcc.a, with libgcc.c's;
    xtensa.ld beside them as link.ld."""
    d = os.path.abspath(os.path.join(out, 'support', core))
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    flags = CORES[core]['flags'].split()
    src_dir = os.path.join(d, 'gcc-xtensa')
    os.makedirs(src_dir)
    tarball = gcc_tarball()
    with tarfile.open(tarball) as t:
        for m in t:
            parts = m.name.split('/')
            if parts[1:4] == ['libgcc', 'config', 'xtensa'] and parts[-1] in LIB1_FILES \
                    and m.isfile():
                with t.extractfile(m) as f, open(os.path.join(src_dir, parts[-1]), 'wb') as g:
                    g.write(f.read())
    for name in LIB1_FILES:
        if not os.path.exists(os.path.join(src_dir, name)):
            raise RuntimeError(f'{rel(tarball)} has no libgcc/config/xtensa/{name}')
    objs = []
    for member in LIB1:
        o = os.path.join(d, f'_{member}.o')
        r = sh([GCC, *flags, '-O2', '-I', src_dir, f'-DL_{member}', '-c',
                os.path.join(src_dir, 'lib1funcs.S'), '-o', o])
        if r.returncode != 0:
            shown(r.stdout + r.stderr)
            raise RuntimeError(f'{core}: lib1funcs.S\'s {member} does not build')
        objs.append(o)
    for src, extra in ((os.path.join(HERE, 'start.S'), ['-Wa,--text-section-literals']),
                       (os.path.join(HERE, 'sys.c'), []), (os.path.join(HERE, 'libgcc.c'), [])):
        o = os.path.join(d, os.path.splitext(os.path.basename(src))[0] + '.o')
        r = sh([GCC, *flags, '-std=c99', '-O2', '-Wall', '-Wextra', '-Werror', *extra, '-c',
                src, '-o', o])
        if r.returncode != 0:
            shown(r.stdout + r.stderr)
            raise RuntimeError(f'{core}: {rel(src)} does not compile')
    objs.append(os.path.join(d, 'libgcc.o'))
    lib = os.path.join(d, 'libcanon_libgcc.a')
    r = sh([GCC.replace('-gcc', '-ar'), 'rcs', lib, *objs])
    if r.returncode != 0:
        shown(r.stdout + r.stderr)
        raise RuntimeError(f'{core}: libcanon_libgcc.a does not build')
    r = sh([GCC.replace('-gcc', '-nm'), lib])
    defined = set(re.findall(r'^[0-9a-f]+ T (\S+)$', r.stdout, re.M))
    wanted = [s for names in LIB1.values() for s in names] + LIBGCC_C
    if any(s not in defined for s in wanted):
        raise RuntimeError(f'{core}: libcanon_libgcc.a lacks '
                           + ', '.join(s for s in wanted if s not in defined))
    shutil.copy(os.path.join(HERE, 'xtensa.ld'), os.path.join(d, 'link.ld'))
    return d


def link_flags(sup):
    """The tests' link: toolchain.cmake's, which reads
    CANON_XTENSA_SUPPORT."""
    return ['--crt0=hosted', '-T', os.path.join(sup, 'link.ld'), os.path.join(sup, 'start.o'),
            os.path.join(sup, 'sys.o'), '-L' + sup, '--oslib=canon_libgcc']


def probe(core, out, sup):
    """Build and run a program that prints the processor's facts and exits
    with PROBE_STATUS: QEMU and qemu.sh must carry both, or no test's
    result means anything. Returns its line of output."""
    d = os.path.abspath(os.path.join(out, 'probe-' + core))
    os.makedirs(d, exist_ok=True)
    src, elf = os.path.join(d, 'probe.c'), os.path.join(d, 'probe')
    with open(src, 'w', encoding='utf-8') as f:
        f.write(PROBE)
    r = sh([GCC, *CORES[core]['flags'].split(), '-std=c99', '-O1', src, *link_flags(sup),
            '-o', elf])
    if r.returncode != 0:
        shown(r.stdout + r.stderr)
        raise RuntimeError(f'{core}: the probe does not build')
    got = run_test({'command': runner(core) + [elf], 'cwd': d}, 60)
    lines = [line for line in got['tail'] if line.startswith('xtensa probe:')]
    if got['outcome'] == 'times-out' or got['rc'] != PROBE_STATUS or not lines:
        shown('\n'.join(got['tail']))
        raise RuntimeError(f'{core}: the probe exits with {got["rc"]}, not {PROBE_STATUS}, '
                           f'or prints no line: qemu.sh does not carry a program\'s output '
                           f'and exit status')
    if 'byte order little-endian' not in lines[0]:
        raise RuntimeError(f'{core}: the probe did not run little-endian: {lines[0]}')
    return lines[0]


def environment(core, sup):
    env = dict(os.environ)
    env['CANON_XTENSA_FLAGS'] = (CORES[core]['flags'] + ' ' + DEFINES).strip()
    env['CANON_XTENSA_SUPPORT'] = sup
    env['CANON_XTENSA_RUN'] = ';'.join(runner(core))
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
    if head.get('Class') != 'ELF32' or 'little endian' not in head.get('Data', '') \
            or 'Xtensa' not in head.get('Machine', ''):
        problems.append(f'it is {head.get("Class")}, {head.get("Data")}, {head.get("Machine")}')
    flags = os.path.join(b, 'CMakeFiles', name + '.dir', 'flags.make')
    text = open(flags, encoding='utf-8').read() if os.path.exists(flags) else ''
    if CORES[core]['flags'] not in text:
        problems.append(f'its flags.make has no {CORES[core]["flags"]}')
    return (f'{head.get("Class")}, {head.get("Data")}, {head.get("Machine")}; '
            f'compiled with {CORES[core]["flags"]}'), problems


def leg(core, build, out, env, pins):
    """One build type: (notice line, differences, data), or raises."""
    t0 = time.time()
    b = configure_and_build(core, build, out, env)
    tests = cortexm.listed(b)
    if not tests:
        raise RuntimeError(f'{core} {build}: CTest lists no test')
    rows = []
    for t in tests:
        want = expected(pins, t['name'], core, build)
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
    line = (f'xtensa {core} {build}: {len(rows)} tests, {len(passed)} passed, '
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
    data = {'core': core, 'build': build, 'minutes': round(minutes, 1),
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
    for core in CORES:
        for build in BUILDS:
            for t in sorted({p['test'] for p in pins}):
                m = matching(pins, t, core, build)
                if len(m) > 1:
                    problems.append(f'pins.txt:{m[0]["line"]},{m[1]["line"]}: {t} pinned '
                                    f'twice for {core} {build}')
    for f in SUPPORT:
        if not os.path.exists(os.path.join(HERE, f)):
            problems.append(f'tools/xtensa/{f}: no such file')
    for p in problems:
        print('  ' + p)
    print(f'xtensa check: {len(pins)} pins, {len(tests)} tests in CMakeLists.txt; '
          f'{len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    if argv[:1] == ['check'] and len(argv) == 1:
        return check()
    report_only = '--report-only' in argv
    args = [a for a in argv if a != '--report-only']
    if len(args) < 2 or args[0] != 'run' or args[1] not in CORES \
            or any(b not in BUILDS for b in args[2:]):
        print(__doc__)
        return 2
    core, builds = args[1], args[2:] or list(BUILDS)
    for v in versions(core):
        print(v)
    print(f'C library and core: {facts(core)}')
    print(f'libgcc: {libgcc_report()}')
    print(f'Core: {core}; flags: {CORES[core]["flags"]} {DEFINES}'.rstrip())
    print(f'Run on {CORES[core]["what"]}, through ' + ' '.join(runner(core)))
    pins, problems = read_pins()
    os.makedirs(OUT, exist_ok=True)
    all_diffs = list(problems)
    try:
        for name in (GCC, QEMU, READELF, 'bash'):
            if not shutil.which(name):
                raise RuntimeError(f'{name} must be on the PATH')
        sup = support(core, OUT)
        line = probe(core, OUT, sup)
        print(line)
        print(f'::notice title=xtensa {core} probe::{line}')
        env = environment(core, sup)
        for build in builds:
            line, diffs, _ = leg(core, build, OUT, env, pins)
            print(f'::notice title=xtensa {core} {build}::{line}')
            all_diffs += diffs
    except RuntimeError as e:
        print(f'::error title=xtensa {core}::{e}')
        return 1
    if all_diffs and ENFORCE and not report_only:
        print(f'::error title=xtensa {core}::{len(all_diffs)} difference(s) from '
              f'tools/xtensa/pins.txt')
        return 1
    if all_diffs:
        print(f'REPORT-ONLY: {len(all_diffs)} difference(s) from the pins, not failing '
              f'({"--report-only" if report_only else "ENFORCE is off"})')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
