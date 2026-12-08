#!/usr/bin/env python3
"""
avr.py -- the test suite on AVR, an ATmega1284P, under simavr
(VERIFY-213).

`2 · Platforms`' embedded job checks the README's platform tiers on AVR
with Ubuntu 24.04's avr-gcc 7, whose double has 32 bits: types.h refuses
it (tools/avr_tier_check.sh, VERIFY-048). The README names the way past
that refusal: -mdouble=64, GCC 10 and later. Ubuntu 26.04's avr-gcc is
GCC 14, with avr-libc 2.2; this builds each test of CMakeLists.txt with
them, at -mdouble=64, and runs it under simavr:

    atmega1284p   -mmcu=atmega1284p -mdouble=64: the 8-bit AVR core with
                  the most RAM of those simavr models, 16 KB, and 128 KB of
                  flash (avr51); int, pointers and size_t of 16 bits; a
                  64-bit double, GCC's libf7. AVR keeps a program's
                  constant data, its strings among them, in RAM.
                  CANON_LIFETIME_NO_ATOMICS: AVR has no atomic.

A size_t below 32 bits is Tier 1's refusal (sizes.h): a test that
includes a Tier 1 header is not built, and those that build are the tests
of the headers below it. Each test is linked with support.c, which gives
avr-libc's stdout and stderr a stream on USART0, whose output simavr
prints, and wraps exit and abort to print "canon-avr: exit N" or
"canon-avr: abort" and stop the core where simavr ends the run. A test's
status is that N, 134 for an abort; one that prints neither has none, and
fails. Built at the four build types of CMake: Debug (-O0), Release
(-O3), RelWithDebInfo (-O2) and MinSizeRel (-Os). A test passes when its
status is 0, within TIMEOUT seconds. Before the tests, a probe checks that
the run carries a program's output and its status, and prints the type
sizes as the MCU has them, its RAM and flash, and how its double treats a
NaN.

The tests that do not pass are pinned, with the reason, in pins.txt: each
line a test, the MCUs and build types it holds for, and what the test does
there: "not-built", "fails N" (N the lines its output begins with FAIL),
or "times-out", stopped at PINNED_TIMEOUT seconds. A test the pins do not
name must pass. An outcome other than its pin's is a difference; with
ENFORCE, a difference fails the run, unless the run is --report-only. A
run that cannot configure, whose probe fails, that finds no test, builds
none, or builds a binary that is not AVR of the MCU's architecture,
compiled with its flags, always fails.

    python3 tools/avr/avr.py run MCU [BUILD...] [--report-only]   (atmega1284p)
    python3 tools/avr/avr.py check

"run" writes its builds and its summaries to avr_out/, run from the
repository's root. The steps it shares with tools/msp430/msp430.py and
tools/cortexm/cortexm.py are those scripts'. "check" is 8 · Records': each
pin well formed, naming a test of CMakeLists.txt, no two pins for the
same test and leg, and the support files there.
"""
import json
import os
import re
import shutil
import subprocess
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
OUT = 'avr_out'
ENFORCE = True        # from VERIFY-213's run 1: its pins measured before it
TIMEOUT = 120         # seconds a test, under simavr
PINNED_TIMEOUT = 60   # seconds a test pinned to time out
SHOWN = 6             # differences named in a notice

GCC = 'avr-gcc'
READELF = 'avr-readelf'
SIM = 'simavr'
CLOCK = '16000000'    # Hz: the ATmega1284P runs up to 20 MHz
MCUS = {
    'atmega1284p': {'flags': '-mmcu=atmega1284p -mdouble=64',
                    'defines': '-DCANON_LIFETIME_NO_ATOMICS', 'arch': '51'},
}
BUILDS = cortexm.BUILDS
SUPPORT = ('toolchain.cmake', 'support.c', 'pins.txt', 'README.md')
SUPPORT_C = os.path.join(HERE, 'support.c')
WRAP = '-Wl,--wrap=exit -Wl,--wrap=abort'
PIN = re.compile(r'^(\w+)\s+(all|atmega1284p)\s+(\S+)\s+(not-built|fails|times-out)'
                 r'(?:\s+(\d+))?$')
