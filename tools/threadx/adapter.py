#!/usr/bin/env python3
"""adapter.py -- integrations/threadx/canon_threadx.h built and tested
against ThreadX itself, at the pin (VERIFY-321).

    python3 tools/threadx/adapter.py linux x86_64|i386
    python3 tools/threadx/adapter.py cortex-m m0plus|m4|m4-basepri|m7|m33|m55
    python3 tools/threadx/adapter.py riscv rv32imac|rv32imafdc|rv64imac|rv64imafdc
    python3 tools/threadx/adapter.py cortex-r r5|r5f|r52|r52f
    python3 tools/threadx/adapter.py smp linux-x86_64|linux-i386|cortex-a9
    python tools/threadx/adapter.py windows x64|x86|smp-x64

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

"cortex-m CPU" is ThreadX's port for one of the Cortex-M cores Canon-C's
own tests run under QEMU (tools/cortexm/cortexm.py): the Cortex-M0 port
for m0plus, and the M4's, M7's, M33's and M55's (VERIFY-323, VERIFY-325).
It builds the library with Ubuntu's arm-none-eabi-gcc through the core's
toolchain file here, ThreadX's own for the port with the core's flags as
cortexm.py has them (cortex-m4f.cmake, cortex-m0plus.cmake, ...), then
adapter_test.c for the core, both ways, at Canon-C's warnings and -O2,
with CANON_LIFETIME_NO_ATOMICS as Canon-C's Cortex-M builds have it, and
links each as Canon-C's Cortex-M tests under QEMU are linked: its
startup.c, its cortexm.ld with the board's memory, newlib and its
semihosting library, rdimon; with cortex_m.c, what ThreadX's port takes
from an application, _tx_initialize_low_level and the tick's
SysTick_Handler, built for the board's clock. It runs each on the core's
QEMU board, as cortexm.py runs Canon-C's tests there, and fails as
"linux" does. For m4 it then builds the author's NUCLEO-F446RE's
programs (VERIFY-324): the same objects, linked for the board's memory
with cortex_m.c for its clock at reset, as nucleo.py gives them; each run
on QEMU's netduinoplus2, an STM32F405 with that memory at those
addresses, and failing the leg unless it exits 0 and prints what it
printed on mps2-an386. They are kept in
threadx_adapter_out/threadx-nucleo-f446re/, with what each printed and
SHA256SUMS: the artifact the job attaches, which nucleo.py runs on the
board. "m4-basepri" is m4 with the port built to mask interrupts by
priority, BASEPRI, not all of them by PRIMASK (TX_PORT_USE_BASEPRI,
cortex-m4f-basepri.cmake), and without the board's programs (VERIFY-327).

"riscv CORE" is ThreadX's port for 32-bit or 64-bit RISC-V, each without
an FPU and with one, whose registers the port's frames then hold too
(VERIFY-326): rv32imac and rv64imac, the cores of Canon-C's own tests on
QEMU's virt machine (tools/riscv/riscv.py), and rv32imafdc and rv64imafdc,
those ThreadX's toolchain files build, rv32gc and rv64gc. It builds the
library with Ubuntu's riscv64-unknown-elf-gcc and picolibc's headers
through the core's toolchain file here (riscv32imac.cmake, ...), then the
test for the core, both ways, as "cortex-m" does, and links each as
riscv.py links Canon-C's tests: picolibc's semihosting start file and
library, and its linker script, its memory in the virt machine's RAM; with
riscv_virt.c and riscv_trap.S, what ThreadX's ports take from an
application, _tx_initialize_low_level and the trap entry the tick comes
by. It runs each on the virt machine, by tools/riscv/qemu.sh, and fails as
"linux" does.

"cortex-r CORE" is ThreadX's port for the Cortex-R5 or the Cortex-R52, each
without the FPU and with it, whose registers the port then keeps for each
thread (VERIFY-341): the two cores of Canon-C's own tests in tools/cortexr/.
It builds the library, Arm code, with Ubuntu's arm-none-eabi-gcc and
picolibc's headers through the core's toolchain file here (cortex-r5.cmake,
...), then the test for the core, both ways, Thumb code as cortexr.py has
Canon-C's tests, and links each as cortexr.py links them: picolibc's
semihosting start file and library, and its linker script, the vectors at
address 0; with cortex_r.c and cortex_r_irq.S, what ThreadX's ports take
from an application. QEMU's empty machine, which runs those tests, has no
timer and no interrupt controller: this runs each on its versatilepb board,
which has both and takes either core, and fails as "linux" does.

"smp PORT" is ThreadX built for several cores, by its CMake files' own
option THREADX_SMP, four in each of its ports here (VERIFY-343): its Linux
port, at both widths, as "linux" does it, whose cores are threads of Linux;
and its Cortex-A9 port, Arm code, soft float, built through
cortex-a9-smp.cmake as "cortex-r" builds its ports, run on QEMU's
vexpress-a9, a board with four Cortex-A9 cores, each run by a thread of the
host's. Its programs are linked as "cortex-r" links them, in the board's
memory and started by cortex_a9_cores.S, with it and cortex_a9.c: what the
port takes from an application. Besides the test, whose threads are then all
kept to core 0, each leg builds smp_test.c, a thread on each core, the same
ways, and runs it.

"windows PORT" is ThreadX's port for Windows, on Windows, as "linux" is its
port for Linux (VERIFY-345): at x64 with ThreadX's cmake/win64.cmake, at x86
with its cmake/win32.cmake, and at x64 for several cores, as "smp" has them.
It is built by Visual C++, whose own vcvarsall.bat sets it up here, and
Ninja, as ThreadX's scripts for Windows build it; and so is the test, both
ways, at the options of Canon-C's own tests there, /W4 /WX and what
CMakeLists.txt leaves out of them, with ThreadX's directories as external
ones (/external:W0): tx_port.h includes windows.h. The C library is the one
ThreadX's own build is for, /MDd, since CMake builds for Debug with Visual C++
where no build type is named; with cl's own, /MT, a program had two of them at
x64, and did not link at x86 (VERIFY-345's close). The linker's warnings are
errors too, then. What a program prints is compared with "\r\n" read as
"\n". The first thing to go wrong does not end this leg: a program that warns
is built once more without /WX and run, the rest is run too, and the leg fails
at its end.

Each leg also builds the test as C++17, both ways: the same file, as a C++
program's own would include canon_threadx.h, by the C++ compiler of the
leg's GCC at the same warnings, without exceptions and RTTI and with
ThreadX's directories as system ones, linked by the C one, so that the hook
must have its C name, and run; "linux" compiles it with clang++ too. On
"windows" that is /std:c++17, by the one compiler for both. A leg fails as
for the C build (VERIFY-336).

Each leg builds the guide's examples too, docs/threadx/examples/*.c, as
the test is built, with contracts on, runs each, and compares what it
prints with its .out file beside it: a leg fails if one differs or does
not exit 0. "cortex-m", "riscv" and "cortex-r" post the size of each
program too, as arm-none-eabi-size and riscv64-unknown-elf-size give it.

Each leg then builds outside_test.c, with contracts on, at each of its
five places a check can fail, and runs it (VERIFY-327): in a thread it must
exit 0, the rest of the program having run on; before tx_kernel_enter(), in
tx_application_define(), in an interrupt and in a timer's function it must
stop there, and is stopped here 2 seconds after its last line. A leg fails
if one prints anything but what outside_text() gives, or ends otherwise. On
"smp" what stops is every core that calls ThreadX: a thread that does, on a
core of its own, must stop with the tick and the timer, and one that does
not must run on. On the Cortex-A9 a control has the handler leave ThreadX's
lock out, in a timer's function: the first must then run on too. On
"windows", for one core, the program whose check fails before
tx_kernel_enter() may also end by an access violation, in Windows' critical
section, which the port has not made yet: the notice says which it did. The
program's part of the tick's interrupt, which every other leg has the linker
put in by --wrap, takes ThreadX's name there, and ThreadX's own function is
compiled once more under another (VERIFY-346).

Each leg then compiles the test once more, ThreadX's error checking turned
off by TX_DISABLE_ERROR_CHECKING, which canon_threadx.h must refuse, and has
the static analyzers read the header against the port's own headers, by
analysis.py: MISRA C:2012 by Cppcheck's addon on every leg, and on "linux"
GCC's -fanalyzer, clang --analyze, and clang-tidy with .clang-tidy's checks
and CERT C's (VERIFY-332); on "windows" it is Visual C++'s /analyze in their
place. A leg fails if the test compiles so, or if an analyzer finds anything
in the header.

Each leg posts its results as notices.
"""
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'cortexm'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'cortexr'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'riscv'))
sys.path.insert(0, HERE)
import analysis  # noqa: E402
import threadx  # noqa: E402
import cortexm  # noqa: E402
import cortexr  # noqa: E402
import nucleo  # noqa: E402
import riscv   # noqa: E402

