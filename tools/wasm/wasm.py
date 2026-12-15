#!/usr/bin/env python3
"""
wasm.py -- the test suite on WebAssembly, wasm32-wasi, under Node.js's
WASI (VERIFY-266).

Each test of CMakeLists.txt is built with Ubuntu 24.04's clang 18 for
wasm32-wasi, against Ubuntu's wasi-libc and clang's WebAssembly runtime
library, its headers wasi-libc's alone (toolchain.cmake), and run by
Ubuntu's Node.js through its WASI, preview1 (run.mjs), the directory CTest
runs it in its root: 32-bit pointers, long and size_t, a 16-byte long
double in software, no threads, no signals, no setjmp and no temporary
files.

Built at the four build types of CMake: Debug (-O0), Release (-O3),
RelWithDebInfo (-O2) and MinSizeRel (-Os). A test passes when it exits
with status 0, within TIMEOUT seconds. Before the tests, a probe checks
that Node carries a program's output and its exit status, and prints the
type sizes, char's sign, whether the 64-bit atomic is lock-free, and
whether a file written in its directory reads back and is removed.

The tests that do not pass are pinned, with the reason, in pins.txt: each
line a test, the build types it holds for, and what the test does there:
"not-built", "fails N" (N the lines its output begins with FAIL), or
"times-out", stopped at PINNED_TIMEOUT seconds. A test the pins do not
name must pass. An outcome other than its pin's is a difference; with
ENFORCE, a difference fails the run, unless the run is --report-only. A
run that cannot configure, whose probe fails, that finds no test, builds
none, or builds a binary that is not WebAssembly, compiled for wasm32-wasi
with wasi-libc's headers alone, always fails.

    python3 tools/wasm/wasm.py run [BUILD...] [--report-only]
    python3 tools/wasm/wasm.py check

"run" writes its builds and its summaries to wasm_out/, run from the
repository's root. The steps it shares with tools/msp430/msp430.py and
tools/cortexm/cortexm.py are those scripts'. "check" is 8 · Records': each
pin well formed, naming a test of CMakeLists.txt, no two pins for the
same test and build type, and the support files there.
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
OUT = 'wasm_out'
ENFORCE = True        # from VERIFY-266's run 1: its pins measured before it
TIMEOUT = 60          # seconds a test, under Node
PINNED_TIMEOUT = 30   # seconds a test pinned to time out
SHOWN = 6             # differences named in a notice

CLANG = 'clang-18'
NODE = '/usr/bin/node'   # Ubuntu's, as toolchain.cmake names it
TARGET = 'wasm32-wasi'
HEADERS = '/usr/include/wasm32-wasi'
PACKAGES = ('wasi-libc', 'libclang-rt-18-dev-wasm32', 'lld-18', 'nodejs')
# The probe's compile: toolchain.cmake's flags, which build the tests; the
# two must stay the same.
FLAGS = ['--target=' + TARGET, '-nostdlibinc', '-isystem', HEADERS]
BUILDS = cortexm.BUILDS
SUPPORT = ('toolchain.cmake', 'run.mjs', 'pins.txt', 'README.md')
PIN = re.compile(r'^(\w+)\s+(\S+)\s+(not-built|fails|times-out)(?:\s+(\d+))?$')
PROBE = r'''#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    char back[8] = "";
    FILE *f;
    int files, removed;

    f = fopen("probe.txt", "w+");
    files = f != NULL && fputs("probe", f) >= 0 && fseek(f, 0L, SEEK_SET) == 0
            && fread(back, 1, 5, f) == 5 && memcmp(back, "probe", 5) == 0;
    if (f != NULL)
        fclose(f);
    removed = remove("probe.txt") == 0;
    printf("wasm probe: __wasm32__ %d, int %u, long %u, long long %u, pointer %u, "
           "size_t %u, long double %u, char %s, 64-bit atomic lock-free %d, "
           "a file in its directory %s, remove %s\n",
           (int)__wasm32__, (unsigned)sizeof(int), (unsigned)sizeof(long),
           (unsigned)sizeof(long long), (unsigned)sizeof(void *), (unsigned)sizeof(size_t),
           (unsigned)sizeof(long double),
#if defined(__CHAR_UNSIGNED__)
           "unsigned",
#else
           "signed",
#endif
           (int)__GCC_ATOMIC_LLONG_LOCK_FREE, files ? "yes" : "no", removed ? "yes" : "no");
    return 3;
}
'''
PROBE_STATUS = 3

sh, rel, shown, described = cortexm.sh, cortexm.rel, cortexm.shown, cortexm.described
run_test, why_not_built = msp430.run_test, msp430.why_not_built


def node():
    """The command before a binary: Ubuntu's Node.js, run.mjs."""
    return [NODE, '--no-warnings', os.path.join(HERE, 'run.mjs')]


