#!/usr/bin/env python3
"""
cpp.py -- the test suite as C++ (VERIFY-335), for 21 · C++.

Canon-C is a C99 library whose headers a C++17 program can include too
(core/primitives/types.h, "C++"). CMakeLists.txt's CANON_TESTS_AS_CXX
compiles the 63 tests as C++, and adds test/cpp/'s: a program of two C++
files and a C one, built with the C++ standard library's headers after
Canon-C's and before them, and the types a container or a Result must take
and must refuse. This configures, builds and runs it.

    python3 tools/cpp/cpp.py suite STD BUILD... [--sanitize] [--only-cpp]
                                   [--report-only] [-- CMAKE_ARGUMENT...]
        The suite on this machine at C++ STD, once for each BUILD (Release,
        Debug, ...), with the compiler CMake finds, or the arguments name.
        --sanitize: ASan and UBSan, in Debug. --only-cpp: test/cpp/'s tests
        alone, for a compiler that does not take the 63 at STD: Visual C++
        has designated initializers, which many of them use, since C++20.
        A test that does not build or does not pass fails the run, unless it
        is --report-only, a run that measures.

    python3 tools/cpp/cpp.py cortexm CPU LIBC STD BUILD...
        The suite as C++ on a Cortex-M under QEMU, as tools/cortexm/ runs it
        as C, with arm-none-eabi-g++, -fno-exceptions, -fno-rtti and
        -nostdlib++, which links nothing of C++'s runtime: a test that needs
        it is not built. Each test must do what tools/cortexm/pins.txt says
        it does as C.

    python3 tools/cpp/cpp.py headers CXX...
        Each public header alone, as C++17, without exceptions and RTTI: it
        compiles. Those that tools/freestanding/pins.txt says a build without
        a C library can use are built that way, as tools/freestanding/ builds
        them as C, every function kept, and must call only what they call as
        C, by its C name: memops.h's five, canon_contract_handler and the
        compiler's helpers.

Each prints one notice, for the run's page.
"""
import collections
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = 'cpp_out'
OWN = ('cpp_test', 'cpp_test_std_first')     # test/cpp/'s programs
SHOWN = 150                                  # lines of a build's errors and warnings
CUT = 3800                                   # GitHub cuts a notice at 4096


def sh(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, encoding='utf-8', errors='replace', **kw)


def notice(title, text):
    print(f'::notice title={title}::{text[:CUT]}')


def compiler(b):
    """The C++ compiler CMake chose: its name and version."""
    for d, _, files in os.walk(os.path.join(b, 'CMakeFiles')):
        if 'CMakeCXXCompiler.cmake' in files:
            with open(os.path.join(d, 'CMakeCXXCompiler.cmake'), encoding='utf-8') as f:
                got = dict(re.findall(r'^set\((CMAKE_CXX_COMPILER_ID|CMAKE_CXX_COMPILER_VERSION|'
                                      r'MSVC_CXX_ARCHITECTURE_ID) "?([^")]*)"?\)', f.read(), re.M))
            name = {'GNU': 'GCC', 'MSVC': 'Visual C++'}.get(got.get('CMAKE_CXX_COMPILER_ID', '?'),
                                                          got.get('CMAKE_CXX_COMPILER_ID', '?'))
            arch = got.get('MSVC_CXX_ARCHITECTURE_ID')
            return f'{name} {got.get("CMAKE_CXX_COMPILER_VERSION", "?")}' + (f' {arch}' if arch else '')
    return 'compiler not found'


def errors(log):
    """Each error and warning line of a build, once, without the paths' start
    and what MSBuild adds; and how many of each kind."""
    root, seen = ROOT.replace('\\', '/') + '/', []
    for line in log.splitlines():
        if re.search(r'\b(error|warning)\b( [A-Z]+\d+)?:', line) and 'MSB' not in line:
            line = re.sub(r'\s*\[[^\]]*\.vcxproj[^\]]*\]$', '', line.strip().replace('\\', '/').replace(root, ''))
            line = re.sub(r'^\d+>', '', line)
            if line not in seen:
                seen.append(line)
    kinds = collections.Counter(m.group(0) if m else 'error' for m in
                                (re.search(r'\b(?:C|LNK|D)\d{4}\b|(?<=\[)-W[\w+=-]+', line) for line in seen))
    return seen, ', '.join(f'{k} {n}' for k, n in kinds.most_common(12))