OUT = 'threadx_adapter_out'
TEST = os.path.join(HERE, 'adapter_test.c')
OUTSIDE_TEST = os.path.join(HERE, 'outside_test.c')
SMP_TEST = os.path.join(HERE, 'smp_test.c')
WARN = ['-std=c99', '-Wall', '-Wextra', '-Wpedantic', '-Werror', '-O2']
# As C++17. ThreadX's services take an object's name as a CHAR*, to which C++
# converts no string literal; TX_ENABLE_CONST_NAMES, ThreadX's own option for
# an application, makes it a const CHAR*, which changes no layout and no code.
# -nostdinc++: the test includes C's headers alone, and no leg has the C++
# library's for its target.
CXX = ['-x', 'c++', '-std=c++17', *WARN[1:], '-DTX_ENABLE_CONST_NAMES', '-fno-exceptions',
       '-fno-rtti', '-nostdinc++']
CANON = ['-I', ROOT, '-I', os.path.join(ROOT, 'integrations', 'threadx')]
MODES = (('contracts on', []), ('CANON_NO_REQUIRE', ['-DCANON_NO_REQUIRE']))
SHOWN = 10      # the notices of a step that GitHub shows
posted = 0
CHECKING_OFF = '-DTX_DISABLE_ERROR_CHECKING'
REFUSED = 'TX_DISABLE_ERROR_CHECKING must not be defined'     # canon_threadx.h's #error
LIBRARY_SOURCE = 'common/src/tx_initialize_high_level.c'
RUN_LIMIT = 120      # seconds a run of the test, or of an example
WATCH_LIMIT = 30     # seconds outside_test.c has for its lines
WATCHED = 2          # seconds more it is watched after them, 200 ticks
EXAMPLES = os.path.join(ROOT, 'docs', 'threadx', 'examples')
LOW_LEVEL = os.path.join(HERE, 'cortex_m.c')
STARTUP = os.path.join(cortexm.HERE, 'startup.c')
LINKER = os.path.join(cortexm.HERE, 'cortexm.ld')
NEWLIB = ['--specs=rdimon.specs', '-nostartfiles', '-T', LINKER]
# The cores of Canon-C's tests under QEMU (cortexm.CPUS, by the name before
# any "-"): ThreadX's port for each, the toolchain file here that builds it,
# and the processor's clock on the core's QEMU board, which SysTick counts
# (VERIFY-325: 200 ticks took 2.0 s on each board, measured with stand-ins
# for ThreadX).
CORES = {
    'm0plus': ('Cortex-M0', 'cortex-m0plus.cmake', 16000000),
    'm4': ('Cortex-M4', 'cortex-m4f.cmake', 25000000),
    'm4-basepri': ('Cortex-M4', 'cortex-m4f-basepri.cmake', 25000000),
    'm7': ('Cortex-M7', 'cortex-m7f.cmake', 25000000),
    'm33': ('Cortex-M33', 'cortex-m33f.cmake', 20000000),
    'm55': ('Cortex-M55', 'cortex-m55f.cmake', 32000000),
}
# ThreadX's RISC-V ports on QEMU's virt machine: for each core, the port,
# the toolchain file here that builds it, the core of riscv.CORES whose
# QEMU and definitions it takes, how its floating point is built, and its
# flags. Those without an FPU are riscv.CORES' own with Zicsr named, which
# the 64-bit port's tx_port.h requires (VERIFY-326).
RISCV = {
    'rv32imac': ('RISC-V 32', 'riscv32imac.cmake', 'rv32', 'soft float',
                 '-march=rv32imac_zicsr -mabi=ilp32'),
    'rv32imafdc': ('RISC-V 32', 'riscv32imafdc.cmake', 'rv32', 'hard float',
                   '-march=rv32imafdc -mabi=ilp32d'),
    'rv64imac': ('RISC-V 64', 'riscv64imac.cmake', 'rv64', 'soft float',
                 '-march=rv64imac_zicsr -mabi=lp64 -mcmodel=medany'),
    'rv64imafdc': ('RISC-V 64', 'riscv64imafdc.cmake', 'rv64', 'hard float',
                   '-march=rv64imafdc -mabi=lp64d -mcmodel=medany'),
}
VIRT = ('riscv_virt.c', 'riscv_trap.S')
# ThreadX's Cortex-R ports on QEMU's versatilepb board: for each core, the
# port, the toolchain file here that builds it, QEMU's name of the core, how
# its floating point is built, and its flags. The FPU's are the port's, which
# keeps 16 double registers: cortexr.py's for the R52 use 32 (VERIFY-341).
CORTEX_R = {
    'r5': ('Cortex-R5', 'cortex-r5.cmake', 'cortex-r5', 'soft float',
           '-mcpu=cortex-r5 -mthumb -mfloat-abi=soft'),
    'r5f': ('Cortex-R5', 'cortex-r5f.cmake', 'cortex-r5f', 'hard float',
            '-mcpu=cortex-r5 -mthumb -mfpu=vfpv3-d16 -mfloat-abi=hard'),
    'r52': ('Cortex-R52', 'cortex-r52.cmake', 'cortex-r52', 'soft float',
            '-mcpu=cortex-r52 -mthumb -mfloat-abi=soft'),
    'r52f': ('Cortex-R52', 'cortex-r52f.cmake', 'cortex-r52', 'hard float',
             '-mcpu=cortex-r52 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard'),
}
VERSATILE = ('cortex_r.c', 'cortex_r_irq.S')
VERSATILE_QEMU = ['qemu-system-arm', '-M', 'versatilepb', '-m', '64M', '-nographic', '-monitor',
                  'none', '-serial', 'none', '-audio', 'none', '-semihosting-config',
                  'enable=on,target=native', '-cpu']
