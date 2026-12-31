#!/usr/bin/env python3
"""
arc.py -- the test suite on bare-metal ARC, the ARCv2 EM and HS, on
Synopsys's QEMU for ARC (the arc-qemu job, '81, VERIFY-305).

`2 · Platforms`' arc job builds binutils 2.42, GCC 13.3.0 and newlib
4.4.0 for arc-elf32 from Ubuntu's source packages (tools/renesas/build.sh)
and compiles the headers and tests for the ARCv2 EM, the HS and the
ARC700 (VERIFY-106); neither QEMU nor GDB simulates ARC, and nothing ran
them. This runs them on Synopsys's QEMU for ARC, which build-qemu.sh
builds: each test of CMakeLists.txt built with that toolchain and the arc
job's flags, linked with newlib's system calls for Synopsys's nSIM
(nsim.specs), which QEMU's arc-sim machine carries through semihosting:
the output, the host's files and the exit status (qemu.sh).

    em4    -mcpu=em4: the ARCv2 EM, with code density; on QEMU's arcem
    hs38   -mcpu=hs38: the ARCv2 HS38, with 64-bit loads and stores,
           the divider and the multiplier's option 9; on QEMU's archs

Built at the four build types of CMake: Debug (-O0), Release (-O3),
RelWithDebInfo (-O2) and MinSizeRel (-Os), with CANON_LIFETIME_NO_ATOMICS
defined, as at the other 32-bit cores on bare metal, and the heap and the
stack the link gives them, HEAP and STACK bytes after the data, in place
of the linker script's 20 KB and 64 KB, and exit.c, with which a test
ends by nSIM's exit system call after a line of its own, EXIT_LINE: QEMU
exits with its status (VERIFY-306). libgloss's own _exit halts the CPU,
and QEMU ends a halt with status 0, as it ends a fault, through crt0.S's
vectors; a test that ends with status 0 without EXIT_LINE has halted:
it "halts", and does not pass. A test passes when it exits with status
0 after EXIT_LINE, within TIMEOUT seconds. Before the tests, a probe
checks that QEMU carries a program's output and its exit status, and
prints the core's family as the compiler has it, the type sizes, an
unaligned load's result, a double's division and a 64-bit product, and
whether a file written through semihosting reads back and is removed;
then three controls: a program that halts the CPU must halt, not pass,
abort() must end with 128 and SIGABRT, and a program that writes twenty
lines on its standard error must pass.

The tests that do not pass are pinned, with the reason, in pins.txt: each
line a test, the cores and build types it holds for, and what the test
does there: "not-built", "fails N" (N the lines its output begins with
FAIL), "halts", or "times-out", stopped at PINNED_TIMEOUT seconds. A test
the pins do not name must pass. An outcome other than its pin's is a difference;
with ENFORCE, a difference fails the run, unless the run is
--report-only. ENFORCE is on since VERIFY-307: the pins are VERIFY-306's
outcomes. A run whose QEMU is missing, that cannot configure, whose
probe or controls fail, that finds no test, builds none, or builds a
binary that is not little-endian ARCv2 compiled with the core's flags,
always fails.

    python3 tools/arc/arc.py run CORE [BUILD...] [--report-only]
    python3 tools/arc/arc.py check

CORE is em4 or hs38. "run" writes its builds and its summaries to
arc_out/, run from the repository's root, with the toolchain and QEMU on
the PATH. CANON_ARC_FLAGS, CANON_ARC_LINK and CANON_ARC_QEMU, which
arc.py sets, give toolchain.cmake the tests' compile, link and emulator.
The steps it shares with tools/msp430/msp430.py and
tools/cortexm/cortexm.py are those scripts'. "check" holds pins.txt:
each pin well formed, naming a test of CMakeLists.txt, no two pins for
the same test and leg, and the support files there.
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
OUT = 'arc_out'
TITLE = 'arc'
ENFORCE = True        # since VERIFY-307: the pins are VERIFY-306's outcomes
TIMEOUT = 60          # seconds a test, under QEMU
PINNED_TIMEOUT = 30   # seconds a test pinned to time out
SHOWN = 6             # differences named in a notice

GCC = 'arc-elf32-gcc'
READELF = 'arc-elf32-readelf'
QEMU = 'qemu-system-arc'
CORES = {
    'em4': {'flags': '-mcpu=em4', 'cpu': 'arcem', 'family': 'ARCv2 EM', 'flag': 'ARC EM'},
    'hs38': {'flags': '-mcpu=hs38', 'cpu': 'archs', 'family': 'ARCv2 HS', 'flag': 'ARC HS'},
}
DEFINES = '-DCANON_LIFETIME_NO_ATOMICS'
HEAP = 0x1000000      # bytes: 16 MB of QEMU's 64
STACK = 0x100000      # bytes: 1 MB
# newlib's nSIM system calls, the heap and the stack, and exit.c's _exit
# and _kill in place of libgloss's: the tests' link, which toolchain.cmake
# reads from CANON_ARC_LINK, and the probe's (link_flags).
LINK = ['-specs=nsim.specs', f'-Wl,--defsym=__HEAP_SIZE={HEAP:#x}',
        f'-Wl,--defsym=__STACK_SIZE={STACK:#x}', '-Wl,--wrap=_exit', '-Wl,--wrap=_kill']
EXIT_LINE = 'canon-arc: exit'   # exit.c's line before nSIM's exit system call
BUILDS = cortexm.BUILDS
SUPPORT = ('exit.c', 'toolchain.cmake', 'qemu.sh', 'build-qemu.sh', 'pins.txt', 'README.md')
PIN = re.compile(r'^(\w+)\s+(all|em4|hs38)\s+(\S+)\s+(not-built|fails|halts|times-out)'
                 r'(?:\s+(\d+(?:-\d+)?))?$')
PROBE = r'''#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(__ARCHS__) || defined(__HS__)
#define CANON_ARC_FAMILY "ARCv2 HS"
#elif defined(__ARCEM__) || defined(__EM__)
#define CANON_ARC_FAMILY "ARCv2 EM"
#else
#define CANON_ARC_FAMILY "neither the ARCv2 EM nor the HS"
#endif

int main(void)
{
    static unsigned char bytes[16];
    char back[8] = "";
    uint32_t word;
    volatile uint32_t *at;
    volatile double third = 1.0;
    volatile uint64_t a = 0x123456789u, b = 1000u;
    uint64_t product;
    FILE *f;
    int files, removed;

    third = third / 3.0;
    product = a * b;
    memcpy(bytes + 1, "\x01\x02\x03\x04", 4);
    at = (volatile uint32_t *)(void *)(bytes + 1);   /* an unaligned load */
    word = *at;
    f = fopen("probe.txt", "w+");
    files = f != NULL && fputs("probe", f) >= 0 && fseek(f, 0L, SEEK_SET) == 0
            && fread(back, 1, 5, f) == 5 && memcmp(back, "probe", 5) == 0;
    if (f != NULL)
        fclose(f);
    removed = remove("probe.txt") == 0;
    printf("arc probe: %s, long %u, pointer %u, long long %u, double %u, long double %u, "
           "char %s, 64-bit atomic lock-free %d, an unaligned load 0x%08lx, 1/3 %.9f, "
           "0x123456789 * 1000 0x%lx%08lx, a file through semihosting %s, remove %s\n",
           CANON_ARC_FAMILY, (unsigned)sizeof(long), (unsigned)sizeof(void *),
           (unsigned)sizeof(long long), (unsigned)sizeof(double),
           (unsigned)sizeof(long double),
#if defined(__CHAR_UNSIGNED__)
           "unsigned",
#else
           "signed",
#endif
           (int)__GCC_ATOMIC_LLONG_LOCK_FREE, (unsigned long)word, third,
           (unsigned long)(product >> 32), (unsigned long)(product & 0xffffffffu),
           files ? "yes" : "no", removed ? "yes" : "no");
    return 3;
}
'''
PROBE_STATUS = 3
# The controls: a program that halts the CPU, as a fault does through
# crt0.S's vectors, must halt and not pass; abort() must end with 128 and
# SIGABRT, through exit.c's _kill.
HALT = r'''#include <stdio.h>

int main(void)
{
    puts("arc control: halting");
    fflush(stdout);
    __asm__ __volatile__("flag 1\n\tnop\n\tnop\n\tnop");
    return 0;
}
'''
ABORT = r'''#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    puts("arc control: aborting");
    fflush(stdout);
    abort();
}
'''
ABORT_STATUS = 134
# A program that writes more than the last lines that a report keeps on its
# standard error, which comes after its standard output, and so after EXIT_LINE,
# in what run_test() reads: it must pass (VERIFY-415).
TALK = r'''#include <stdio.h>

int main(void)
{
    int i;

    for (i = 1; i <= 20; i++)
        fprintf(stderr, "arc control: line %d of 20 on the standard error\n", i);
    return 0;
}
'''
KEPT = 8              # the last lines that a report of a test shows

sh, rel, shown, described = cortexm.sh, cortexm.rel, cortexm.shown, cortexm.described
why_not_built = msp430.why_not_built


def run_test(t, limit):
    """msp430.py's run_test, and a test that ends with status 0 without
    EXIT_LINE has halted (exit.c): "halts", not "passes". The line is looked
    for in all that the test printed: the standard error, which follows it
    there, may be longer than what a report keeps (VERIFY-415)."""
    got = msp430.run_test(t, limit, keep=sys.maxsize)
    if got['outcome'] == 'passes' and EXIT_LINE not in got['tail']:
        got['outcome'] = 'halts'
    got['tail'] = got['tail'][-KEPT:]
    return got


def qemu(core):
    """The command before a binary: qemu.sh and the core's CPU in QEMU."""
    return ['bash', os.path.join(HERE, 'qemu.sh'), CORES[core]['cpu']]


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
                         'outcome': outcome, 'fails': cortexm.counted(fails)})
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
    r = sh([GCC, *CORES[core]['flags'].split(), '-print-multi-directory'])
    out.append('multilib: ' + (r.stdout.strip() if r.returncode == 0 else '?'))
    return out


