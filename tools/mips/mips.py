#!/usr/bin/env python3
"""
mips.py -- the test suite on MIPS: PIC32MX's core, the M4K, and
Mongoose-V's instruction set, the R3000's, on QEMU's malta (VERIFY-209).

No package ships a compiler for MIPS on bare metal, but Ubuntu ships the
sources of one, and tools/renesas/build.sh builds binutils 2.42, GCC
13.3.0 (C) and newlib 4.4.0 for mips-elf from them, as for SPARC: the
author's choice of 2026-12-08, in place of Microchip's XC32. Its
multilibs, both byte orders and both kinds of float, serve both cores.
Each test of CMakeLists.txt is built with it and run, with the support
files here:

    start.S   the set-up: Status (kernel mode, interrupts off, the FPU on
              at a hard-float core), the exception vector, $gp, the stack
    sys.c     newlib's system calls, through QEMU's semihosting (MIPS's
              UHI): the output, the files of the host, the exit status; a
              heap; any exception ends the run, its cause and EPC on the
              output, with exit status 70
    mips.ld   the program at 0x80100000, above what QEMU's boot code
              writes; the stack at the top of 64 MB of RAM
    qemu.sh   QEMU's malta with the core's CPU, the program as its kernel,
              semihosting on, no network card or VGA (their ROMs are in
              packages the job does not install); QEMU's exit status, the
              program's

    m4k     -march=m4k -EL -msoft-float: MIPS32 release 2, little-endian,
            no FPU, as PIC32MX's M4K; on QEMU's 4KEm, its kin (MIPS32
            release 2, MIPS16e, a fixed mapping, no FPU)
    r3000   -march=r3000 -EB: MIPS I, big-endian, with the FPU, as
            Mongoose-V's R3000 and R3010; on QEMU's 24Kf, which runs MIPS
            I's code, QEMU having no R3000

Built at the four build types of CMake: Debug (-O0), Release (-O3),
RelWithDebInfo (-O2) and MinSizeRel (-Os), with CANON_LIFETIME_NO_ATOMICS
defined: neither has a lock-free 64-bit atomic, which
CANON_LIFETIME_DEBUG's counter needs otherwise. A test passes when it
exits with status 0, within TIMEOUT seconds. Before the tests, a probe
checks that QEMU and qemu.sh carry a program's output and its exit
status, and prints the processor's identity and configuration, its FPU,
the byte order, the type sizes, and whether a file written through
semihosting reads back.

The tests that do not pass are pinned, with the reason, in pins.txt: each
line a test, the cores and build types it holds for, and what the test
does there: "not-built", "fails N" (N the lines its output begins with
FAIL), or "times-out". A test the pins do not name must pass. An outcome
other than its pin's is a difference; with ENFORCE, a difference fails the
run, unless the run is --report-only. A run that cannot configure, whose
probe fails, that finds no test, builds none, or builds a binary that is
not 32-bit MIPS of the core's byte order and instruction set, compiled
with the core's flags, always fails.

    python3 tools/mips/mips.py run CORE [BUILD...] [--report-only]   (m4k, r3000)
    python3 tools/mips/mips.py check

"run" writes its builds and its summaries to mips_out/, run from the
repository's root, with the toolchain on the PATH. The steps it shares
with tools/msp430/msp430.py and tools/cortexm/cortexm.py are those
scripts'. "check" is 8 · Records': each pin well formed, naming a test of
CMakeLists.txt, no two pins for the same test and leg, and the support
files there.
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
OUT = 'mips_out'
ENFORCE = True        # from VERIFY-209's run 1: its pins measured before it
TIMEOUT = 120         # seconds a test, under QEMU
PINNED_TIMEOUT = 60   # seconds a test pinned to time out
SHOWN = 6             # differences named in a notice

GCC = 'mips-elf-gcc'
READELF = 'mips-elf-readelf'
CORES = {
    'm4k': {'flags': '-march=m4k -EL -msoft-float', 'qemu': 'qemu-system-mipsel',
            'cpu': '4KEm', 'order': 'little', 'isa': 'mips32r2',
            'what': "QEMU's malta with a 4KEm"},
    'r3000': {'flags': '-march=r3000 -EB', 'qemu': 'qemu-system-mips',
              'cpu': '24Kf', 'order': 'big', 'isa': 'mips1',
              'what': "QEMU's malta with a 24Kf"},
}
DEFINES = '-DCANON_LIFETIME_NO_ATOMICS'
BUILDS = cortexm.BUILDS
SUPPORT = ('start.S', 'sys.c', 'mips.ld', 'qemu.sh', 'toolchain.cmake', 'pins.txt',
           'README.md')
PIN = re.compile(r'^(\w+)\s+(all|m4k|r3000)\s+(\S+)\s+(not-built|fails|times-out)'
                 r'(?:\s+(\d+))?$')
PROBE = r'''#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    static const unsigned char order[4] = {1, 2, 3, 4};
    unsigned long prid, config, config1, fir = 0;
    uint32_t word;
    char back[8] = "";
    FILE *f;
    int files;

    __asm__ volatile ("mfc0 %0, $15" : "=r"(prid));
    /* Config and Config1, MIPS32's: QEMU's CPUs have them. */
    __asm__ volatile (".set push\n\t.set mips32\n\tmfc0 %0, $16, 0\n\t"
                      "mfc0 %1, $16, 1\n\t.set pop" : "=r"(config), "=r"(config1));
#if defined(__mips_hard_float)
    __asm__ volatile ("cfc1 %0, $0" : "=r"(fir));
#endif
    memcpy(&word, order, 4);
    f = fopen("probe.txt", "w+");
    files = f != NULL && fputs("probe", f) >= 0 && fseek(f, 0L, SEEK_SET) == 0
            && fgets(back, (int)sizeof back, f) != NULL && strcmp(back, "probe") == 0;
    if (f != NULL)
        fclose(f);
    remove("probe.txt");
    printf("mips probe: PRId 0x%08lx, MIPS32 release %lu, MMU %s, FPU %s (FIR 0x%08lx), "
           "MIPS16 %s, byte order %s, long %u, pointer %u, long double %u, char %s, "
           "64-bit atomic lock-free %d, a file through semihosting %s\n",
           prid, ((config >> 10) & 7ul) + 1ul,
           ((config >> 7) & 7ul) == 1ul ? "TLB" : ((config >> 7) & 7ul) == 3ul ? "fixed" : "other",
           (config1 & 1ul) ? "yes" : "no", fir, (config1 & 4ul) ? "yes" : "no",
           word == 0x01020304u ? "big-endian" : word == 0x04030201u ? "little-endian" : "?",
           (unsigned)sizeof(long), (unsigned)sizeof(void *), (unsigned)sizeof(long double),
#if defined(__CHAR_UNSIGNED__)
           "unsigned",
#else
           "signed",
#endif
           (int)__GCC_ATOMIC_LLONG_LOCK_FREE, files ? "yes" : "no");
    return 3;
}
'''
PROBE_STATUS = 3

sh, rel, shown, described = cortexm.sh, cortexm.rel, cortexm.shown, cortexm.described
run_test, why_not_built = msp430.run_test, msp430.why_not_built


def runner(core):
    """The command before a binary: qemu.sh, with the core's QEMU and CPU."""
    return ['bash', os.path.join(HERE, 'qemu.sh'), CORES[core]['qemu'], CORES[core]['cpu']]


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
    for cmd in ([GCC, '--version'], [CORES[core]['qemu'], '--version']):
        r = sh(cmd)
        out.append(r.stdout.splitlines()[0] if r.returncode == 0 and r.stdout
                   else f'{cmd[0]}: not found')
    r = sh([GCC, '-print-multi-lib'])
    out.append('multilibs: ' + ' '.join(r.stdout.split()) if r.returncode == 0 else 'multilibs: ?')
    return out