VFP_WRAP = '-Wl,--wrap=_tx_thread_shell_entry'      # cortex_r.c's, with an FPU
# ThreadX for several cores (VERIFY-343): its Linux port at each width, and
# its Cortex-A9 port on QEMU's vexpress-a9, whose RAM is at 0x60000000, and
# whose four cores all start at the program's entry point. thread=multi: each
# in a thread of its own, QEMU's default for them on an x86_64 host.
SMP = ('linux-x86_64', 'linux-i386', 'cortex-a9')
# ThreadX's Windows ports (VERIFY-345): for each leg, what vcvarsall.bat is
# asked for, a compiler that runs at x64 and what it builds for; ThreadX's
# toolchain file; its directory of the port; and whether it is for several
# cores.
WINDOWS = {
    'x64': ('x64', 'win64.cmake', 'ports/win64/vs_2022', False),
    'x86': ('x64_x86', 'win32.cmake', 'ports/win32/vs_2019', False),
    'smp-x64': ('x64', 'win64.cmake', 'ports_smp/win64/vs_2022', True),
}
# Visual C++'s options for Canon-C's own tests, CMakeLists.txt's, and those
# of its tests as C++ (21 · C++).
CL = ['/nologo', '/W4', '/WX', '/wd4127', '/wd4996', '/wd4146', '/wd4308', '/O2']
LENIENT = [o for o in CL if o != '/WX']
CL_CXX = ['/TP', '/std:c++17', '/EHsc', '/wd4611', '/wd4551', '/wd4505',
          '/DTX_ENABLE_CONST_NAMES']
CL_SAYS = re.compile(r' ?: (?:warning|error|fatal error) (?:C|LNK)\d{4}: ')
REAL_TICK = '/D_tx_timer_interrupt=__real__tx_timer_interrupt'      # --wrap's name for it
ACCESS_VIOLATION = 0xC0000005       # a program's exit status, as Windows gives it
A9_FLAGS = ['-mcpu=cortex-a9', '-mthumb', '-mfloat-abi=soft']
A9 = ('cortex_a9.c', 'cortex_a9_cores.S')
A9_LINK = ['--oslib=semihost', '--crt0=semihost', '-Wl,-e,cores_start',
           '-Wl,--defsym=__flash=0x60000000', '-Wl,--defsym=__flash_size=0x1000000',
           '-Wl,--defsym=__ram=0x61000000', '-Wl,--defsym=__ram_size=0x1000000',
           '-Wl,--defsym=__stack_size=0x40000']
A9_QEMU = ['qemu-system-arm', '-M', 'vexpress-a9', '-smp', '4', '-accel', 'tcg,thread=multi',
           '-m', '128M', '-nographic', '-monitor', 'none', '-serial', 'none', '-audio', 'none',
           '-nic', 'none', '-semihosting-config', 'enable=on,target=native', '-kernel']
# The places outside_test.c's check fails: WHERE, as the program says it,
# whether its witnesses run before it, and what its hook is told.
OWN = 'fail: outside_test: a check that fails'
WAIT = 'canon_threadx_error: TX_WAIT_ERROR'
OUTSIDE = (
    ('IN_THREAD', 'in a thread', True, OWN),
    ('BEFORE_KERNEL', 'before tx_kernel_enter()', False, OWN),
    ('AT_START_UP', 'in tx_application_define()', False, WAIT),
    ('IN_INTERRUPT', 'in an interrupt', True, WAIT),
    ('IN_TIMER', "in a timer's function", True, WAIT),
)
WITNESSES = "a thread, a timer's function and an interrupt run"
WRAP = '-Wl,--wrap=_tx_timer_interrupt'     # outside_test.c's tick
# On several cores: the control, the handler without ThreadX's lock where a
# timer's function fails, on core 3, and who else runs on then.
CONTROL = ('IN_TIMER', ['-DWITHOUT_LOCK'], {'after: a thread that calls ThreadX runs on',
                                            'after: an interrupt runs on',
                                            'after: a thread runs on'})


def examples():
    return sorted(f for f in os.listdir(EXAMPLES) if f.endswith('.c'))


def notice(title, text):
    """GitHub shows the first ten notices of a step and drops the rest
    without a word, as it did one of m4's (VERIFY-332, A6): an eleventh
    fails the leg."""
    global posted
    posted += 1
    text = text.replace('%', '%25').replace('\r', '%0D').replace('\n', '%0A')
    print(f'::notice title={title}::{text}', flush=True)
    if posted > SHOWN:
        raise RuntimeError(f'notice {posted} of this step, of which GitHub shows {SHOWN}')


def run(cmd, timeout=None, show=True):
    """(exit status, output), the status None if the time limit stopped it."""
    print('$ ' + ' '.join(shlex.quote(c) for c in cmd), flush=True)
    try:
        proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              timeout=timeout)
        status, out = proc.returncode, proc.stdout
    except subprocess.TimeoutExpired as e:
        status, out = None, e.output or b''
    out = out.decode(errors='replace').replace('\r\n', '\n')
    if show:
        print(out, end='' if out.endswith('\n') or not out else '\n', flush=True)
    return status, out


def watch(cmd, lines):
    """cmd run until it has printed as much as lines, and WATCHED seconds
    more, then stopped if it runs still: (its exit status, None if it was
    stopped, and what it printed)."""
    print('$ ' + ' '.join(shlex.quote(c) for c in cmd), flush=True)
    proc = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT)
    out = bytearray()

    def read():
        for piece in iter(lambda: os.read(proc.stdout.fileno(), 4096), b''):
            out.extend(piece)

    reader = threading.Thread(target=read, daemon=True)
    reader.start()
    end, printed = time.monotonic() + WATCH_LIMIT, False
    while proc.poll() is None and time.monotonic() < end:
        if not printed and len(out) >= len(lines.encode()):
            end, printed = time.monotonic() + WATCHED, True
        time.sleep(0.05)
    status = proc.poll()
    if status is None:
        proc.kill()
        proc.wait()
    reader.join(10)
    text = out.decode(errors='replace').replace('\r\n', '\n')
    print(text, end='' if text.endswith('\n') or not text else '\n', flush=True)
    return status, text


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
    return len([l for l in text.splitlines()
                if ': warning: ' in l or ': error: ' in l or CL_SAYS.search(l)])