def suite(std, build, sanitize, only_cpp, cmake_args):
    """One build: (a sentence for the notice, the names of the tests that fail)."""
    b = os.path.abspath(os.path.join(OUT, f'{std}-{build}'))
    shutil.rmtree(b, ignore_errors=True)
    r = sh(['cmake', '-S', ROOT, '-B', b, f'-DCMAKE_BUILD_TYPE={build}', '-DCANON_TESTS_AS_CXX=ON',
            f'-DCMAKE_CXX_STANDARD={std}', f'-DENABLE_SANITIZERS={"ON" if sanitize else "OFF"}', *cmake_args])
    if r.returncode != 0:
        print((r.stdout + r.stderr)[-4000:])
        raise RuntimeError(f'C++{std} {build}: CMake does not configure')
    cc = compiler(b)
    print(f'=== C++{std}, {build}{", sanitized" if sanitize else ""}: {cc}', flush=True)
    with open(os.path.join(b, 'CMakeCache.txt'), encoding='utf-8', errors='replace') as f:
        cache = f.read()
    keep_going = (['--', '-k'] if 'CMAKE_GENERATOR:INTERNAL=Unix Makefiles' in cache else
                  ['--', '-k', '0'] if 'CMAKE_GENERATOR:INTERNAL=Ninja\n' in cache else [])   # MSBuild does by itself
    cmd = ['cmake', '--build', b, '--config', build, '--parallel', str(os.cpu_count() or 2)]
    for t in OWN if only_cpp else ():
        cmd += ['--target', t] if t == OWN[0] else [t]
    r = sh(cmd + keep_going)      # what builds is built, whatever does not
    found, kinds = errors(r.stdout + r.stderr)
    for line in found[:SHOWN]:
        print('    ' + line[:300])
    if len(found) > SHOWN:
        print(f'    ... and {len(found) - SHOWN} more')
    if r.returncode != 0 and not found:
        print((r.stdout + r.stderr)[-3000:])
    r = sh(['ctest', '--test-dir', b, '-C', build, '--timeout', '300', '--output-on-failure', '--no-tests=error']
           + (['-R', '^cpp_'] if only_cpp else []))
    text = r.stdout + r.stderr
    m = re.search(r'^\d+% tests passed(?:, (\d+) tests? failed)? out of (\d+)', text, re.M)
    if not m:
        print(text[-3000:])
        raise RuntimeError(f'C++{std} {build}: CTest gives no summary')
    failed = re.findall(r'^\s*\d+ - (\S+) \((.*?)\)', text, re.M)
    if failed:
        print(text[-20000:])
    total, bad = int(m.group(2)), int(m.group(1) or 0)
    # The language cpp_test was compiled as, from the program itself.
    exe = next((os.path.join(d, n) for d, _, fs in os.walk(b) for n in fs
                if n in ('cpp_test', 'cpp_test.exe') and os.access(os.path.join(d, n), os.X_OK)), None)
    says = sh([exe]).stdout.strip().splitlines()[-1:] if exe else []
    lang = re.search(r'__cplusplus (\d+)', says[0]) if says else None
    line = (f'{build}{" with ASan and UBSan" if sanitize else ""}: {total - bad} of {total} tests passed'
            + (' (' + ', '.join(f'{n} {why.lower()}' for n, why in failed) + ')' if failed else '')
            + (f', {len(found)} diagnostic(s): {kinds}' if found else ''))
    print(line)
    return cc, lang.group(1) if lang else None, line, [n for n, _ in failed]


def run_suite(a, rest):
    flags = {f for f in ('--sanitize', '--only-cpp', '--report-only') if f in a}
    a = [x for x in a if x not in flags]
    std, builds = a[0], a[1:]
    lines, bad, cc, lang = [], [], '?', None
    title = f'c++{std}'
    try:
        for build in builds:
            cc, got, line, failed = suite(std, build, '--sanitize' in flags and build == 'Debug', '--only-cpp' in flags, rest)
            title, lang = f'c++{std} {cc}', got or lang
            lines.append(line)
            bad += failed
    except RuntimeError as e:
        print(f'::error title={title}::{e}')
        return 1
    notice(title, f'__cplusplus {lang or "not known"}; ' + '; '.join(lines)
           + ('; REPORT-ONLY' if '--report-only' in flags else ''))
    if bad and '--report-only' not in flags:
        print(f'::error title={title}::{len(bad)} test(s) not passed')
        return 1
    return 0