# A NaN compared, its operands read from volatile objects so that each
# comparison is the code GCC calls at run time (libf7's, at -mdouble=64),
# not a constant it folds.
PROBE = r'''#include <float.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <avr/io.h>

int main(void)
{
    volatile double nan_v = NAN, one_v = 1.0;
    double a = nan_v, b = nan_v, one = one_v;

    printf("avr probe: int %u, long %u, long long %u, pointer %u, size_t %u (SIZE_MAX %lu), "
           "double %u (DBL_DIG %d), long double %u, char %s; RAM 0x%lx to 0x%lx, flash to "
           "0x%lx; a NaN: != itself %d, == itself %d, != 1.0 %d, < 1.0 %d, isnan %d\n",
           (unsigned)sizeof(int), (unsigned)sizeof(long), (unsigned)sizeof(long long),
           (unsigned)sizeof(void *), (unsigned)sizeof(size_t), (unsigned long)SIZE_MAX,
           (unsigned)sizeof(double), (int)DBL_DIG, (unsigned)sizeof(long double),
           (CHAR_MIN == 0) ? "unsigned" : "signed",
           (unsigned long)RAMSTART, (unsigned long)RAMEND, (unsigned long)FLASHEND,
           a != b, a == b, a != one, a < one, isnan(a) ? 1 : 0);
    return 3;
}
'''
PROBE_STATUS = 3
ABORT_STATUS = 134    # a host's status for SIGABRT, 128 + 6
EXIT_LINE = re.compile(r'^canon-avr: exit (-?\d+)$')
ABORT_LINE = re.compile(r'^canon-avr: abort$')
ESCAPE = re.compile(r'\x1b\[[0-9;]*m')

sh, rel, shown, described = cortexm.sh, cortexm.rel, cortexm.shown, cortexm.described


def simulator(mcu):
    """The command before a binary: simavr, the MCU and its clock."""
    return [SIM, '-m', mcu, '-f', CLOCK]


def read_pins():
    """[{line, test, mcu, builds, outcome, fails}], and the problems."""
    pins, problems = [], []
    with open(PINS, encoding='utf-8') as f:
        for n, line in enumerate(f, 1):
            text = line.split('#', 1)[0].strip()
            if not text:
                continue
            m = PIN.match(text)
            if not m:
                problems.append(f'pins.txt:{n}: not "TEST MCUS BUILDS OUTCOME [FAILS]"')
                continue
            test, mcu, builds, outcome, fails = m.groups()
            builds = BUILDS if builds == 'all' else tuple(builds.split(','))
            if any(b not in BUILDS for b in builds):
                problems.append(f'pins.txt:{n}: build types "all" or of {", ".join(BUILDS)}')
                continue
            if (outcome == 'fails') != (fails is not None):
                problems.append(f'pins.txt:{n}: "fails" takes a count of FAIL lines, '
                                f'"not-built" and "times-out" none')
                continue
            pins.append({'line': n, 'test': test, 'mcu': mcu, 'builds': builds,
                         'outcome': outcome,
                         'fails': int(fails) if fails is not None else None})
    return pins, problems


def matching(pins, test, mcu, build):
    return [p for p in pins if p['test'] == test and p['mcu'] in ('all', mcu)
            and build in p['builds']]


def expected(pins, test, mcu, build):
    m = matching(pins, test, mcu, build)
    return (m[0]['outcome'], m[0]['fails']) if m else ('passes', None)


def versions():
    r = sh([GCC, '--version'])
    out = [r.stdout.splitlines()[0] if r.returncode == 0 and r.stdout else f'{GCC}: not found']
    for pkg in ('gcc-avr', 'avr-libc', 'binutils-avr', 'simavr'):
        r = sh(['dpkg-query', '-W', '-f=${Version}', pkg])
        version = r.stdout.strip() if r.returncode == 0 else ''
        out.append(f'{pkg} {version}' if version else f'{pkg}: not installed')
    return out


def facts(mcu):
    """avr-libc's version, and the MCU's architecture, sizes and memory, as
    the compiler and avr-libc's <avr/io.h> have them."""
    flags = MCUS[mcu]['flags'].split()
    r = sh([GCC, *flags, '-E', '-dM', '-x', 'c', '-'],
           input='#include <avr/io.h>\n#include <avr/version.h>\n#include <float.h>\n')
    macros = dict(re.findall(r'^#define (\w+)(?: (.*))?$', r.stdout, re.M))
    keys = ('__AVR_ARCH__', '__AVR_DEVICE_NAME__', '__SIZEOF_INT__', '__SIZEOF_POINTER__',
            '__SIZEOF_SIZE_T__', '__SIZEOF_DOUBLE__', '__SIZEOF_LONG_DOUBLE__', '__DBL_DIG__',
            'RAMSTART', 'RAMEND', 'FLASHEND')
    sizes = ', '.join(f'{k} {macros.get(k, "undefined")}' for k in keys)
    version = macros.get('__AVR_LIBC_VERSION_STRING__', '?').strip('"')
    return f'avr-libc {version}; {sizes}'