def cl_flags(command):
    """The definitions and include directories of a compile's command line of
    Visual C++'s, the directories as external ones, whose headers it gives no
    warning of; and the C library it is for, if it names one."""
    args = [a.replace('"', '') for a in re.findall(r'(?:[^\s"]|"[^"]*")+', command)]
    runtime = [a for a in args if re.fullmatch(r'[-/]M[DT]d?', a)]
    defines, dirs = [], []
    for i, a in enumerate(args):
        found = re.fullmatch(r'[-/](D|I|external:I)(.*)', a)
        if found:
            (defines if found.group(1) == 'D' else dirs).append(found.group(2) or args[i + 1])
    return [f'/D{d}' for d in defines] + [f'/external:I{d}' for d in dirs] \
        + ['/external:W0'] + runtime[-1:]


def build_threadx(leg, toolchain, smp=False, cl=False):
    """ThreadX's library, built by its CMake files with toolchain, smp for
    several cores, cl by Visual C++: the archive, and its definitions and
    include directories as the library's own compile of LIBRARY_SOURCE has
    them."""
    source = LIBRARY_SOURCE.replace('common/', 'common_smp/') if smp else LIBRARY_SOURCE
    src = os.path.join(OUT, 'threadx')
    commit, digest, files = threadx.fetch(src)
    build = os.path.join(OUT, f'build-{leg}')
    must(['cmake', '-S', src, '-B', build,
          *(['-G', 'Ninja', '-DCMAKE_C_COMPILER=cl'] if cl else []),
          f"-DCMAKE_TOOLCHAIN_FILE={os.path.abspath(toolchain).replace(os.sep, '/')}",
          '-DCMAKE_EXPORT_COMPILE_COMMANDS=ON', *(['-DTHREADX_SMP=ON'] if smp else [])],
         'CMake does not configure ThreadX')
    must(['cmake', '--build', build, '--target', 'threadx'], 'CMake does not build ThreadX')
    with open(os.path.join(build, 'compile_commands.json')) as f:
        entries = json.load(f)
    for entry in entries:
        if entry['file'].replace('\\', '/').endswith('/' + source):
            break
    else:
        raise RuntimeError(f'{source} not in compile_commands.json')
    if cl:
        return os.path.join(build, 'threadx.lib'), cl_flags(entry['command']), \
            (commit, digest, files)
    args = entry.get('arguments') or shlex.split(entry['command'])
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


def outside_text(where, place, before, hook, unmade, smp):
    """What outside_test.c prints: unmade, before tx_kernel_enter(), the
    handler stops at the port's lock, which is not made yet; on several cores
    it takes ThreadX's, and the thread that does not call ThreadX runs on,
    if there is one yet."""
    lines = [f'outside_test: a check that fails {place}']
    if before:
        lines.append(f'before: {WITNESSES}')
    lines.append(f'hook: {hook}')
    if where == 'IN_THREAD':
        lines += ['handler: suspends the thread victim', f'after: {WITNESSES} on']
    elif not (unmade and where == 'BEFORE_KERNEL'):
        lines.append('handler: interrupts off')
        if smp:
            lines.append("handler: ThreadX's lock held")
            if before:
                lines.append('after: a thread runs on')
    return '\n'.join(lines) + '\n'


def without_lock(build):
    """The control: outside_test.c with the handler leaving ThreadX's lock
    out, run as the others are: whether every core that calls ThreadX was
    seen to run on, which is what the lock is there to stop."""
    where, extra, runs_on = CONTROL
    cmd, why = build(where, 'without-lock', extra)
    if why:
        raise RuntimeError(f'outside_test.c ({where}, without the lock) does not build: {why}')
    place, before, hook = next(p[1:] for p in OUTSIDE if p[0] == where)
    lines = outside_text(where, place, before, hook, False, False) \
        + "handler: ThreadX's lock left out\n"
    status, out = watch(cmd, lines + ''.join(line + '\n' for line in runs_on))
    return status is None and out.startswith(lines) \
        and sorted(out[len(lines):].splitlines()) == sorted(runs_on)


def outside(title, how, build, hosted=False, unmade=False, smp=False, early=()):
    """outside_test.c at its five places, each program built by build(WHERE,
    its name, further options), which returns the command that runs it, and
    None or what stopped the build; run, and posted under title, how saying
    the build. hosted: on Linux or Windows, whose one lock stands for every
    interrupt, and stops the other cores without ThreadX's. unmade: that lock
    is not made before tx_kernel_enter(). smp: on several cores. early: the
    exit statuses a program that fails before tx_kernel_enter() may also end
    by."""
    differ, ended_early = [], ''
    for where, place, before, hook in OUTSIDE:
        cmd, why = build(where, where.lower().replace('_', '-'), [])
        if why:
            raise RuntimeError(f'outside_test.c ({where}) does not build: {why}')
        lines = outside_text(where, place, before, hook, unmade, smp)
        status, out = watch(cmd, lines)
        ends = (0,) if where == 'IN_THREAD' else (None,)
        if where == 'BEFORE_KERNEL' and early:
            ends += early
            ended_early = f'; the one that fails {place} ' \
                + ('waits for good' if status is None else f'ends, exit {status:#x}')
        if out != lines or status not in ends:
            differ.append(place)
            ended = 'still ran' if status is None else f'exit {status}'
            print(f'outside_test ({where}): {ended}; expected:\n{lines}', flush=True)
    stops = "stops everything, nothing printed"
    if smp:
        stops = "has the handler hold ThreadX's lock: a thread on another core that calls " \
                "ThreadX stops, as do the tick and the timer, and one that does not runs on, " \
                "nothing else printed"
    control = without_lock(build) if smp and not hosted else None
    notice(title, f'outside_test.c, {how}: a check that fails in a thread suspends that thread, '
                  f'and {WITNESSES} on; one that fails '
                  + ', '.join(p[1] for p in OUTSIDE[1:-1]) + f' or {OUTSIDE[-1][1]} {stops} '
                  f'in the {WATCHED} s after: '
                  f'{len(OUTSIDE) - len(differ)} of {len(OUTSIDE)} as expected'
                  + (f'; differing: {"; ".join(differ)}' if differ else '') + ended_early
                  + ('' if control is None else '; the control, without the lock: all run on'
                     if control else '; the control, without the lock, is not as expected'))
    if differ:
        raise RuntimeError(f'outside_test.c is not as expected: {"; ".join(differ)}')
    if control is False:
        raise RuntimeError("outside_test.c without ThreadX's lock is not as expected")


def printed_out(name, status, out):
    """Whether an example exits 0 and prints the text of its .out file."""
    with open(os.path.join(EXAMPLES, name[:-2] + '.out')) as f:
        expected = f.read()
    if status != 0 or out != expected:
        print(f'{name}: exit {status}; expected:\n{expected}', flush=True)
        return False
    return True


