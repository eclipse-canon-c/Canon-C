#!/usr/bin/env python3
"""adapter.py -- integrations/threadx/canon_threadx.h built and tested
against ThreadX itself, at the pin (VERIFY-321).

    python3 tools/threadx/adapter.py linux x86_64|i386
    python3 tools/threadx/adapter.py cortex-m4

Each leg fetches ThreadX by threadx.py, the pinned commit by its hash,
checked against its pinned manifest, and builds its library as ThreadX's
CMake files do, the target threadx at the build type ThreadX leaves unset.

"linux WIDTH" builds the Linux port, at x86_64 with ThreadX's
cmake/linux.cmake and at i386 with linux-i386.cmake, the same file at
-m32 as ThreadX's own regression tests build it; then adapter_test.c
twice, as it is and with CANON_NO_REQUIRE, by GCC at Canon-C's warnings
(-std=c99 -Wall -Wextra -Wpedantic -Werror) and -O2, with ThreadX's
include directories and definitions as the library's own compile has them
(its compile_commands.json), ThreadX's directories with -I like any
other, and runs each; and compiles each with Clang too. A leg fails if
ThreadX does not build, a build of the test fails or warns, or a run does
not end "adapter_test: N checks, N as expected" with exit 0.

"cortex-m4" builds the library with Ubuntu's arm-none-eabi-gcc through
cortex-m4f.cmake (ThreadX's cmake/cortex_m4.cmake with the FPU of the
author's Nucleo, -mfloat-abi=hard -mfpu=fpv4-sp-d16), and compiles
adapter_test.c for it, both ways, at Canon-C's warnings and -O2, with
CANON_LIFETIME_NO_ATOMICS as Canon-C's Cortex-M builds have it: compiled,
not linked or run, until the records that run it under QEMU and on the
board. It fails if a compile fails or warns.

Both legs build the guide's examples too, docs/threadx/examples/*.c, as
the test is built, with contracts on: "linux" runs each and compares what
it prints with its .out file beside it, and fails if one differs or does
not exit 0; "cortex-m4" compiles each.

Each leg posts its results as notices.
"""
import json
import os
import re
import shlex
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import threadx  # noqa: E402

OUT = 'threadx_adapter_out'
TEST = os.path.join(HERE, 'adapter_test.c')
WARN = ['-std=c99', '-Wall', '-Wextra', '-Wpedantic', '-Werror', '-O2']
CANON = ['-I', ROOT, '-I', os.path.join(ROOT, 'integrations', 'threadx')]
MODES = (('contracts on', []), ('CANON_NO_REQUIRE', ['-DCANON_NO_REQUIRE']))
HARD = ['-mthumb', '-mcpu=cortex-m4', '-mfloat-abi=hard', '-mfpu=fpv4-sp-d16',
        '-DCANON_LIFETIME_NO_ATOMICS']
LIBRARY_SOURCE = 'common/src/tx_initialize_high_level.c'
RUN_LIMIT = 120      # seconds a run of the test, or of an example
EXAMPLES = os.path.join(ROOT, 'docs', 'threadx', 'examples')


def examples():
    return sorted(f for f in os.listdir(EXAMPLES) if f.endswith('.c'))


def notice(title, text):
    text = text.replace('%', '%25').replace('\r', '%0D').replace('\n', '%0A')
    print(f'::notice title={title}::{text}', flush=True)


def run(cmd, timeout=None, show=True):
    """(exit status, output), the status None if the time limit stopped it."""
    print('$ ' + ' '.join(shlex.quote(c) for c in cmd), flush=True)
    try:
        proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              timeout=timeout)
        status, out = proc.returncode, proc.stdout
    except subprocess.TimeoutExpired as e:
        status, out = None, e.output or b''
    out = out.decode(errors='replace')
    if show:
        print(out, end='' if out.endswith('\n') or not out else '\n', flush=True)
    return status, out


def must(cmd, what, timeout=None):
    status, out = run(cmd, timeout)
    if status != 0:
        raise RuntimeError(f'{what}: exit {status}')
    return out