def support(mcu, out):
    """support.c compiled for the MCU: the link flags that put its object,
    and its wrappers of exit and abort, in each test."""
    d = os.path.abspath(os.path.join(out, 'support-' + mcu))
    os.makedirs(d, exist_ok=True)
    obj = os.path.join(d, 'support.o')
    r = sh([GCC, *MCUS[mcu]['flags'].split(), '-std=c99', '-O1', '-Wall', '-Wextra',
            '-Werror', '-c', SUPPORT_C, '-o', obj])
    if r.returncode != 0:
        shown(r.stdout + r.stderr)
        raise RuntimeError(f'{mcu}: tools/avr/support.c does not compile')
    return f'{obj} {WRAP}'


def output_lines(stdout, stderr):
    """The program's lines and simavr's. simavr prints USART0's output on
    standard error, a line at a time, in green, each control character, the
    line's end among them, as "."; that last "." goes. Its own lines, on
    either stream, are kept as they are, its "Loaded" lines but."""
    lines = []
    for raw in (stderr or '').split('\n'):
        text = ESCAPE.sub('', raw)
        if '\x1b[32m' in raw and text.endswith('.'):
            text = text[:-1]
        if text or '\x1b[32m' in raw:
            lines.append(text.rstrip())
    lines += [line.rstrip() for line in (stdout or '').splitlines()
              if line.strip() and not line.startswith('Loaded ')]
    return lines


def run_test(t, limit, keep=8):
    """A test under simavr, stopped at limit seconds: its outcome
    ("passes", "fails", "times-out"), status, FAIL lines, last keep lines
    and seconds. The status is support.c's line's: N for "canon-avr: exit
    N", ABORT_STATUS for "canon-avr: abort", None for neither."""
    start = time.time()

    def text(x):
        return x.decode('utf-8', 'replace') if isinstance(x, bytes) else (x or '')
    try:
        r = subprocess.run(t['command'], cwd=t['cwd'], capture_output=True, text=True,
                           errors='replace', timeout=limit, stdin=subprocess.DEVNULL)
        out, err, outcome = r.stdout, r.stderr, None
    except subprocess.TimeoutExpired as e:
        out, err, outcome = text(e.stdout), text(e.stderr), 'times-out'
    lines = [rel(line) for line in output_lines(out, err)]
    rc = None
    for line in lines:
        m = EXIT_LINE.match(line)
        if m:
            rc = int(m.group(1))
        elif ABORT_LINE.match(line):
            rc = ABORT_STATUS
    fails = [line for line in lines if cortexm.FAIL_LINE.match(line)]
    rest = [line for line in lines if not cortexm.FAIL_LINE.match(line)]
    if outcome is None:
        outcome = 'passes' if rc == 0 else 'fails'
    return {'outcome': outcome, 'rc': rc,
            'fails': len(fails) if outcome == 'fails' else None, 'fail_lines': fails,
            'tail': rest[-keep:], 'seconds': round(time.time() - start, 1)}


def probe(mcu, out, link):
    """Build and run a program that prints the MCU's facts and exits with
    PROBE_STATUS: the run must carry both, or no test's result means
    anything. Returns its line of output."""
    d = os.path.abspath(os.path.join(out, 'probe-' + mcu))
    os.makedirs(d, exist_ok=True)
    src, elf = os.path.join(d, 'probe.c'), os.path.join(d, 'probe')
    with open(src, 'w', encoding='utf-8') as f:
        f.write(PROBE)
    r = sh([GCC, *MCUS[mcu]['flags'].split(), '-std=c99', '-O1', src, *link.split(),
            '-o', elf])
    if r.returncode != 0:
        shown(r.stdout + r.stderr)
        raise RuntimeError(f'{mcu}: the probe does not build')
    got = run_test({'command': simulator(mcu) + [elf], 'cwd': d}, 60)
    lines = [line for line in got['tail'] if line.startswith('avr probe:')]
    if got['outcome'] == 'times-out' or got['rc'] != PROBE_STATUS or not lines:
        shown('\n'.join(got['tail']))
        raise RuntimeError(f'{mcu}: under {SIM} the probe exits with {got["rc"]}, not '
                           f'{PROBE_STATUS}, or prints no line: the run does not carry a '
                           f'program\'s output and status')
    if 'double 8 (' not in lines[0]:
        raise RuntimeError(f'{mcu}: the probe\'s double is not 8 bytes: {lines[0]}')
    return lines[0]