def refused(title, compilers, flags):
    """adapter_test.c with ThreadX's error checking turned off, which
    canon_threadx.h must refuse with its own #error (VERIFY-332);
    compilers, [(name, command)]."""
    said = []
    for name, cc in compilers:
        status, out = run([*cc, *WARN, CHECKING_OFF, *CANON, *flags, '-c', TEST, '-o', os.devnull])
        if status == 0 or not any(': error: ' in l and REFUSED in l for l in out.splitlines()):
            raise RuntimeError(f'{name} does not stop at canon_threadx.h with {CHECKING_OFF}: '
                               f'exit {status}')
        said.append(f'{name}, {diagnostics(out)} diagnostic(s)')
    notice(title, f"adapter_test.c with ThreadX's error checking turned off, {CHECKING_OFF[2:]}: "
                  f"refused by canon_threadx.h's #error: {'; '.join(said)}")


def as_system(flags):
    """ThreadX's flags with its directories as system ones: what a C++
    compiler finds in its headers is not this repository's, nor is what a C
    one does in those for several cores, where the Linux port names a type
    twice, as C11 allows and C99 does not."""
    return ['-isystem' if f == '-I' else f for f in flags]


def judged(what, status, out):
    """The end of a run of adapter_test, for a notice, and what is wrong
    with it, or None."""
    found, differ, counted = counts(out)
    said = f'exit {status}; {counted}' + (f'; differing: {"; ".join(differ[:8])}' if differ else '')
    right = status == 0 and found and found.group(1) == found.group(2)
    return said, None if right else f'{what}: exit {status}, {counted}'


def analyzed(title, results):
    """What analysis.py found, posted, and the leg failed if it must be."""
    said, fails = results
    notice(title, said)
    if fails:
        raise RuntimeError(fails)


def linux(width, smp=False):
    if width == 'x86_64':
        toolchain, named, m32 = os.path.join(OUT, 'threadx', 'cmake', 'linux.cmake'), \
            'cmake/linux.cmake', []
    else:
        toolchain, named, m32 = os.path.join(HERE, 'linux-i386.cmake'), 'linux-i386.cmake', ['-m32']
    title = f'threadx adapter {"smp linux-" if smp else "linux "}{width}'
    leg = f'smp-{width}' if smp else width
    tests = (TEST, SMP_TEST) if smp else (TEST,)
    lib, given, (commit, digest, files) = build_threadx(f'linux-{leg}', toolchain, smp)
    flags = as_system(given) if smp else given
    gcc, clang = version('gcc'), version('clang')
    notice(title,
           f"ThreadX at {commit[:12]}, its {files} files as pinned, built by its CMake with "
           f"{named}{' for several cores, THREADX_SMP' if smp else ''}")
    for mode, defines in MODES:
        tag = 'norequire' if defines else 'contracts'
        ran, wrongs, compiled = [], [], []
        for test in tests:
            source = os.path.basename(test)
            name = source[:-2]
            program = os.path.join(OUT, f'{name}-{leg}-{tag}')
            status, out = run(['gcc', *m32, *WARN, *defines, *CANON, *flags, test, lib, '-pthread',
                               '-o', program])
            if status != 0:
                raise RuntimeError(f'{source} ({mode}) does not build with GCC {gcc}: '
                                   f'{diagnostics(out)} diagnostic(s)')
            said, wrong = judged(f'{name} ({mode}) at {width}',
                                 *run([os.path.abspath(program)], timeout=RUN_LIMIT))
            cxx = [*m32, *CXX, *defines, *CANON, *as_system(flags), '-c', test, '-o']
            status, out = run(['g++', *cxx, program + '.cxx.o'])
            if status == 0:
                status, out = run(['gcc', *m32, program + '.cxx.o', lib, '-pthread', '-o',
                                   program + '-cxx'])
            if status != 0:
                raise RuntimeError(f'{source} ({mode}) does not build as C++17 with g++ {gcc}: '
                                   f'{diagnostics(out)} diagnostic(s)')
            said_cxx, wrong_cxx = judged(
                f'{name} ({mode}) as C++17 at {width}',
                *run([os.path.abspath(program + '-cxx')], timeout=RUN_LIMIT))
            ran.append(f'built; {said}; as C++17: built; {said_cxx}')
            wrongs += [w for w in (wrong, wrong_cxx) if w]
            compiled.append((source, program, cxx))
        notice(title,
               f'adapter_test.c ({mode}), GCC {gcc} at -std=c99 -Wall -Wextra -Wpedantic -Werror '
               f'-O2: ' + '; smp_test.c, the same way: '.join(ran))
        if wrongs:
            raise RuntimeError('; '.join(wrongs))
        clangs = []
        for (source, program, cxx), test in zip(compiled, tests):
            status, out = run(['clang', *m32, *WARN, *defines, *CANON, *flags, '-c', test, '-o',
                               program + '.clang.o'])
            if status == 0:
                status, out = run(['clang++', *cxx, program + '.clang.cxx.o'])
            clangs.append((source, status, diagnostics(out)))
        bad = [c for c in clangs if c[1] != 0]
        notice(title,
               f'{" and ".join(c[0] for c in clangs)} ({mode}), Clang {clang} at the same '
               f'warnings: ' + ('; '.join(f'{c}: exit {st}, {n} diagnostic(s)' for c, st, n in bad)
                                or 'compiled, as C++17 too'))
        if bad:
            raise RuntimeError(f'{bad[0][0]} ({mode}) does not compile with Clang {clang}')
    names = examples()
    printed = []
    for name in names:
        program = os.path.join(OUT, f'example-{leg}-{name[:-2]}')
        status, out = run(['gcc', *m32, *WARN, *CANON, *flags, os.path.join(EXAMPLES, name), lib,
                           '-pthread', '-o', program])
        if status != 0:
            raise RuntimeError(f'{name} does not build with GCC {gcc}: {diagnostics(out)} '
                               f'diagnostic(s)')
        if printed_out(name, *run([os.path.abspath(program)], timeout=RUN_LIMIT)):
            printed.append(name)
    notice(title,
           f'examples ({", ".join(names)}), GCC {gcc} at the same warnings, built and run: '
           f'{len(printed)} of {len(names)} exit 0 and print their .out')
    if len(printed) != len(names):
        raise RuntimeError(f'an example does not print its .out at {width}')

    def build(where, name, extra):
        program = os.path.join(OUT, f'outside_test-{leg}-{name}')
        status, out = run(['gcc', *m32, *WARN, f'-DWHERE={where}', *extra, *CANON, *flags,
                           OUTSIDE_TEST, lib, '-pthread', WRAP, '-o', program])
        return [os.path.abspath(program)], \
            None if status == 0 else f'exit {status}, {diagnostics(out)} diagnostic(s)'

    outside(title, f'GCC {gcc} at the same warnings, built and run', build, hosted=True,
            unmade=True, smp=smp)
    refused(title, ((f'GCC {gcc}', ['gcc', *m32]), (f'Clang {clang}', ['clang', *m32])), flags)
    analyzed(title, analysis.misra('gcc', [*m32, *CANON, *given], f'GCC {gcc}',
                                   os.path.join(OUT, 'planted')))
    analyzed(title, analysis.others([(test, defines) for test in tests for _, defines in MODES]
                                    + [(OUTSIDE_TEST, [f'-DWHERE={w[0]}']) for w in OUTSIDE]
                                    + [(os.path.join(EXAMPLES, name), []) for name in names],
                                    [*m32, *CANON, *flags]))


