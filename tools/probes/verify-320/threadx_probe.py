#!/usr/bin/env python3
"""VERIFY-320's probe: ThreadX at the pin, measured in CI before any of
Canon-C's ThreadX code is written.

    python3 tools/probes/verify-320/threadx_probe.py named
    python3 tools/probes/verify-320/threadx_probe.py linux x86_64|i386
    python3 tools/probes/verify-320/threadx_probe.py cortex-m4

Each leg first fetches ThreadX by tools/threadx/threadx.py: the pinned
commit, by its hash, checked against the pinned manifest of its files, and
asks the repository which commit the tag names now.

"linux WIDTH" builds ThreadX's Linux port as its README and CMake files
say (cmake/linux.cmake, its sample with -DTHREADX_SAMPLE=ON), at x86_64 as
that file builds it, or at i386 with linux-i386.cmake, the same file at
-m32 as ThreadX's own regression tests build it; then runs sample_threadx
for SAMPLE_SECONDS and reads its last report; then builds tx_status.c
against the library, with the library's own include directories and
definitions (its compile_commands.json) as system headers and Canon-C's
warnings, runs it and reads its checks; then compiles tx_api.h alone with
Canon-C's warnings and those directories as -I, with GCC and Clang, and
counts what they say of ThreadX's headers.

"cortex-m4" builds the library with Ubuntu's arm-none-eabi-gcc, through
ThreadX's cmake/cortex_m4.cmake (no FPU flags: soft float) and through
cortex-m4f.cmake (the same with -mfloat-abi=hard -mfpu=fpv4-sp-d16, the
board the author chose), and reads each archive: its objects, the float
ABI each object records (readelf -A), its size; then compiles tx_api.h
alone as for Linux, with the hard-float flags.

Report-only: a leg fails only if it cannot fetch the pin or build at all
(no compiler, CMake does not configure or build). The file steps says
whether it runs ("named" prints it for the job); when it does not, the job
posts that it did not run.
"""
import json
import os
import re
import shlex
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'threadx'))
import threadx  # noqa: E402

OUT = 'threadx_out'
STEPS = os.path.join(HERE, 'steps')
STATUS = os.path.join(HERE, 'tx_status.c')
WARN = ['-std=c99', '-Wall', '-Wextra', '-Wpedantic']
SAMPLE_SECONDS = 10
STATUS_LIMIT = 120   # seconds
SHOWN = 8            # differences or warning flags in a notice
HARD = ['-mthumb', '-mcpu=cortex-m4', '-mfloat-abi=hard', '-mfpu=fpv4-sp-d16']
LIBRARY_SOURCE = 'common/src/tx_initialize_high_level.c'
COUNTERS = re.compile(r'thread (\d) ([a-z ]+):\s+(\d+)')


def notice(title, text):
    text = text.replace('%', '%25').replace('\r', '%0D').replace('\n', '%0A')
    print(f'::notice title={title}::{text}', flush=True)


def enabled():
    if not os.path.exists(STEPS):
        return True
    with open(STEPS) as f:
        words = [w for line in f for w in line.split('#', 1)[0].split()]
    return 'run' in words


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
    out = must([cc, '--version'], f'{cc} --version').splitlines()[0]
    found = re.search(r'(\d+\.\d+\.\d+)', out)
    return found.group(1) if found else out


def warnings(text):
    """The compiler's warnings in text, and their flags with their counts."""
    lines = [l for l in text.splitlines() if ': warning: ' in l]
    flags = {}
    for l in lines:
        found = re.search(r'\[(-W[^\]]+)\]\s*$', l)
        key = found.group(1) if found else '(no flag)'
        flags[key] = flags.get(key, 0) + 1
    return lines, flags


def said(lines, flags):
    if not lines:
        return '0 warning(s)'
    named = ', '.join(f'{k} {v}' for k, v in sorted(flags.items(), key=lambda kv: (-kv[1], kv[0]))[:SHOWN])
    return f'{len(lines)} warning(s): {named}'


def pin(leg):
    src = os.path.join(OUT, 'threadx')
    commit, digest, files = threadx.fetch(src)
    tagged = threadx.tag()
    notice(f'threadx {leg}', f'pin: {threadx.REPOSITORY} at {commit}, fetched by its hash: '
                             f'{files} files, manifest {digest}, both as pinned; the tag '
                             f'{threadx.TAG} names {tagged or "nothing"}')
    return src