def environment(mcu, link):
    env = dict(os.environ)
    env['CANON_AVR_FLAGS'] = (MCUS[mcu]['flags'] + ' ' + MCUS[mcu]['defines']).strip()
    env['CANON_AVR_LINK'] = link
    env['CANON_AVR_SIM'] = ';'.join(simulator(mcu))
    return env


def configure_and_build(mcu, build, out, env):
    b = os.path.abspath(os.path.join(out, f'{mcu}-{build}'))
    shutil.rmtree(b, ignore_errors=True)
    r = sh(['cmake', '-S', ROOT, '-B', b, '-G', 'Unix Makefiles',
            '-DCMAKE_TOOLCHAIN_FILE=' + os.path.join(HERE, 'toolchain.cmake'),
            '-DCMAKE_BUILD_TYPE=' + build], env=env)
    if r.returncode != 0:
        shown('\n'.join((r.stdout + r.stderr).splitlines()[-30:]))
        raise RuntimeError(f'{mcu} {build}: CMake does not configure')
    # -k: the tests that build are built, whatever does not.
    r = sh(['cmake', '--build', b, '--parallel', str(os.cpu_count() or 2), '--', '-k'], env=env)
    with open(b + '.build.log', 'w') as f:
        f.write(r.stdout + r.stderr)
    return b


def why_not_built(b, name, env):
    """The first errors of the test's own build: msp430.py's, and the
    linker's for a section past its memory, as AVR's says it ("not within
    region")."""
    r = sh(['cmake', '--build', b, '--target', name], env=env)
    out = []
    for line in (r.stdout + r.stderr).splitlines():
        if (re.search(r'error:|Error: |undefined reference|not within region|'
                      r'will not fit in region|overflowed by', line)
                and not re.search(r'collect2|ld returned|\*\*\*', line)):
            line = re.sub(r'^\S*/ld: ', '', rel(line.strip()))
            if line not in out:
                out.append(line)
    return out[:3] or ['(no error line found)']


def attributes(b, name, binary, mcu):
    """The binary's class, byte order, machine and architecture (its ELF
    flags), and whether its test was compiled with the MCU's flags
    (CMake's flags.make); and their problems."""
    r = sh([READELF, '-h', binary])
    head = dict(re.findall(r'^\s*(Class|Data|Machine|Flags):\s*(.*?)\s*$', r.stdout, re.M))
    problems = []
    arch = f'avr:{MCUS[mcu]["arch"]}'
    if head.get('Class') != 'ELF32' or 'little endian' not in head.get('Data', '') \
            or 'AVR' not in head.get('Machine', '') \
            or not re.search(rf'\b{arch}\b', head.get('Flags', '')):
        problems.append(f'it is {head.get("Class")}, {head.get("Data")}, {head.get("Machine")}, '
                        f'{head.get("Flags")}')
    flags = os.path.join(b, 'CMakeFiles', name + '.dir', 'flags.make')
    text = open(flags, encoding='utf-8').read() if os.path.exists(flags) else ''
    if MCUS[mcu]['flags'] not in text:
        problems.append(f'its flags.make has no {MCUS[mcu]["flags"]}')
    return (f'{head.get("Class")}, {head.get("Data")}, {head.get("Machine")}, '
            f'{head.get("Flags")}; compiled with {MCUS[mcu]["flags"]}'), problems