def visual_c(asked):
    """Visual C++ set up for this process and those it starts, as the newest
    installation's own vcvarsall.bat does it for asked; its name."""
    programs = os.environ.get('ProgramFiles(x86)', r'C:\Program Files (x86)')
    where = must([os.path.join(programs, 'Microsoft Visual Studio', 'Installer', 'vswhere.exe'),
                  '-latest', '-products', '*', '-requires',
                  'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property',
                  'installationPath'], 'vswhere.exe').strip()
    script = os.path.join(where, 'VC', 'Auxiliary', 'Build', 'vcvarsall.bat')
    proc = subprocess.run(f'cmd /d /s /c ""{script}" {asked} && set"', stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT)
    lines = proc.stdout.decode(errors='replace').splitlines()
    if proc.returncode != 0:
        print('\n'.join(lines), flush=True)
        raise RuntimeError(f'{script} {asked}: exit {proc.returncode}')
    for name, equals, value in (line.partition('=') for line in lines):
        if name and equals:
            os.environ[name] = value
    found = re.search(r'Version (\S+) for (\w+)', run(['cl'])[1])
    if not found:
        raise RuntimeError(f'{script} {asked} gives no cl')
    return f'Visual C++ {found.group(1)} for {found.group(2)}'


def windows(port):
    asked, toolchain, directory, smp = WINDOWS[port]
    title = f'threadx adapter windows {port}'
    tests = (TEST, SMP_TEST) if smp else (TEST,)
    compiler = visual_c(asked)
    lib, flags, (commit, digest, files) = build_threadx(
        f'windows-{port}', os.path.join(OUT, 'threadx', 'cmake', toolchain), smp, cl=True)
    notice(title, f"ThreadX at {commit[:12]}, its {files} files as pinned, built by its CMake with "
                  f"cmake/{toolchain}{' for several cores, THREADX_SMP,' if smp else ''} and "
                  f"{compiler}")
    wrong = []

    def built(source, options, name):
        """The command that runs the program, None if there is none, and how its
        build came out: a warning is wrong, and it is built without /WX
        then, for what it does."""
        program = os.path.abspath(os.path.join(OUT, f'{name}-{port}'))
        for lenient in False, True:
            status, out = run(['cl', *(LENIENT if lenient else CL), *options, *CANON, *flags,
                               source, f'/Fo{program}.obj', f'/Fe{program}.exe', '/link',
                               *([] if lenient else ['/WX']), lib])
            if status == 0:
                return [program + '.exe'], \
                    'warned of, and built without /WX' if lenient else 'built'
            if not lenient:
                wrong.append(f'{name} does not build at {port}: exit {status}, '
                             f'{diagnostics(out)} diagnostic(s)')
        return None, 'not built'

    def tested(source, defines, tag, language):
        """A test built and run, in words; what is wrong goes to wrong."""
        name = f'{os.path.basename(source)[:-2]}-{tag}'
        cmd, how = built(source, [*language, *defines], name)
        if cmd is None:
            return how
        said, differs = judged(f'{name} at {port}', *run(cmd, timeout=RUN_LIMIT))
        if differs:
            wrong.append(differs)
        return f'{how}; {said}'

    for mode, defines in MODES:
        tag = 'norequire' if defines else 'contracts'
        ran = [f"{tested(test, defines, tag, [])}; as C++17: "
               f"{tested(test, defines, tag + '-cxx', CL_CXX)}" for test in tests]
        notice(title, f'adapter_test.c ({mode}), {compiler} at /W4 /WX /O2: '
                      + '; smp_test.c, the same way: '.join(ran))
    names = examples()
    printed = 0
    for name in names:
        cmd, how = built(os.path.join(EXAMPLES, name), [], f'example-{name[:-2]}')
        if cmd is None:
            print(f'{name}: {how}', flush=True)
        else:
            printed += printed_out(name, *run(cmd, timeout=RUN_LIMIT))
    notice(title, f"examples ({', '.join(names)}), {compiler} at the same options, built and run: "
                  f"{printed} of {len(names)} exit 0 and print their .out")
    if printed != len(names):
        wrong.append(f'an example does not print its .out at {port}')

    tick = os.path.abspath(os.path.join(OUT, f'tick-{port}.obj'))

    def outside_built(where, name, extra):
        cmd, how = built(OUTSIDE_TEST, [f'/DWHERE={where}', *extra, tick], f'outside_test-{name}')
        return cmd, how if cmd is None else None

    try:                # for several cores the port's lock needs no making
        must(['cl', '/nologo', REAL_TICK, *flags, '/c',
              os.path.join(OUT, 'threadx', *directory.split('/'), 'src', 'tx_timer_interrupt.c'),
              f'/Fo{tick}'], "ThreadX's tx_timer_interrupt.c does not compile under another name")
        outside(title, f'{compiler} at the same options, built and run', outside_built, hosted=True,
                unmade=not smp, smp=smp, early=() if smp else (ACCESS_VIOLATION,))
    except RuntimeError as e:
        wrong.append(str(e))
    status, out = run(['cl', *CL, CHECKING_OFF, *CANON, *flags, '/c', TEST,
                       f"/Fo{os.path.join(OUT, 'refused.obj')}"])
    stopped = status != 0 and re.search('error C1189: .*' + re.escape(REFUSED), out)
    notice(title, f"adapter_test.c with ThreadX's error checking turned off, {CHECKING_OFF[2:]}: "
                  + (f"refused by canon_threadx.h's #error: {compiler}, {diagnostics(out)} "
                     f"diagnostic(s)" if stopped else f'not refused: exit {status}'))
    if not stopped:
        wrong.append(f'{compiler} does not stop at canon_threadx.h with {CHECKING_OFF}')
    try:
        analyzed(title, analysis.visual_c(
            [(test, defines) for test in tests for _, defines in MODES]
            + [(OUTSIDE_TEST, [f'/DWHERE={w[0]}']) for w in OUTSIDE]
            + [(os.path.join(EXAMPLES, name), []) for name in names],
            [*LENIENT, *CANON, *flags], compiler, OUT))
    except RuntimeError as e:
        wrong.append(str(e))
    if wrong:
        raise RuntimeError('; '.join(wrong))


def counts(out):
    """The test's summary, and the names of its checks that differ."""
    found = re.search(r'^\w+_test: (\d+) checks, (\d+) as expected$', out, re.M)
    differ = [l.split('  ')[0][5:].strip() for l in out.splitlines() if l.endswith(' DIFFERS')]
    counted = f'{found.group(1)} checks, {found.group(2)} as expected' if found else 'no summary'
    return found, differ, counted