def cmake(src, build, toolchain, targets, options=()):
    must(['cmake', '-S', src, '-B', build, f'-DCMAKE_TOOLCHAIN_FILE={os.path.abspath(toolchain)}',
          '-DCMAKE_EXPORT_COMPILE_COMMANDS=ON', *options], 'CMake does not configure')
    return must(['cmake', '--build', build, '--target', *targets], 'CMake does not build')


def library_flags(build):
    """The -D, -I and -isystem arguments of the library's own compile of
    LIBRARY_SOURCE: (definitions, include directories)."""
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
    return defines, dirs


def find(build, name):
    for top, _, files in os.walk(build):
        if name in files:
            return os.path.join(top, name)
    raise RuntimeError(f'{name} not built')


def members(ar, lib):
    status, out = run([ar, 't', lib], show=False)
    if status != 0:
        raise RuntimeError(f'{ar} t: exit {status}')
    return [m for m in out.split() if m]


def headers(cc, flags, defines, dirs, tag):
    """tx_api.h alone, with Canon-C's warnings and ThreadX's directories as -I."""
    unit = os.path.join(OUT, f'headers-{tag}.c')
    with open(unit, 'w') as f:
        f.write('#include "tx_api.h"\n'
                'int canon_threadx_headers(void);\n'
                'int canon_threadx_headers(void) { return (int) TX_SUCCESS; }\n')
    status, out = run([cc, *flags, *WARN, *[f'-D{d}' for d in defines],
                       *[f'-I{d}' for d in dirs], '-c', unit, '-o', unit + '.o'])
    lines, flags_seen = warnings(out)
    errors = len([l for l in out.splitlines() if ': error: ' in l])
    text = said(lines, flags_seen)
    if status != 0:
        text += f', {errors} error(s), exit {status}'
    return text


def last_report(text):
    blocks, current = [], {}
    for line in text.splitlines():
        found = COUNTERS.search(line)
        if found:
            current[int(found.group(1))] = (found.group(2).strip(), int(found.group(3)))
            if len(current) == 8:
                blocks.append(current)
                current = {}
    return blocks[-1] if blocks else None, len(blocks)


def linux(width):
    src = pin(f'linux {width}')
    build = os.path.join(OUT, f'build-{width}')
    if width == 'x86_64':
        toolchain, flags, named = os.path.join(src, 'cmake', 'linux.cmake'), [], 'cmake/linux.cmake'
    else:
        toolchain, flags, named = os.path.join(HERE, 'linux-i386.cmake'), ['-m32'], 'linux-i386.cmake'
    gcc = version('gcc')
    out = cmake(src, build, toolchain, ['threadx', 'sample_threadx'], ['-DTHREADX_SAMPLE=ON'])
    lib = os.path.join(build, 'libthreadx.a')
    objects = members('ar', lib)
    notice(f'threadx linux {width}', f"build: ThreadX's CMake with {named}, GCC {gcc}: libthreadx.a "
                                     f"of {len(objects)} objects, and sample_threadx; "
                                     f"{said(*warnings(out))}")

    sample = find(build, 'sample_threadx')
    status, out = run(['timeout', str(SAMPLE_SECONDS), 'stdbuf', '-oL', sample],
                      timeout=SAMPLE_SECONDS + 30, show=False)
    report, reports = last_report(out)
    tail = out.splitlines()[-12:]
    print('\n'.join(tail), flush=True)
    if report:
        counted = '; '.join(f'thread {k} {v[0]} {v[1]}' for k, v in sorted(report.items()))
        above = sum(1 for v in report.values() if v[1] > 0)
        text = f'{reports} reports, the last: {counted}; {above} of 8 above 0'
    else:
        text = 'no report'
    notice(f'threadx linux {width}', f'sample_threadx for {SAMPLE_SECONDS} s: exit {status}; {text}')

    defines, dirs = library_flags(build)
    print(f'library definitions: {defines}\nlibrary include directories: {dirs}', flush=True)
    program = os.path.join(OUT, f'tx_status-{width}')
    status, out = run(['gcc', *flags, *WARN, '-pthread', *[f'-D{d}' for d in defines],
                       *[a for d in dirs for a in ('-isystem', d)], STATUS, lib, '-o', program])
    built = said(*warnings(out))
    if status != 0:
        raise RuntimeError(f'tx_status.c does not build: exit {status}')
    status, out = run([os.path.abspath(program)], timeout=STATUS_LIMIT)
    found = re.search(r'tx_status: (\d+) checks, (\d+) as expected', out)
    counts = f'{found.group(1)} checks, {found.group(2)} as expected' if found else 'no summary'
    differ = [l.split()[1:] for l in out.splitlines() if l.endswith(' DIFFERS')]
    if differ:
        counts += '; differing: ' + '; '.join(' '.join(d) for d in differ[:SHOWN])
    notice(f'threadx linux {width}', f'tx_status.c, GCC {gcc} with Canon-C\'s warnings and '
                                     f'ThreadX\'s headers as system headers: {built}; '
                                     f'exit {status}; {counts}')

    clang = version('clang')
    notice(f'threadx linux {width}', f'headers: tx_api.h alone with Canon-C\'s warnings, ThreadX\'s '
                                     f'directories with -I: GCC {gcc} '
                                     f'{headers("gcc", flags, defines, dirs, "gcc-" + width)}; '
                                     f'Clang {clang} '
                                     f'{headers("clang", flags, defines, dirs, "clang-" + width)}')