def run_cortexm(cpu, libc, std, builds):
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'cortexm'))
    import cortexm as cm    # the C suite's runner and its pins

    def configure_and_build(toolchain, cpu, libc, build, out, env):
        b = os.path.abspath(os.path.join(out, f'cpp-{cpu}-{libc}-{build}-{std}'))
        shutil.rmtree(b, ignore_errors=True)
        flags = env['CANON_CM_FLAGS'] + (' --specs=picolibc.specs' if libc == 'picolibc' else '')
        r = sh(['cmake', '-S', ROOT, '-B', b, '-G', 'Unix Makefiles',
                '-DCMAKE_TOOLCHAIN_FILE=' + os.path.join(cm.HERE, 'toolchain.cmake'),
                f'-DCMAKE_BUILD_TYPE={build}', '-DCANON_TESTS_AS_CXX=ON', f'-DCMAKE_CXX_STANDARD={std}',
                '-DCANON_CPP_NO_STD=ON', '-DCMAKE_CXX_COMPILER=arm-none-eabi-g++',
                f'-DCMAKE_CXX_FLAGS={flags} -fno-exceptions -fno-rtti -nostdlib++'], env=env)
        if r.returncode != 0:
            print((r.stdout + r.stderr)[-3000:])
            raise RuntimeError(f'{cm.label(toolchain, cpu, libc, build)}: CMake does not configure')
        r = sh(['cmake', '--build', b, '--parallel', str(os.cpu_count() or 2), '--', '-k'], env=env)
        with open(b + '.build.log', 'w', encoding='utf-8') as f:
            f.write(r.stdout + r.stderr)
        return b

    cm.configure_and_build = configure_and_build
    for v in cm.versions('ubuntu'):
        print(v)
    print(f'C library: {cm.libc_facts(cpu, libc)}')
    pins, problems = cm.read_pins()
    os.makedirs(OUT, exist_ok=True)
    title, lines, bad = f'c++{std} cortex-m {cpu} {libc}', [], list(problems)
    try:
        env = cm.environment(cpu, libc, cm.support(cpu, libc, OUT))
        for build in builds:
            line, diffs, _ = cm.leg('ubuntu', cpu, libc, build, OUT, env, pins)
            lines.append(re.sub(r'; [0-9.]+ minutes$', '', line.split(f'{cpu} {libc} ', 1)[-1]))
            bad += diffs
    except RuntimeError as e:
        print(f'::error title={title}::{e}')
        return 1
    notice(title, '; '.join(lines) + '; without exceptions, RTTI and the C++ runtime')
    if bad:
        print(f'::error title={title}::{len(bad)} difference(s) from tools/cortexm/pins.txt')
        return 1
    return 0


def run_headers(cxxs):
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'freestanding'))
    import freestanding as fs    # the C check: its units, flags and pins
    pins, helpers = fs.read_pins()
    free = [h for h, (status, _, _) in sorted(pins.items()) if status == 'freestanding']
    hosted = sorted(set(pins) - set(free))
    gcc, lines, bad = fs.Compiler('gcc'), [], 0
    with tempfile.TemporaryDirectory() as tmp:
        names = {h: fs.defined_functions(gcc, h, tmp, True)[0] for h in free}
        for cxx in cxxs:
            comp, ok = fs.Compiler(cxx), {True: 0, False: 0}
            print(f'=== {cxx}: {comp.version}', flush=True)
            flags = ['-x', 'c++', '-std=c++17'] + fs.WARN[1:] + ['-fno-exceptions', '-fno-rtti', '-O0']
            may = fs.ENV | fs.OWN | helpers.get((comp.name, 'x86_64'), set())
            for h in free + hosted:
                calls, alone = set(), h in hosted
                if alone:
                    st, err, _ = comp.compile(flags, fs.unit(h), tmp)
                else:
                    # the table of what is kept has a name others see, or Clang finds it unused
                    text = fs.code_unit(h) + 'extern void (*const canon_fs_keep_[])(void);\n'
                    st, err, obj = comp.compile(flags + comp.free([]) + fs.CODE, fs.keep(text, names[h]), tmp)
                    if st == 0:
                        calls = {s for s in fs.nm(obj, 'u') - may if not re.match(r'(_Z\d+)?canon_tu_', s)}   # the unit's own
                if st == 0 and not calls:
                    ok[alone] += 1
                else:
                    bad += 1
                    print(f'FAIL: {h}: ' + (f'calls {" ".join(sorted(calls))}' if calls else fs.first_error(err)))
            lines.append(f'{comp.version}: {ok[False]} of {len(free)} without a C library, calling only what they call as C, '
                         f'and {ok[True]} of {len(hosted)} with one')
    notice('c++17 each header alone', '; '.join(lines))
    return 1 if bad else 0


def main(argv):
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding='utf-8', errors='replace')      # Windows' is not
    rest = argv[argv.index('--') + 1:] if '--' in argv else []
    a = argv[:argv.index('--')] if '--' in argv else argv
    if a[:1] == ['suite'] and len(a) >= 3 and a[1].isdigit():
        return run_suite(a[1:], rest)
    if a[:1] == ['cortexm'] and len(a) >= 5 and a[3].isdigit():
        return run_cortexm(a[1], a[2], a[3], a[4:])
    if a[:1] == ['headers'] and len(a) >= 2:
        return run_headers(a[1:])
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