def read_pins():
    """[{line, test, builds, outcome, fails}], and the problems."""
    pins, problems = [], []
    with open(PINS, encoding='utf-8') as f:
        for n, line in enumerate(f, 1):
            text = line.split('#', 1)[0].strip()
            if not text:
                continue
            m = PIN.match(text)
            if not m:
                problems.append(f'pins.txt:{n}: not "TEST BUILDS OUTCOME [FAILS]"')
                continue
            test, builds, outcome, fails = m.groups()
            builds = BUILDS if builds == 'all' else tuple(builds.split(','))
            if any(b not in BUILDS for b in builds):
                problems.append(f'pins.txt:{n}: build types "all" or of {", ".join(BUILDS)}')
                continue
            if (outcome == 'fails') != (fails is not None):
                problems.append(f'pins.txt:{n}: "fails" takes a count of FAIL lines, '
                                f'"not-built" and "times-out" none')
                continue
            pins.append({'line': n, 'test': test, 'builds': builds, 'outcome': outcome,
                         'fails': int(fails) if fails is not None else None})
    return pins, problems


def matching(pins, test, build):
    return [p for p in pins if p['test'] == test and build in p['builds']]


def expected(pins, test, build):
    m = matching(pins, test, build)
    return (m[0]['outcome'], m[0]['fails']) if m else ('passes', None)


def versions():
    out = []
    for cmd in ([CLANG, '--version'], [NODE, '--version']):
        r = sh(cmd)
        out.append(r.stdout.splitlines()[0] if r.returncode == 0 and r.stdout
                   else f'{cmd[0]}: not found')
    for p in PACKAGES:
        r = sh(['dpkg-query', '-W', '-f=${Package} ${Version}', p])
        out.append(r.stdout.strip() if r.returncode == 0 else f'{p}: ?')
    return out


def facts():
    """The target's macros, as clang has them with the tests' flags."""
    r = sh([CLANG, *FLAGS, '-E', '-dM', '-x', 'c', '-'], input='#include <stdio.h>\n')
    macros = dict(re.findall(r'^#define (\w+)(?: (.*))?$', r.stdout, re.M))
    keys = ('__wasm32__', '__wasi__', '__wasm_sign_ext__', '__wasm_mutable_globals__',
            '__wasm_bulk_memory__', '__wasm_simd128__', '__CHAR_UNSIGNED__',
            '__SIZEOF_POINTER__', '__SIZEOF_LONG__', '__SIZEOF_LONG_DOUBLE__',
            '__GCC_ATOMIC_LLONG_LOCK_FREE')
    return ', '.join(f'{k} {macros.get(k, "undefined")}' for k in keys)


def probe(out):
    """Build and run a program that prints the target's facts and exits with
    PROBE_STATUS: Node must carry both, or no test's result means anything.
    Returns its line of output."""
    d = os.path.abspath(os.path.join(out, 'probe'))
    os.makedirs(d, exist_ok=True)
    src, wasm = os.path.join(d, 'probe.c'), os.path.join(d, 'probe')
    with open(src, 'w', encoding='utf-8') as f:
        f.write(PROBE)
    r = sh([CLANG, *FLAGS, '-std=c99', '-O1', src, '-o', wasm])
    if r.returncode != 0:
        shown(r.stdout + r.stderr)
        raise RuntimeError('the probe does not build')
    got = run_test({'command': node() + [wasm], 'cwd': d}, 60)
    lines = [line for line in got['tail'] if line.startswith('wasm probe:')]
    if got['outcome'] == 'times-out' or got['rc'] != PROBE_STATUS or not lines:
        shown('\n'.join(got['tail']))
        raise RuntimeError(f'under Node the probe exits with {got["rc"]}, not '
                           f'{PROBE_STATUS}, or prints no line: Node does not carry a '
                           f'program\'s output and exit status')
    if '__wasm32__ 1,' not in lines[0] or 'a file in its directory yes' not in lines[0]:
        raise RuntimeError(f'the probe is not wasm32\'s, or its file did not read back: '
                           f'{lines[0]}')
    return lines[0]


def configure_and_build(build, out):
    b = os.path.abspath(os.path.join(out, build))
    shutil.rmtree(b, ignore_errors=True)
    r = sh(['cmake', '-S', ROOT, '-B', b, '-G', 'Unix Makefiles',
            '-DCMAKE_TOOLCHAIN_FILE=' + os.path.join(HERE, 'toolchain.cmake'),
            '-DCMAKE_BUILD_TYPE=' + build])
    if r.returncode != 0:
        shown('\n'.join((r.stdout + r.stderr).splitlines()[-30:]))
        raise RuntimeError(f'{build}: CMake does not configure')
    # -k: the tests that build are built, whatever does not.
    r = sh(['cmake', '--build', b, '--parallel', str(os.cpu_count() or 2), '--', '-k'])
    with open(b + '.build.log', 'w') as f:
        f.write(r.stdout + r.stderr)
    return b