def facts(core):
    """newlib's version, the multilib GCC links, and the core's macros."""
    flags = CORES[core]['flags'].split()
    r = sh([GCC, *flags, '-E', '-dM', '-x', 'c', '-'], input='#include <stdio.h>\n')
    macros = dict(re.findall(r'^#define (\w+)(?: (.*))?$', r.stdout, re.M))
    keys = ('_MIPS_ARCH', '__mips_isa_rev', '__MIPSEB__', '__MIPSEL__', '__mips_hard_float',
            '__mips_soft_float', '__GCC_ATOMIC_INT_LOCK_FREE', '__GCC_ATOMIC_LLONG_LOCK_FREE',
            '__SIZEOF_LONG_DOUBLE__')
    sizes = ', '.join(f'{k} {macros.get(k, "undefined")}' for k in keys)
    version = macros.get('_NEWLIB_VERSION', '?').strip('"')
    multi = sh([GCC, *flags, '-print-multi-directory']).stdout.strip()
    return f'newlib {version}; libraries {multi or "?"}; {sizes}'


def support(core, out):
    """start.S and sys.c compiled for the core, mips.ld beside them as
    link.ld."""
    d = os.path.abspath(os.path.join(out, 'support', core))
    os.makedirs(d, exist_ok=True)
    for src in (os.path.join(HERE, 'start.S'), os.path.join(HERE, 'sys.c')):
        r = sh([GCC, *CORES[core]['flags'].split(), '-std=c99', '-O2', '-Wall', '-Wextra',
                '-Werror', '-c', src, '-o',
                os.path.join(d, os.path.splitext(os.path.basename(src))[0] + '.o')])
        if r.returncode != 0:
            shown(r.stdout + r.stderr)
            raise RuntimeError(f'{core}: {rel(src)} does not compile')
    shutil.copy(os.path.join(HERE, 'mips.ld'), os.path.join(d, 'link.ld'))
    return d