def facts(core):
    """newlib's version, with whether its printf has long long and
    multibyte support, and the core's macros as the compiler has them."""
    flags = CORES[core]['flags'].split()
    r = sh([GCC, *flags, '-E', '-dM', '-x', 'c', '-'], input='#include <stdio.h>\n')
    macros = dict(re.findall(r'^#define (\w+)(?: (.*))?$', r.stdout, re.M))
    keys = ('__ARCEM__', '__ARCHS__', '__ARC_CODE_DENSITY__', '__ARC_BARREL_SHIFTER__',
            '__ARC_NORM__', '__ARC_SWAP__', '__ARC_MPY__', '__ARC_DIVREM__', '__ARC_LL64__',
            '__ARC_ATOMIC__', '__ARC_FPU_SP__', '__ARC_FPU_DP__', '__CHAR_UNSIGNED__',
            '__GCC_ATOMIC_INT_LOCK_FREE', '__GCC_ATOMIC_LLONG_LOCK_FREE',
            '__SIZEOF_LONG_DOUBLE__', '_WANT_IO_LONG_LONG', '_MB_CAPABLE')
    sizes = ', '.join(f'{k} {macros.get(k, "undefined")}' for k in keys)
    version = macros.get('_NEWLIB_VERSION', '?').strip('"')
    return f'newlib {version}; {sizes}'