class BareMetal:
    """ThreadX's port for one bare-metal core, built, and the programs
    built for the core, linked with it and run under QEMU: what cortex_m,
    riscv_virt, cortex_r and cortex_a9 share."""

    def __init__(self, title, core, port, toolchain, tools, flags, floats, linked, qemu, board,
                 smp=False):
        """core names the leg's files; tools is the toolchain's prefix;
        floats, how the core's floating point is built; linked, what each
        program is linked with besides ThreadX; qemu, the command before an
        ELF, its emulator the first word that begins qemu-; board, what the
        notices call the machine; smp, the port for several cores."""
        self.title, self.core, self.port, self.smp = title, core, port, smp
        self.cc, self.size, self.flags = tools + '-gcc', tools + '-size', flags
        self.cxx = tools + '-g++'
        self.linked, self.qemu, self.board = linked, qemu, board
        self.lib, self.given, (commit, digest, files) = build_threadx(
            title.split()[-1], os.path.join(HERE, toolchain), smp)
        self.threadx = as_system(self.given) if smp else self.given
        self.compiler = f'{self.cc} {version(self.cc)} {floats}'
        self.emulator = 'QEMU ' + version(next(w for w in qemu if w.startswith('qemu-')))
        self.sizes = []
        notice(title, f"ThreadX at {commit[:12]}, its {files} files as pinned, built by its "
                      f"CMake with {toolchain}{' for several cores, THREADX_SMP' if smp else ''}")

    def compile(self, source, extra, name, cxx=False):
        """The object, and what stopped it if none."""
        obj = os.path.join(OUT, name + '.o')
        status, out = run([self.cxx if cxx else self.cc, *self.flags, *(CXX if cxx else WARN),
                           *extra, '-c', source, '-o', obj])
        if status != 0:
            return None, f'exit {status}, {diagnostics(out)} diagnostic(s)'
        return obj, None

    def support(self, source, extra, name):
        """The object of a file each program is linked with."""
        obj, why = self.compile(source, extra, name)
        if why:
            raise RuntimeError(f'{os.path.relpath(source, ROOT)} does not compile for the '
                               f'{self.port} port: {why}')
        return obj

    def link(self, how, objects, elf, label, sizes):
        """What stopped the link, if anything."""
        status, out = run([self.cc, *self.flags, *how, *objects, self.lib, '-o', elf])
        if status != 0:
            return f'not linked, exit {status}'
        out = must([self.size, elf], f'{self.size} {os.path.basename(elf)}')
        text, data, bss = out.splitlines()[1].split()[:3]
        sizes.append(f'{label} {text}, {data}, {bss}')
        return None

    def programs(self, how, support):
        """The test, both ways, and the examples, each linked with the
        support objects as how says, run and checked: for each its name on a
        board, its label, its object, and what it printed."""
        done = []
        for mode, defines in MODES:
            tag = 'norequire' if defines else 'contracts'
            ran, wrongs = [], []
            for test in (TEST, SMP_TEST) if self.smp else (TEST,):
                source = os.path.basename(test)
                short = source[:-2]
                name = f'{short}-{self.core}-{tag}'
                elf = os.path.join(OUT, name + '.elf')
                obj, why = self.compile(test, [*defines, *CANON, *self.threadx], name)
                why = why or self.link(how, [*support, obj], elf, f'{short} ({mode})', self.sizes)
                if why:
                    notice(self.title, f'{source} ({mode}), {self.compiler}: {why}')
                    raise RuntimeError(f'{source} ({mode}) does not build for the '
                                       f'{self.port} port: {why}')
                status, out = run([*self.qemu, elf], timeout=RUN_LIMIT)
                said, wrong = judged(f'{short} ({mode}) on the {self.port} port', status, out)
                done.append((f'{short}-{tag}', f'{short} ({mode})', obj, out))
                cxx, why = self.compile(test, [*defines, *CANON, *as_system(self.threadx)],
                                        name + '-cxx', cxx=True)
                why = why or self.link(how, [*support, cxx], elf[:-4] + '-cxx.elf', name, [])
                if why:
                    raise RuntimeError(f'{source} ({mode}) does not build as C++17 for the '
                                       f'{self.port} port: {why}')
                said_cxx, wrong_cxx = judged(
                    f'{short} ({mode}) as C++17 on the {self.port} port',
                    *run([*self.qemu, elf[:-4] + '-cxx.elf'], timeout=RUN_LIMIT))
                ran.append(f'{said}; as C++17, by {self.cxx}: {said_cxx}')
                wrongs += [w for w in (wrong, wrong_cxx) if w]
            notice(self.title, f"adapter_test.c ({mode}), {self.compiler} at -std=c99 -Wall "
                               f"-Wextra -Wpedantic -Werror -O2, linked with ThreadX's "
                               f"{self.port} port, {self.linked}, run on {self.emulator}'s "
                               f"{self.board}: " + '; smp_test.c, the same way: '.join(ran))
            if wrongs:
                raise RuntimeError('; '.join(wrongs))
        names = examples()
        printed = 0
        for name in names:
            tag = f'example-{self.core}-{name[:-2]}'
            elf = os.path.join(OUT, tag + '.elf')
            obj, why = self.compile(os.path.join(EXAMPLES, name), [*CANON, *self.threadx], tag)
            why = why or self.link(how, [*support, obj], elf, name[:-2], self.sizes)
            if why:
                print(f'{name}: {why}', flush=True)
                continue
            status, out = run([*self.qemu, elf], timeout=RUN_LIMIT)
            if printed_out(name, status, out):
                printed += 1
                done.append((name[:-2], name[:-2], obj, out))
        notice(self.title, f"examples ({', '.join(names)}), {self.compiler} at the same warnings, "
                           f"linked the same way, run on {self.emulator}'s {self.board}: "
                           f"{printed} of {len(names)} exit 0 and print their .out")
        notice(self.title, f'sizes in bytes, text, data and bss, by {self.size}: '
                           + '; '.join(self.sizes))
        if printed != len(names):
            raise RuntimeError(f'an example does not print its .out on the {self.port} port')
        return done

    def outside(self, how, support):
        """outside_test.c at its five places, linked as the programs are."""
        def build(where, name, extra):
            name = f'outside_test-{self.core}-{name}'
            elf = os.path.join(OUT, name + '.elf')
            obj, why = self.compile(OUTSIDE_TEST,
                                    [f'-DWHERE={where}', *extra, *CANON, *self.threadx], name)
            return [*self.qemu, elf], \
                why or self.link([*how, WRAP], [*support, obj], elf, name, [])

        outside(self.title, f"{self.compiler} at the same warnings, linked the same way, run on "
                            f"{self.emulator}'s {self.board}", build, smp=self.smp)

    def analyses(self):
        """The compile the header must refuse, and what reads the header."""
        refused(self.title, ((self.compiler, [self.cc, *self.flags]),), self.threadx)
        analyzed(self.title, analysis.misra(self.cc, [*self.flags, *CANON, *self.given],
                                            self.compiler, os.path.join(OUT, 'planted')))