def link_flags(sup):
    """The tests' link: toolchain.cmake's, which reads CANON_MIPS_SUPPORT;
    the C library by name, as CMAKE_C_STANDARD_LIBRARIES gives it there."""
    return ['-nostartfiles', '-T', os.path.join(sup, 'link.ld'),
            os.path.join(sup, 'start.o'), os.path.join(sup, 'sys.o')]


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
            '-lc', '-o', elf])
    if r.returncode != 0:
        shown(r.stdout + r.stderr)
        raise RuntimeError(f'{core}: the probe does not build')
    got = run_test({'command': runner(core) + [elf], 'cwd': d}, 60)
    lines = [line for line in got['tail'] if line.startswith('mips probe:')]
    if got['outcome'] == 'times-out' or got['rc'] != PROBE_STATUS or not lines:
        shown('\n'.join(got['tail']))
        raise RuntimeError(f'{core}: the probe exits with {got["rc"]}, not {PROBE_STATUS}, '
                           f'or prints no line: qemu.sh does not carry a program\'s output '
                           f'and exit status')
    if f'byte order {CORES[core]["order"]}-endian' not in lines[0]:
        raise RuntimeError(f'{core}: the probe did not run {CORES[core]["order"]}-endian: '
                           f'{lines[0]}')
    return lines[0]


def environment(core, sup):
    env = dict(os.environ)
    env['CANON_MIPS_FLAGS'] = (CORES[core]['flags'] + ' ' + DEFINES).strip()
    env['CANON_MIPS_SUPPORT'] = sup
    env['CANON_MIPS_RUN'] = ';'.join(runner(core))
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
    """The binary's class, byte order, machine and instruction set (its
    ELF flags), and whether its test was compiled with the core's flags
    (CMake's flags.make); and their problems."""
    r = sh([READELF, '-h', binary])
    head = dict(re.findall(r'^\s*(Class|Data|Machine|Flags):\s*(.*?)\s*$', r.stdout, re.M))
    isa = head.get('Flags', '').split(', ')[-1]
    problems = []
    if head.get('Class') != 'ELF32' or f'{CORES[core]["order"]} endian' not in head.get('Data', '') \
            or not head.get('Machine', '').startswith('MIPS') or isa != CORES[core]['isa']:
        problems.append(f'it is {head.get("Class")}, {head.get("Data")}, {head.get("Machine")}, '
                        f'{isa}')
    flags = os.path.join(b, 'CMakeFiles', name + '.dir', 'flags.make')
    text = open(flags, encoding='utf-8').read() if os.path.exists(flags) else ''
    if CORES[core]['flags'] not in text:
        problems.append(f'its flags.make has no {CORES[core]["flags"]}')
    return (f'{head.get("Class")}, {head.get("Data")}, {head.get("Machine")}, {isa}; '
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
    line = (f'mips {core} {build}: {len(rows)} tests, {len(passed)} passed, '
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
            problems.append(f'tools/mips/{f}: no such file')
    for p in problems:
        print('  ' + p)
    print(f'mips check: {len(pins)} pins, {len(tests)} tests in CMakeLists.txt; '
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
    print(f'Core: {core}; flags: {CORES[core]["flags"]} {DEFINES}'.rstrip())
    print(f'Run on {CORES[core]["what"]}, through ' + ' '.join(runner(core)))
    pins, problems = read_pins()
    os.makedirs(OUT, exist_ok=True)
    all_diffs = list(problems)
    try:
        for name in (GCC, CORES[core]['qemu'], READELF, 'bash'):
            if not shutil.which(name):
                raise RuntimeError(f'{name} must be on the PATH')
        sup = support(core, OUT)
        line = probe(core, OUT, sup)
        print(line)
        print(f'::notice title=mips {core} probe::{line}')
        env = environment(core, sup)
        for build in builds:
            line, diffs, _ = leg(core, build, OUT, env, pins)
            print(f'::notice title=mips {core} {build}::{line}')
            all_diffs += diffs
    except RuntimeError as e:
        print(f'::error title=mips {core}::{e}')
        return 1
    if all_diffs and ENFORCE and not report_only:
        print(f'::error title=mips {core}::{len(all_diffs)} difference(s) from '
              f'tools/mips/pins.txt')
        return 1
    if all_diffs:
        print(f'REPORT-ONLY: {len(all_diffs)} difference(s) from the pins, not failing '
              f'({"--report-only" if report_only else "ENFORCE is off"})')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