def compile_flags(core):
    """The tests' flags, which toolchain.cmake reads from CANON_ARC_FLAGS."""
    return f'{CORES[core]["flags"]} {DEFINES}'


def support(core, out):
    """exit.c compiled for the core: the object every test links."""
    d = os.path.abspath(os.path.join(out, 'support', core))
    os.makedirs(d, exist_ok=True)
    obj = os.path.join(d, 'exit.o')
    r = sh([GCC, *CORES[core]['flags'].split(), '-std=c99', '-O2', '-c',
            os.path.join(HERE, 'exit.c'), '-o', obj])
    if r.returncode != 0:
        shown(r.stdout + r.stderr)
        raise RuntimeError(f'{core}: tools/arc/exit.c does not compile')
    return obj


def link_flags(obj):
    """The tests' link, which toolchain.cmake reads from CANON_ARC_LINK."""
    return LINK + [obj]


def built(core, name, source, obj, out):
    """A probe's or control's program, built for the core; its binary."""
    d = os.path.abspath(os.path.join(out, 'probe-' + core))
    os.makedirs(d, exist_ok=True)
    src, elf = os.path.join(d, name + '.c'), os.path.join(d, name)
    with open(src, 'w', encoding='utf-8') as f:
        f.write(source)
    r = sh([GCC, *CORES[core]['flags'].split(), '-std=c99', '-O1', src, *link_flags(obj),
            '-o', elf])
    if r.returncode != 0:
        shown(r.stdout + r.stderr)
        raise RuntimeError(f'{core}: the {name} does not build')
    return elf