def leg(mcu, build, out, env, pins):
    """One build type: (notice line, differences, data), or raises."""
    t0 = time.time()
    b = configure_and_build(mcu, build, out, env)
    tests = cortexm.listed(b)
    if not tests:
        raise RuntimeError(f'{mcu} {build}: CTest lists no test')
    rows = []
    for t in tests:
        want = expected(pins, t['name'], mcu, build)
        if os.path.exists(t['command'][-1]):
            got = run_test(t, PINNED_TIMEOUT if want[0] == 'times-out' else TIMEOUT)
        else:
            got = {'outcome': 'not-built', 'rc': None, 'fails': None, 'fail_lines': [],
                   'why': why_not_built(b, t['name'], env), 'seconds': None}
        rows.append({'name': t['name'], 'got': got, 'want': want})
    built = [t for t in tests if os.path.exists(t['command'][-1])]
    if not built:
        raise RuntimeError(f'{mcu} {build}: no test built')
    attrs, attr_problems = attributes(b, built[0]['name'], built[0]['command'][-1], mcu)
    if attr_problems:
        raise RuntimeError(f'{mcu} {build}: {built[0]["name"]} is not the {mcu}\'s: '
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
    line = (f'avr {mcu} {build}: {len(rows)} tests, {len(passed)} passed, '
            f'{len(failed)} failed')
    if failed:
        line += ' (' + ', '.join(f'{r["name"]} {described(r["got"]["outcome"], r["got"]["fails"])}'
                                 .replace(' fails ', ' ') for r in failed) + ')'
    line += f', {len(unbuilt)} not built'
    line += '; as pinned' if not diffs else (
        f'; {len(diffs)} difference(s): ' + ', '.join(diffs[:SHOWN])
        + (f', and {len(diffs) - SHOWN} more' if len(diffs) > SHOWN else ''))
    line += f'; {minutes:.1f} minutes'
    print(line)
    print(f'--- {mcu} {build}: {built[0]["name"]}: {attrs}')
    print(f'--- {mcu} {build}: passed: ' + (', '.join(r['name'] for r in passed) or 'none'))
    ran = sorted((r for r in rows if r['got']['seconds'] is not None),
                 key=lambda r: -r['got']['seconds'])
    print(f'--- {mcu} {build}: seconds: '
          + ', '.join(f'{r["name"]} {r["got"]["seconds"]}' for r in ran[:10]))
    for r in failed:
        g = r['got']
        print(f'--- {r["name"]}: {g["outcome"]}, status {g["rc"]}, '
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
        print(f'--- {mcu} {build}: differences from the pins ({len(diffs)}) ---')
        shown('\n'.join(diffs))
    data = {'mcu': mcu, 'build': build, 'minutes': round(minutes, 1),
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
    for mcu in MCUS:
        for build in BUILDS:
            for t in sorted({p['test'] for p in pins}):
                m = matching(pins, t, mcu, build)
                if len(m) > 1:
                    problems.append(f'pins.txt:{m[0]["line"]},{m[1]["line"]}: {t} pinned '
                                    f'twice for {mcu} {build}')
    for f in SUPPORT:
        if not os.path.exists(os.path.join(HERE, f)):
            problems.append(f'tools/avr/{f}: no such file')
    for p in problems:
        print('  ' + p)
    print(f'avr check: {len(pins)} pins, {len(tests)} tests in CMakeLists.txt; '
          f'{len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    if argv[:1] == ['check'] and len(argv) == 1:
        return check()
    report_only = '--report-only' in argv
    args = [a for a in argv if a != '--report-only']
    if len(args) < 2 or args[0] != 'run' or args[1] not in MCUS \
            or any(b not in BUILDS for b in args[2:]):
        print(__doc__)
        return 2
    mcu, builds = args[1], args[2:] or list(BUILDS)
    for v in versions():
        print(v)
    print(f'C library and MCU: {facts(mcu)}')
    print(f'MCU: {mcu}; flags: {MCUS[mcu]["flags"]} {MCUS[mcu]["defines"]}'.rstrip())
    print('Simulator: ' + ' '.join(simulator(mcu)))
    pins, problems = read_pins()
    os.makedirs(OUT, exist_ok=True)
    all_diffs = list(problems)
    try:
        for name in (GCC, READELF, SIM):
            if not shutil.which(name):
                raise RuntimeError(f'{name} must be on the PATH')
        link = support(mcu, OUT)
        line = probe(mcu, OUT, link)
        print(line)
        print(f'::notice title=avr {mcu} probe::{line}')
        env = environment(mcu, link)
        for build in builds:
            line, diffs, _ = leg(mcu, build, OUT, env, pins)
            print(f'::notice title=avr {mcu} {build}::{line}')
            all_diffs += diffs
    except RuntimeError as e:
        print(f'::error title=avr {mcu}::{e}')
        return 1
    if all_diffs and ENFORCE and not report_only:
        print(f'::error title=avr {mcu}::{len(all_diffs)} difference(s) from '
              f'tools/avr/pins.txt')
        return 1
    if all_diffs:
        print(f'REPORT-ONLY: {len(all_diffs)} difference(s) from the pins, not failing '
              f'({"--report-only" if report_only else "ENFORCE is off"})')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