def version(cc):
    first = must([cc, '--version'], f'{cc} --version').splitlines()[0]
    found = re.search(r'(\d+\.\d+\.\d+)', first)
    return found.group(1) if found else first


def diagnostics(text):
    return len([l for l in text.splitlines() if ': warning: ' in l or ': error: ' in l])


def build_threadx(leg, toolchain):
    """ThreadX's library, built by its CMake files with toolchain: the
    archive, and its definitions and include directories as the library's
    own compile of LIBRARY_SOURCE has them."""
    src = os.path.join(OUT, 'threadx')
    commit, digest, files = threadx.fetch(src)
    build = os.path.join(OUT, f'build-{leg}')
    must(['cmake', '-S', src, '-B', build,
          f'-DCMAKE_TOOLCHAIN_FILE={os.path.abspath(toolchain)}',
          '-DCMAKE_EXPORT_COMPILE_COMMANDS=ON'], 'CMake does not configure ThreadX')
    must(['cmake', '--build', build, '--target', 'threadx'], 'CMake does not build ThreadX')
    with open(os.path.join(build, 'compile_commands.json')) as f:
        entries = json.load(f)
    for entry in entries:
        if entry['file'].replace('\\', '/').endswith(LIBRARY_SOURCE):
            args = entry.get('arguments') or shlex.split(entry['command'])
            break
    else:
        raise RuntimeError(f'{LIBRARY_SOURCE} not in compile_commands.json')
    defines, dirs, i = [], [], 0
    while i < len(args):
        a = args[i]
        if a in ('-D', '-I', '-isystem') and i + 1 < len(args):
            (defines if a == '-D' else dirs).append(args[i + 1])
            i += 2
            continue
        if a.startswith('-D'):
            defines.append(a[2:])
        elif a.startswith('-isystem'):
            dirs.append(a[len('-isystem'):])
        elif a.startswith('-I'):
            dirs.append(a[2:])
        i += 1
    flags = [f'-D{d}' for d in defines] + [a for d in dirs for a in ('-I', d)]
    return os.path.join(build, 'libthreadx.a'), flags, (commit, digest, files)


def linux(width):
    if width == 'x86_64':
        toolchain, named, m32 = os.path.join(OUT, 'threadx', 'cmake', 'linux.cmake'), \
            'cmake/linux.cmake', []
    else:
        toolchain, named, m32 = os.path.join(HERE, 'linux-i386.cmake'), 'linux-i386.cmake', ['-m32']
    lib, flags, (commit, digest, files) = build_threadx(f'linux-{width}', toolchain)
    gcc, clang = version('gcc'), version('clang')
    notice(f'threadx adapter linux {width}',
           f"ThreadX at {commit[:12]}, its {files} files as pinned, built by its CMake with "
           f"{named}")
    for mode, defines in MODES:
        tag = 'norequire' if defines else 'contracts'
        program = os.path.join(OUT, f'adapter_test-{width}-{tag}')
        status, out = run(['gcc', *m32, *WARN, *defines, *CANON, *flags, TEST, lib, '-pthread',
                           '-o', program])
        if status != 0:
            raise RuntimeError(f'adapter_test.c ({mode}) does not build with GCC {gcc}: '
                               f'{diagnostics(out)} diagnostic(s)')
        status, out = run([os.path.abspath(program)], timeout=RUN_LIMIT)
        found = re.search(r'adapter_test: (\d+) checks, (\d+) as expected', out)
        differ = [l.split('  ')[0][5:].strip() for l in out.splitlines() if l.endswith(' DIFFERS')]
        counted = f'{found.group(1)} checks, {found.group(2)} as expected' if found else 'no summary'
        notice(f'threadx adapter linux {width}',
               f'adapter_test.c ({mode}), GCC {gcc} at -std=c99 -Wall -Wextra -Wpedantic -Werror '
               f'-O2: built; exit {status}; {counted}'
               + (f'; differing: {"; ".join(differ[:8])}' if differ else ''))
        if status != 0 or not found or found.group(1) != found.group(2):
            raise RuntimeError(f'adapter_test ({mode}) at {width}: exit {status}, {counted}')
        status, out = run(['clang', *m32, *WARN, *defines, *CANON, *flags, '-c', TEST, '-o',
                           program + '.clang.o'])
        notice(f'threadx adapter linux {width}',
               f'adapter_test.c ({mode}), Clang {clang} at the same warnings: '
               + ('compiled' if status == 0 else f'exit {status}, {diagnostics(out)} diagnostic(s)'))
        if status != 0:
            raise RuntimeError(f'adapter_test.c ({mode}) does not compile with Clang {clang}')
    names = examples()
    printed = []
    for name in names:
        program = os.path.join(OUT, f'example-{width}-{name[:-2]}')
        status, out = run(['gcc', *m32, *WARN, *CANON, *flags, os.path.join(EXAMPLES, name), lib,
                           '-pthread', '-o', program])
        if status != 0:
            raise RuntimeError(f'{name} does not build with GCC {gcc}: {diagnostics(out)} '
                               f'diagnostic(s)')
        status, out = run([os.path.abspath(program)], timeout=RUN_LIMIT)
        with open(os.path.join(EXAMPLES, name[:-2] + '.out')) as f:
            expected = f.read()
        if status == 0 and out == expected:
            printed.append(name)
        else:
            print(f'{name}: exit {status}; expected:\n{expected}', flush=True)
    notice(f'threadx adapter linux {width}',
           f'examples ({", ".join(names)}), GCC {gcc} at the same warnings, built and run: '
           f'{len(printed)} of {len(names)} exit 0 and print their .out')
    if len(printed) != len(names):
        raise RuntimeError(f'an example does not print its .out at {width}')