def attributes(b, name, binary):
    """The binary's format, as file(1) gives it, and whether each of its
    test's files was compiled for wasm32-wasi with wasi-libc's headers alone
    (CMake's compile_commands.json, where CMake puts the target, which its
    flags.make does not hold); and their problems."""
    kind = sh(['file', '-b', binary]).stdout.strip()
    problems = []
    if not kind.startswith('WebAssembly (wasm) binary module'):
        problems.append(f'it is {kind}')
    path = os.path.join(b, 'compile_commands.json')
    entries = json.load(open(path, encoding='utf-8')) if os.path.exists(path) else []
    mine = [e for e in entries
            if f'CMakeFiles/{name}.dir/' in e.get('output', '').replace(os.sep, '/')]
    if not mine:
        problems.append('compile_commands.json has no command of it')
    for want in ('--target=' + TARGET, '-nostdlibinc', '-isystem ' + HEADERS):
        if any(want not in e.get('command', '') for e in mine):
            problems.append(f'a command of it has no {want}')
    return (f'{kind}; {len(mine)} file(s) compiled with --target={TARGET} -nostdlibinc '
            f'-isystem {HEADERS}'), problems


def leg(build, out, pins):
    """One build type: (notice line, differences, data), or raises."""
    t0 = time.time()
    b = configure_and_build(build, out)
    tests = cortexm.listed(b)
    if not tests:
        raise RuntimeError(f'{build}: CTest lists no test')
    rows = []
    for t in tests:
        want = expected(pins, t['name'], build)
        if os.path.exists(t['command'][-1]):
            got = run_test(t, PINNED_TIMEOUT if want[0] == 'times-out' else TIMEOUT)
        else:
            got = {'outcome': 'not-built', 'rc': None, 'fails': None, 'fail_lines': [],
                   'why': why_not_built(b, t['name'], dict(os.environ)), 'seconds': None}
        rows.append({'name': t['name'], 'got': got, 'want': want})
    built = [t for t in tests if os.path.exists(t['command'][-1])]
    if not built:
        raise RuntimeError(f'{build}: no test built')
    attrs, attr_problems = attributes(b, built[0]['name'], built[0]['command'][-1])
    if attr_problems:
        raise RuntimeError(f'{build}: {built[0]["name"]} is not wasm32-wasi\'s: '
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
    line = f'wasm {build}: {len(rows)} tests, {len(passed)} passed, {len(failed)} failed'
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
    print(f'--- {build}: {built[0]["name"]}: {attrs}')
    ran = sorted((r for r in rows if r['got']['seconds'] is not None),
                 key=lambda r: -r['got']['seconds'])
    print(f'--- {build}: seconds: '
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
        print(f'--- {build}: differences from the pins ({len(diffs)}) ---')
        shown('\n'.join(diffs))
    data = {'build': build, 'minutes': round(minutes, 1), 'tests': len(rows),
            'passed': [r['name'] for r in passed],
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
    for build in BUILDS:
        for t in sorted({p['test'] for p in pins}):
            m = matching(pins, t, build)
            if len(m) > 1:
                problems.append(f'pins.txt:{m[0]["line"]},{m[1]["line"]}: {t} pinned '
                                f'twice for {build}')
    for f in SUPPORT:
        if not os.path.exists(os.path.join(HERE, f)):
            problems.append(f'tools/wasm/{f}: no such file')
    for p in problems:
        print('  ' + p)
    print(f'wasm check: {len(pins)} pins, {len(tests)} tests in CMakeLists.txt; '
          f'{len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    if argv[:1] == ['check'] and len(argv) == 1:
        return check()
    report_only = '--report-only' in argv
    args = [a for a in argv if a != '--report-only']
    if not args or args[0] != 'run' or any(b not in BUILDS for b in args[1:]):
        print(__doc__)
        return 2
    builds = args[1:] or list(BUILDS)
    for v in versions():
        print(v)
    print(f'Target: {facts()}')
    print('Node: ' + ' '.join(node()))
    pins, problems = read_pins()
    os.makedirs(OUT, exist_ok=True)
    all_diffs = list(problems)
    try:
        for name in (CLANG, NODE, 'file'):
            if not shutil.which(name):
                raise RuntimeError(f'{name} must be installed')
        line = probe(OUT)
        print(line)
        print(f'::notice title=wasm probe::{line}')
        for build in builds:
            line, diffs, _ = leg(build, OUT, pins)
            print(f'::notice title=wasm {build}::{line}')
            all_diffs += diffs
    except RuntimeError as e:
        print(f'::error title=wasm::{e}')
        return 1
    if all_diffs and ENFORCE and not report_only:
        print(f'::error title=wasm::{len(all_diffs)} difference(s) from tools/wasm/pins.txt')
        return 1
    if all_diffs:
        print(f'REPORT-ONLY: {len(all_diffs)} difference(s) from the pins, not failing '
              f'({"--report-only" if report_only else "ENFORCE is off"})')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