def probe(core, out, obj):
    """Build and run a program that prints the core's facts and exits with
    PROBE_STATUS: QEMU must carry both, or no test's result means anything.
    Then the controls: a halt must halt, abort() must end with
    ABORT_STATUS, and a program with much on its standard error must
    pass. Returns the probe's line and the controls'."""
    elf = built(core, 'probe', PROBE, obj, out)
    got = msp430.run_test({'command': qemu(core) + [elf], 'cwd': os.path.dirname(elf)}, 60)
    lines = [line for line in got['tail'] if line.startswith('arc probe:')]
    if got['outcome'] == 'times-out' or got['rc'] != PROBE_STATUS or not lines \
            or EXIT_LINE not in got['tail']:
        shown('\n'.join(got['tail']))
        raise RuntimeError(f'{core}: under QEMU the probe exits with {got["rc"]}, not '
                           f'{PROBE_STATUS} after "{EXIT_LINE}", or prints no line: QEMU '
                           f'does not carry a program\'s output and exit status')
    want = f'arc probe: {CORES[core]["family"]},'
    if not lines[0].startswith(want):
        raise RuntimeError(f'{core}: the probe was not compiled for the {CORES[core]["family"]}: '
                           f'{lines[0]}')
    controls = []
    for name, source, want_outcome, want_rc in (('halt', HALT, 'halts', 0),
                                                ('abort', ABORT, 'fails', ABORT_STATUS),
                                                ('talk', TALK, 'passes', 0)):
        elf = built(core, name, source, obj, out)
        got = run_test({'command': qemu(core) + [elf], 'cwd': os.path.dirname(elf)}, 60)
        if got['outcome'] != want_outcome or got['rc'] != want_rc:
            shown('\n'.join(got['tail']))
            raise RuntimeError(f'{core}: the {name} control {got["outcome"]}, exit {got["rc"]}, '
                               f'not {want_outcome}, exit {want_rc}')
        controls.append(f'{name}: {got["outcome"]}, exit {got["rc"]}')
    return lines[0], '; '.join(controls)