def cortex_m4():
    lib, flags, (commit, digest, files) = build_threadx('cortex-m4f',
                                                        os.path.join(HERE, 'cortex-m4f.cmake'))
    gcc = version('arm-none-eabi-gcc')
    notice('threadx adapter cortex-m4',
           f"ThreadX at {commit[:12]}, its {files} files as pinned, built by its CMake with "
           f"cortex-m4f.cmake")
    for mode, defines in MODES:
        tag = 'norequire' if defines else 'contracts'
        status, out = run(['arm-none-eabi-gcc', *HARD, *WARN, *defines, *CANON, *flags, '-c', TEST,
                           '-o', os.path.join(OUT, f'adapter_test-m4-{tag}.o')])
        notice('threadx adapter cortex-m4',
               f'adapter_test.c ({mode}), arm-none-eabi-gcc {gcc} hard float at -std=c99 -Wall '
               f'-Wextra -Wpedantic -Werror -O2: '
               + ('compiled' if status == 0 else f'exit {status}, {diagnostics(out)} diagnostic(s)'))
        if status != 0:
            raise RuntimeError(f'adapter_test.c ({mode}) does not compile for the Cortex-M4F')
    names = examples()
    compiled = 0
    for name in names:
        status, out = run(['arm-none-eabi-gcc', *HARD, *WARN, *CANON, *flags, '-c',
                           os.path.join(EXAMPLES, name), '-o',
                           os.path.join(OUT, f'example-m4-{name[:-2]}.o')])
        compiled += (status == 0)
    notice('threadx adapter cortex-m4',
           f'examples ({", ".join(names)}), arm-none-eabi-gcc {gcc} hard float at the same '
           f'warnings: {compiled} of {len(names)} compiled')
    if compiled != len(names):
        raise RuntimeError('an example does not compile for the Cortex-M4F')


def main(argv):
    if not (argv[:1] == ['linux'] and argv[1:] in (['x86_64'], ['i386'])) and argv != ['cortex-m4']:
        print(__doc__)
        return 2
    os.makedirs(OUT, exist_ok=True)
    try:
        if argv[0] == 'linux':
            linux(argv[1])
        else:
            cortex_m4()
    except RuntimeError as e:
        print(f'::error title=threadx adapter {" ".join(argv)}::{e}', flush=True)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
