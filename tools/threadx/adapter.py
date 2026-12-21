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
author's Nucleo, -mfloat-abi=hard -mfpu=fpv4-sp-d16), then adapter_test.c
for it, both ways, at Canon-C's warnings and -O2, with
CANON_LIFETIME_NO_ATOMICS as Canon-C's Cortex-M builds have it, and links
each as Canon-C's Cortex-M tests under QEMU are linked
(tools/cortexm/cortexm.py: its startup.c, its cortexm.ld, newlib and its
semihosting library, rdimon), with cortex_m4.c, what ThreadX's port takes
from an application: a vector table with the port's PendSV_Handler and the
tick's SysTick_Handler, and _tx_initialize_low_level (VERIFY-323). It runs
each on QEMU's mps2-an386, a Cortex-M4F, as cortexm.py runs Canon-C's
tests there, and fails as "linux" does. Then the author's NUCLEO-F446RE's
programs (VERIFY-324): the same objects, linked for the board's memory
with cortex_m4.c for its clock at reset, as nucleo.py gives them; each run
on QEMU's netduinoplus2, an STM32F405 with that memory at those addresses,
and failing the leg unless it exits 0 and prints what it printed on
mps2-an386. They are kept in threadx_adapter_out/threadx-nucleo-f446re/,
with what each printed and SHA256SUMS: the artifact the job attaches,
which nucleo.py runs on the board.

Both legs build the guide's examples too, docs/threadx/examples/*.c, as
the test is built, with contracts on, run each, and compare what it prints
with its .out file beside it: a leg fails if one differs or does not exit
0. "cortex-m4" posts the size of each program too, as arm-none-eabi-size
gives it.

Each leg posts its results as notices.
"""
import json
import os
import re
import shlex
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
CORTEXM = os.path.join(ROOT, 'tools', 'cortexm')
sys.path.insert(0, HERE)
sys.path.insert(1, CORTEXM)
import threadx  # noqa: E402
import cortexm  # noqa: E402
import nucleo  # noqa: E402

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
LOW_LEVEL = os.path.join(HERE, 'cortex_m4.c')
STARTUP = os.path.join(CORTEXM, 'startup.c')
LINKER = os.path.join(CORTEXM, 'cortexm.ld')
NEWLIB = ['--specs=rdimon.specs', '-nostartfiles', '-T', LINKER]
BOARD = cortexm.CPUS['m4']['qemu'] + cortexm.SEMIHOSTING     # mps2-an386, then the ELF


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
        found, differ, counted = counts(out)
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


def counts(out):
    """The test's summary, and the names of its checks that differ."""
    found = re.search(r'adapter_test: (\d+) checks, (\d+) as expected', out)
    differ = [l.split('  ')[0][5:].strip() for l in out.splitlines() if l.endswith(' DIFFERS')]
    counted = f'{found.group(1)} checks, {found.group(2)} as expected' if found else 'no summary'
    return found, differ, counted