def cortex_m(core):
    cpu = core.split('-')[0]
    port, toolchain, clock = CORES[core]
    flags = cortexm.CPUS[cpu]['flags'].split() + [cortexm.DEFINES]
    machine = cortexm.CPUS[cpu]['qemu']
    leg = BareMetal(title=f'threadx adapter cortex-{core}', core=core, port=port,
                    toolchain=toolchain, tools='arm-none-eabi', flags=flags,
                    floats='soft float' if '-mfloat-abi=soft' in flags else 'hard float',
                    linked='cortex_m.c and tools/cortexm/startup.c',
                    qemu=machine + cortexm.SEMIHOSTING, board=machine[2])
    startup = leg.support(STARTUP, [], f'startup-{core}')
    low_level = leg.support(LOW_LEVEL, [f'-DCANON_THREADX_CLOCK_HZ={clock}UL', *leg.threadx],
                            f'cortex_m-{core}')
    how = [*NEWLIB, *cortexm.memory(cpu, 'newlib').split()]
    programs = leg.programs(how, [startup, low_level])
    leg.outside(how, [startup, low_level])
    leg.analyses()
    if core == 'm4':
        nucleo_f446re(leg, startup, programs)


def riscv_virt(core):
    port, toolchain, tests, floats, flags = RISCV[core]
    leg = BareMetal(title=f'threadx adapter {core}', core=core, port=port, toolchain=toolchain,
                    tools='riscv64-unknown-elf', floats=floats,
                    flags=[*flags.split(), *riscv.CORES[tests]['defines'].split(), *riscv.SPECS],
                    linked="riscv_virt.c, riscv_trap.S and picolibc's semihosting start file",
                    qemu=riscv.qemu(tests), board='virt machine')
    support = [leg.support(os.path.join(HERE, name), leg.threadx,
                           f'{os.path.splitext(name)[0]}-{core}') for name in VIRT]
    leg.programs(riscv.LINK, support)
    leg.outside(riscv.LINK, support)
    leg.analyses()


def cortex_r(core):
    port, toolchain, cpu, floats, flags = CORTEX_R[core]
    leg = BareMetal(title=f'threadx adapter cortex-{core}', core=core, port=port,
                    toolchain=toolchain, tools='arm-none-eabi', floats=floats,
                    flags=[*flags.split(), *cortexr.SPECS],
                    linked="cortex_r.c, cortex_r_irq.S and picolibc's semihosting start file",
                    qemu=[*VERSATILE_QEMU, cpu, '-kernel'], board=f'versatilepb as a {cpu}')
    support = [leg.support(os.path.join(HERE, name), leg.threadx,
                           f'{os.path.splitext(name)[0]}-{core}') for name in VERSATILE]
    how = [*cortexr.LINK, *([VFP_WRAP] if floats == 'hard float' else [])]
    leg.programs(how, support)
    leg.outside(how, support)
    leg.analyses()


def several_cores(name):
    if name != 'cortex-a9':
        linux(name.split('-', 1)[1], smp=True)
        return
    leg = BareMetal(title=f'threadx adapter smp {name}', core='smp-a9', port='Cortex-A9 SMP',
                    toolchain='cortex-a9-smp.cmake', tools='arm-none-eabi', floats='soft float',
                    flags=[*A9_FLAGS, *cortexr.SPECS],
                    linked="cortex_a9.c, cortex_a9_cores.S and picolibc's semihosting start file",
                    qemu=A9_QEMU, board='vexpress-a9, four cores', smp=True)
    support = [leg.support(os.path.join(HERE, source), leg.threadx,
                           f'{os.path.splitext(source)[0]}-smp') for source in A9]
    leg.programs(A9_LINK, support)
    leg.outside(A9_LINK, support)
    leg.analyses()


def nucleo_f446re(leg, startup, programs):
    """The NUCLEO-F446RE's programs (VERIFY-324): the same objects, linked
    for its memory with cortex_m.c for its clock at reset; each run on
    QEMU's netduinoplus2, an STM32F405 with that memory at those addresses,
    and kept, with what it printed and SHA256SUMS, as the artifact the
    author's nucleo.py runs on the board."""
    if tuple(p[0] for p in programs) != nucleo.PROGRAMS:
        raise RuntimeError(f'the programs, {[p[0] for p in programs]}, are not nucleo.py\'s')
    low_level = leg.support(LOW_LEVEL, [*nucleo.DEFINES, *leg.threadx], 'cortex_m-f446re')
    board = os.path.join(OUT, nucleo.ARTIFACT)
    shutil.rmtree(board, ignore_errors=True)
    os.makedirs(board)
    sizes, same = [], 0
    for name, label, obj, printed in programs:
        elf = os.path.join(board, name + '.elf')
        why = leg.link([*NEWLIB, *nucleo.LINK], [startup, low_level, obj], elf, label, sizes)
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
    notice(leg.title, f"the NUCLEO-F446RE's {len(programs)} programs, the same objects linked for "
                      f"its memory (flash at 0x08000000, 512 KiB; RAM at 0x20000000, 128 KiB) "
                      f"with cortex_m.c for its {nucleo.CLOCK_HZ // 1000000} MHz clock at reset, "
                      f"run on {leg.emulator}'s netduinoplus2, an STM32F405: {same} of "
                      f"{len(programs)} exit 0 and print what they printed on mps2-an386; "
                      f"sizes in bytes, text, data and bss: " + '; '.join(sizes))
    with open(os.path.join(board, nucleo.SUMS)) as f:
        sums = [line.split() for line in f.read().splitlines()]
    notice(leg.title, f"the NUCLEO-F446RE's programs and what each printed, {nucleo.ARTIFACT}'s "
                      f"{nucleo.SUMS}: " + '; '.join(f'{n} {h}' for h, n in sums))
    if same != len(programs):
        raise RuntimeError('a program for the NUCLEO-F446RE does not print on the STM32F405 '
                           'what it printed on mps2-an386')


def main(argv):
    legs = {'linux': (linux, ('x86_64', 'i386')), 'cortex-m': (cortex_m, CORES),
            'riscv': (riscv_virt, RISCV), 'cortex-r': (cortex_r, CORTEX_R),
            'smp': (several_cores, SMP), 'windows': (windows, WINDOWS)}
    if len(argv) != 2 or argv[0] not in legs or argv[1] not in legs[argv[0]][1]:
        print(__doc__)
        return 2
    os.makedirs(OUT, exist_ok=True)
    if argv[0] == 'windows':        # where a pipe's encoding is not UTF-8
        sys.stdout.reconfigure(encoding='utf-8', errors='replace')
    try:
        legs[argv[0]][0](argv[1])
    except RuntimeError as e:
        print(f'::error title=threadx adapter {" ".join(argv)}::{e}', flush=True)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