def environment(core, obj):
    env = dict(os.environ)
    env['CANON_ARC_FLAGS'] = compile_flags(core)
    env['CANON_ARC_LINK'] = ' '.join(link_flags(obj))
    env['CANON_ARC_QEMU'] = ';'.join(qemu(core))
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
    """The binary's class, byte order, machine and flags, its ARC
    attributes (the CPU's base and name), and whether its test was
    compiled with the core's flags (CMake's flags.make); and their
    problems."""
    r = sh([READELF, '-h', '-A', binary])
    head = dict(re.findall(r'^\s*(Class|Data|Machine|Flags):\s*(.*?)\s*$', r.stdout, re.M))
    tags = dict(re.findall(r'^\s*(Tag_ARC_CPU_base|Tag_ARC_CPU_name):\s*"?([^"\n]*?)"?\s*$',
                           r.stdout, re.M))
    problems = []
    if head.get('Class') != 'ELF32' or 'little endian' not in head.get('Data', '') \
            or head.get('Machine') != 'ARCv2' \
            or CORES[core]['flag'] not in head.get('Flags', ''):
        problems.append(f'it is {head.get("Class")}, {head.get("Data")}, {head.get("Machine")}, '
                        f'{head.get("Flags")}')
    flags = os.path.join(b, 'CMakeFiles', name + '.dir', 'flags.make')
    text = open(flags, encoding='utf-8').read() if os.path.exists(flags) else ''
    if CORES[core]['flags'] not in text:
        problems.append(f'its flags.make has no {CORES[core]["flags"]}')
    return (f'{head.get("Class")}, {head.get("Data")}, {head.get("Machine")}, '
            f'{head.get("Flags")}; Tag_ARC_CPU_base {tags.get("Tag_ARC_CPU_base", "absent")}, '
            f'Tag_ARC_CPU_name {tags.get("Tag_ARC_CPU_name", "absent")}; compiled with '
            f'{CORES[core]["flags"]}'), problems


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
        if not cortexm.as_pinned(got, r['want']):
            diffs.append(f'{r["name"]} (pinned {described(*r["want"])}, {described(*got)})')
    for p in pins:
        if p['test'] not in names:
            diffs.append(f'{p["test"]} (pinned at pins.txt:{p["line"]}, not a test)')
    passed = [r for r in rows if r['got']['outcome'] == 'passes']
    failed = [r for r in rows if r['got']['outcome'] in ('fails', 'halts', 'times-out')]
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
                    problems.append(f'pins.txt:{m[0]["line"]},{m[1]["line"]}: {t} pinned twice '
                                    f'for {core} {build}')
    for f in SUPPORT:
        if not os.path.exists(os.path.join(HERE, f)):
            problems.append(f'tools/arc/{f}: no such file')
    for p in problems:
        print('  ' + p)
    print(f'arc check: {len(pins)} pins, {len(tests)} tests in CMakeLists.txt; '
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
    print(f'Core: {core}; flags: {CORES[core]["flags"]} {DEFINES}; link: {" ".join(LINK)} '
          f'and tools/arc/exit.c')
    print('QEMU: ' + ' '.join(qemu(core)))
    pins, problems = read_pins()
    os.makedirs(OUT, exist_ok=True)
    all_diffs = list(problems)
    try:
        for name in (GCC, READELF, QEMU, 'bash'):
            if not shutil.which(name):
                raise RuntimeError(f'{name} must be on the PATH')
        obj = support(core, OUT)
        line, controls = probe(core, OUT, obj)
        print(line)
        print(f'controls: {controls}')
        print(f'::notice title={TITLE} {core} probe::{line}; controls: {controls}')
        env = environment(core, obj)
        for build in builds:
            line, diffs, _ = leg(core, build, OUT, env, pins)
            print(f'::notice title={TITLE} {core} {build}::{line}')
            all_diffs += diffs
    except RuntimeError as e:
        print(f'::error title={TITLE} {core}::{e}')
        return 1
    if all_diffs and ENFORCE and not report_only:
        print(f'::error title={TITLE} {core}::{len(all_diffs)} difference(s) from '
              f'tools/arc/pins.txt')
        return 1
    if all_diffs:
        print(f'REPORT-ONLY: {len(all_diffs)} difference(s) from the pins, not failing '
              f'({"--report-only" if report_only else "ENFORCE is off"})')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