def cortex_m4():
    lib, flags, (commit, digest, files) = build_threadx('cortex-m4f',
                                                        os.path.join(HERE, 'cortex-m4f.cmake'))
    gcc, qemu = version('arm-none-eabi-gcc'), version(BOARD[0])
    title = 'threadx adapter cortex-m4'
    notice(title, f"ThreadX at {commit[:12]}, its {files} files as pinned, built by its CMake with "
                  f"cortex-m4f.cmake")

    def compile_c(source, extra, name):
        """The object, and what stopped it if none."""
        obj = os.path.join(OUT, name + '.o')
        status, out = run(['arm-none-eabi-gcc', *HARD, *WARN, *extra, '-c', source, '-o', obj])
        if status != 0:
            return None, f'exit {status}, {diagnostics(out)} diagnostic(s)'
        return obj, None

    support = {}
    for key, name, source, extra in (('startup', 'startup-m4', STARTUP, []),
                                     ('qemu', 'cortex_m4-m4', LOW_LEVEL, flags),
                                     ('board', 'cortex_m4-f446re', LOW_LEVEL,
                                      [*nucleo.DEFINES, *flags])):
        support[key], why = compile_c(source, extra, name)
        if why:
            raise RuntimeError(f'{os.path.relpath(source, ROOT)} does not compile for the '
                               f'Cortex-M4F: {why}')

    def link(obj, board, elf, label, sizes):
        """What stopped the link, if anything."""
        memory = nucleo.LINK if board else []
        status, out = run(['arm-none-eabi-gcc', *HARD, *NEWLIB, *memory, support['startup'],
                           support['board' if board else 'qemu'], obj, lib, '-o', elf])
        if status != 0:
            return f'not linked, exit {status}'
        out = must(['arm-none-eabi-size', elf], f'arm-none-eabi-size {os.path.basename(elf)}')
        text, data, bss = out.splitlines()[1].split()[:3]
        sizes.append(f'{label} {text}, {data}, {bss}')
        return None

    sizes = []
    programs = []      # (the board's name for it, its label, its object, what it printed)
    for mode, defines in MODES:
        tag = 'norequire' if defines else 'contracts'
        name = f'adapter_test-m4-{tag}'
        obj, why = compile_c(TEST, [*defines, *CANON, *flags], name)
        why = why or link(obj, False, os.path.join(OUT, name + '.elf'), f'adapter_test ({mode})',
                          sizes)
        if why:
            notice(title, f'adapter_test.c ({mode}), arm-none-eabi-gcc {gcc} hard float: {why}')
            raise RuntimeError(f'adapter_test.c ({mode}) does not build for the Cortex-M4F: {why}')
        status, out = run(BOARD + [os.path.join(OUT, name + '.elf')], timeout=RUN_LIMIT)
        found, differ, counted = counts(out)
        notice(title, f'adapter_test.c ({mode}), arm-none-eabi-gcc {gcc} hard float at -std=c99 '
                      f'-Wall -Wextra -Wpedantic -Werror -O2, linked with ThreadX\'s Cortex-M4 '
                      f'port, cortex_m4.c and tools/cortexm/startup.c, run on QEMU {qemu}\'s '
                      f'mps2-an386: exit {status}; {counted}'
                      + (f'; differing: {"; ".join(differ[:8])}' if differ else ''))
        if status != 0 or not found or found.group(1) != found.group(2):
            raise RuntimeError(f'adapter_test ({mode}) on the Cortex-M4F: exit {status}, {counted}')
        programs.append((f'adapter_test-{tag}', f'adapter_test ({mode})', obj, out))
    names = examples()
    printed = []
    for name in names:
        tag = f'example-m4-{name[:-2]}'
        obj, why = compile_c(os.path.join(EXAMPLES, name), [*CANON, *flags], tag)
        why = why or link(obj, False, os.path.join(OUT, tag + '.elf'), name[:-2], sizes)
        if why:
            print(f'{name}: {why}', flush=True)
            continue
        status, out = run(BOARD + [os.path.join(OUT, tag + '.elf')], timeout=RUN_LIMIT)
        with open(os.path.join(EXAMPLES, name[:-2] + '.out')) as f:
            expected = f.read()
        if status == 0 and out == expected:
            printed.append(name)
            programs.append((name[:-2], name[:-2], obj, out))
        else:
            print(f'{name}: exit {status}; expected:\n{expected}', flush=True)
    notice(title, f'examples ({", ".join(names)}), arm-none-eabi-gcc {gcc} hard float at the same '
                  f'warnings, linked the same way, run on QEMU {qemu}\'s mps2-an386: '
                  f'{len(printed)} of {len(names)} exit 0 and print their .out')
    notice(title, 'sizes in bytes, text, data and bss, by arm-none-eabi-size: ' + '; '.join(sizes))
    if len(printed) != len(names):
        raise RuntimeError('an example does not print its .out on the Cortex-M4F')
    nucleo_f446re(programs, link, qemu, title)


def nucleo_f446re(programs, link, qemu, title):
    """The NUCLEO-F446RE's programs (VERIFY-324): the same objects, linked
    for its memory with cortex_m4.c for its clock at reset; each run on
    QEMU's netduinoplus2, an STM32F405 with that memory at those addresses,
    and kept, with what it printed and SHA256SUMS, as the artifact the
    author's nucleo.py runs on the board."""
    if tuple(p[0] for p in programs) != nucleo.PROGRAMS:
        raise RuntimeError(f'the programs, {[p[0] for p in programs]}, are not nucleo.py\'s')
    board = os.path.join(OUT, nucleo.ARTIFACT)
    shutil.rmtree(board, ignore_errors=True)
    os.makedirs(board)
    sizes, same = [], 0
    for name, label, obj, printed in programs:
        elf = os.path.join(board, name + '.elf')
        why = link(obj, True, elf, label, sizes)
        if why:
            raise RuntimeError(f'{name} for the NUCLEO-F446RE: {why}')
        status, out = run(nucleo.QEMU + [elf], timeout=RUN_LIMIT)
        with open(os.path.join(board, name + '.out'), 'w') as f:
            f.write(out)
        if status == 0 and out == printed:
            same += 1
        else:
            print(f'{name} on the STM32F405: exit {status}; on mps2-an386 it printed:\n{printed}',
                  flush=True)
    with open(os.path.join(board, nucleo.SUMS), 'w') as f:
        f.write(nucleo.sums_text(board))
    notice(title, f"the NUCLEO-F446RE's {len(programs)} programs, the same objects linked for its "
                  f"memory (flash at 0x08000000, 512 KiB; RAM at 0x20000000, 128 KiB) with "
                  f"cortex_m4.c for its {nucleo.CLOCK_HZ // 1000000} MHz clock at reset, run on "
                  f"QEMU {qemu}'s netduinoplus2, an STM32F405: {same} of {len(programs)} exit 0 "
                  f"and print what they printed on mps2-an386")
    notice(title, "the NUCLEO-F446RE's programs, sizes in bytes, text, data and bss: "
                  + '; '.join(sizes))
    with open(os.path.join(board, nucleo.SUMS)) as f:
        sums = [line.split() for line in f.read().splitlines()]
    notice(title, f"the NUCLEO-F446RE's programs and what each printed, {nucleo.ARTIFACT}'s "
                  f"{nucleo.SUMS}: " + '; '.join(f'{n} {h}' for h, n in sums))
    if same != len(programs):
        raise RuntimeError('a program for the NUCLEO-F446RE does not print on the STM32F405 '
                           'what it printed on mps2-an386')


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