def float_abi(lib):
    """The members of lib whose attributes say Tag_ABI_VFP_args: VFP registers."""
    status, out = run(['arm-none-eabi-readelf', '-A', lib], show=False)
    if status != 0:
        raise RuntimeError(f'readelf -A: exit {status}')
    hard, member = set(), None
    for line in out.splitlines():
        found = re.match(r'File: .*\((.+)\)\s*$', line)
        if found:
            member = found.group(1)
        elif 'Tag_ABI_VFP_args: VFP registers' in line and member:
            hard.add(member)
    return hard


def cortex_m4():
    src = pin('cortex-m4')
    gcc = version('arm-none-eabi-gcc')
    dirs = defines = None
    for name, toolchain, named in (
            ('soft', os.path.join(src, 'cmake', 'cortex_m4.cmake'), 'cmake/cortex_m4.cmake'),
            ('hard', os.path.join(HERE, 'cortex-m4f.cmake'), 'cortex-m4f.cmake')):
        build = os.path.join(OUT, f'build-m4-{name}')
        out = cmake(src, build, toolchain, ['threadx'])
        lib = os.path.join(build, 'libthreadx.a')
        objects = members('arm-none-eabi-ar', lib)
        from_c = [m for m in objects if m.endswith('.c.o') or m.endswith('.c.obj')]
        hard = float_abi(lib)
        sizes = must(['arm-none-eabi-size', '-t', lib], 'size -t').splitlines()[-1].split()
        notice(f'threadx cortex-m4 {name}',
               f"build: ThreadX's CMake with {named}, arm-none-eabi-gcc {gcc}: libthreadx.a of "
               f"{len(objects)} objects, {len(from_c)} from C; Tag_ABI_VFP_args: VFP registers in "
               f"{len([m for m in from_c if m in hard])} of the C objects and "
               f"{len([m for m in objects if m in hard and m not in from_c])} of the "
               f"{len(objects) - len(from_c)} others; {said(*warnings(out))}; text {sizes[0]}, "
               f"data {sizes[1]}, bss {sizes[2]} bytes")
        defines, dirs = library_flags(build)
    notice('threadx cortex-m4 hard', f'headers: tx_api.h alone with Canon-C\'s warnings, ThreadX\'s '
                                     f'directories with -I: arm-none-eabi-gcc {gcc} '
                                     f'{headers("arm-none-eabi-gcc", HARD, defines, dirs, "m4")}')


def main(argv):
    if argv[:1] == ['named']:
        print(f'run={"true" if enabled() else "false"}')
        return 0
    if not (argv[:1] == ['linux'] and argv[1:] in (['x86_64'], ['i386'])) and argv != ['cortex-m4']:
        print(__doc__)
        return 2
    leg = ' '.join(argv)
    if not enabled():
        notice(f'threadx {leg}', 'not run: tools/probes/verify-320/steps does not say run')
        return 0
    os.makedirs(OUT, exist_ok=True)
    try:
        if argv[0] == 'linux':
            linux(argv[1])
        else:
            cortex_m4()
    except RuntimeError as e:
        print(f'::error title=threadx {leg}::{e}', flush=True)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
