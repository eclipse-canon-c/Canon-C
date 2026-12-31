#!/usr/bin/env python3
"""
tricore.py -- the test suite on TriCore, the cores of Infineon's AURIX
microcontrollers, with the community's GCC, on Ubuntu's QEMU (the
tricore job, '15, VERIFY-308 to VERIFY-310).

GCC has no TriCore port upstream, nor Ubuntu a TriCore compiler. The
community's (github.com/NoMore201/tricore-gcc-toolchain, its tag 13.4.1)
carries HighTec's port: binutils 2.40.50, GCC 13.4.1, and newlib 4.2.0
with libgloss's libos, its system calls; build-toolchain.sh builds it from
the three commits that tag pins, C only, with t-tricore's 32 multilibs,
as the community builds it. Ubuntu's QEMU 8.2 runs the tests on its tricore_testboard:
RAM, and a device that ends QEMU, but no UART, and QEMU has no
semihosting for TriCore. So this reads each test's output and its exit
status from the test's memory, through QEMU's GDB stub (-gdb, on a Unix
socket): sys.c's write() calls canon_tc_put() with the bytes in
canon_tc_out, and its _exit calls canon_tc_exit() with the status in
canon_tc_status; a breakpoint at each stops QEMU there. A file's open,
close, read, write, lseek, unlink and rename call canon_tc_call() with
the request in canon_tc_req, where this does it on the host's files, in
the test's working directory, and writes back the result (Files,
VERIFY-309). A trap reaches
the start file's trap table, crt0's first_trap_table, where a breakpoint
at each class's entry stops it: the test "traps", with the class and the
TIN, and does not pass.

    tc161  -mcpu=tc27xx: TriCore 1.6.1, the AURIX TC2x's core; on QEMU's
           tc27x
    tc162  -mcpu=tc39xx: TriCore 1.6.2, the AURIX TC3x's core; on QEMU's
           tc37x

Each test of CMakeLists.txt is built with the toolchain's start file
(crt0-<device>.o, its trap table among it) and C library, linked with
testboard.x in place of the device's memory-<device>.x (the board's RAM
is not the device's), sys.c (-Wl,--wrap=main, -Wl,--wrap=_exit,
-Wl,--wrap=rename) and tools/msp430/tmpfile.c (-Wl,--wrap=tmpfile, a
stream in memory, as at MSP430 and LEON3), and run,
at the four build types of CMake: Debug (-O0), Release (-O3),
RelWithDebInfo (-O2) and MinSizeRel (-Os), with CANON_LIFETIME_NO_ATOMICS
defined, as at the other 32-bit cores on bare metal. A test passes when
it exits with status 0, within TIMEOUT seconds. Before the tests, a probe
checks that the GDB stub carries a program's output and exit status, and
prints the core and the device as the compiler has them, the type sizes,
a double's division, a 64-bit product, whether the heap gives 1 MB, and
whether a file is written and read back, renamed and removed; then two
controls: abort() must end with 134, 128 and
SIGABRT, and a word that is no instruction must trap, class 2, TIN 1
(IOPC), not pass.

The tests that do not pass are pinned, with the reason, in pins.txt:
each line a test, the cores and build types it holds for, and what the
test does there: "not-built", "fails N" (N the lines its output begins
with FAIL), "traps", or "times-out", stopped at PINNED_TIMEOUT seconds.
A test the pins do not name must pass. An outcome other than its pin's
is a difference; with ENFORCE, a difference fails the run, unless the
run is --report-only. ENFORCE is on since VERIFY-310: the pin is
VERIFY-309's outcome, stopwatch_test not built. A run whose toolchain or
QEMU is missing, that cannot configure, whose probe or controls fail,
that finds no test, builds none, or builds a binary that is not a
little-endian TriCore ELF of the core, always fails.

    python3 tools/tricore/tricore.py run CORE [BUILD...] [--report-only]
    python3 tools/tricore/tricore.py exec CORE ELF
    python3 tools/tricore/tricore.py check

CORE is tc161 or tc162. "run" writes its builds and its summaries to
tricore_out/, run from the repository's root, with the toolchain and QEMU
on the PATH. CANON_TRICORE_FLAGS, CANON_TRICORE_LINK and
CANON_TRICORE_EXEC, which tricore.py sets, give toolchain.cmake the tests'
compile, link and emulator. "exec" is that emulator: it runs ELF on QEMU
at the core, its output to stdout, and exits with the program's status;
after a trap, with TRAP_STATUS and a line of its own; if QEMU ends or
stops elsewhere first, with LOST_STATUS and a line. The steps it shares
with tools/msp430/msp430.py and tools/cortexm/cortexm.py are those
scripts'. "check" holds pins.txt: each pin well formed, naming a test of
CMakeLists.txt, no two pins for the same test and leg, and the support
files there.
"""
import errno
import json
import os
import re
import shutil
import signal
import socket
import struct
import subprocess
import sys
import tempfile
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'cortexm'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'msp430'))
import cortexm  # noqa: E402  (the steps the runners share)
import msp430   # noqa: E402

PINS = os.path.join(HERE, 'pins.txt')
OUT = 'tricore_out'
TITLE = 'tricore'
ENFORCE = True        # since VERIFY-310: the pin is VERIFY-309's outcome
TIMEOUT = 60          # seconds a test, under QEMU
PINNED_TIMEOUT = 30   # seconds a test pinned to time out
SHOWN = 6             # differences named in a notice

GCC = 'tricore-elf-gcc'
READELF = 'tricore-elf-readelf'
OBJDUMP = 'tricore-elf-objdump'
QEMU = 'qemu-system-tricore'
MACHINE = 'tricore_testboard'
CORES = {
    'tc161': {'flags': '-mcpu=tc27xx', 'cpu': 'tc27x', 'core': 0x161, 'device': 0x2700,
              'elf': 'TC1.6.1', 'what': "TriCore 1.6.1, the AURIX TC2x's core"},
    'tc162': {'flags': '-mcpu=tc39xx', 'cpu': 'tc37x', 'core': 0x162, 'device': 0x3900,
              'elf': 'TC1.6.2', 'what': "TriCore 1.6.2, the AURIX TC3x's core"},
}
DEFINES = '-DCANON_LIFETIME_NO_ATOMICS'
MEMORY = os.path.join(HERE, 'testboard.x')
# The tests' tmpfile(), in memory (fmemopen), as at MSP430 and LEON3; and
# rename() in sys.c, POSIX's, as newlib makes it of libos's link(), which
# calls abort() (VERIFY-308).
TMPFILE_C = os.path.join(ROOT, 'tools', 'msp430', 'tmpfile.c')
WRAPS = ['-Wl,--wrap=main', '-Wl,--wrap=_exit', '-Wl,--wrap=tmpfile', '-Wl,--wrap=rename']
BUILDS = cortexm.BUILDS
SUPPORT = ('sys.c', 'testboard.x', 'toolchain.cmake', 'build-toolchain.sh', 'pins.txt',
           'README.md')
PIN = re.compile(r'^(\w+)\s+(all|tc161|tc162)\s+(\S+)\s+(not-built|fails|traps|times-out)'
                 r'(?:\s+(\d+))?$')

# QEMU's GDB stub: the TriCore registers' numbers (target/tricore/gdbstub.c).
REG_D15, REG_A11, REG_PC = 15, 27, 36
TRAP_LINE = 'canon-tricore: trap'      # exec's line after a trap
LOST_LINE = 'canon-tricore: QEMU'      # exec's line when QEMU ends or stops elsewhere
TRAP_STATUS = 133                      # 128 and SIGTRAP
LOST_STATUS = 125
OUT_BYTES = 1024                       # sys.c's canon_tc_out
SYMBOLS = ('canon_tc_put', 'canon_tc_call', 'canon_tc_exit', 'canon_tc_out', 'canon_tc_out_len',
           'canon_tc_status', 'canon_tc_req', 'canon_tc_path', 'first_trap_table')
# sys.c's file requests (VERIFY-309): canon_tc_req's eight words, its
# operations, open()'s flags and the errors, as sys.c has them.
REQ_WORDS = 8          # op, fd, flags, mode, length, offset, result, error
REQ_RESULT = 6
PATH_BYTES = 256       # each of sys.c's two canon_tc_path
OPEN, CLOSE, READ, WRITE, LSEEK, UNLINK, RENAME = range(1, 8)
O_WRONLY, O_RDWR, O_APPEND, O_CREAT, O_TRUNC, O_EXCL = 0x01, 0x02, 0x10, 0x20, 0x40, 0x80
ERRORS = {errno.ENOENT: 1, errno.EEXIST: 2, errno.EACCES: 3, errno.EPERM: 3, errno.EBADF: 4,
          errno.EINVAL: 5, errno.EISDIR: 6, errno.ENOTDIR: 7, errno.ENOSPC: 8, errno.EMFILE: 9,
          errno.ESPIPE: 10, errno.ENAMETOOLONG: 11}
E_IO = 13              # any other: sys.c's EIO
FILES = 64             # a test's files open at once

PROBE = r'''#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    volatile double third = 1.0;
    volatile uint64_t a = 0x123456789u, b = 1000u;
    uint64_t product;
    void *heap;
    char back[8] = "";
    FILE *f;
    int files, renamed, removed;

    third = third / 3.0;
    product = a * b;
    heap = malloc(1000000u);
    f = fopen("probe.txt", "w+");
    files = f != NULL && fputs("probe", f) >= 0 && fseek(f, 0L, SEEK_SET) == 0
            && fread(back, 1, 5, f) == 5 && memcmp(back, "probe", 5) == 0;
    if (f != NULL)
        (void)fclose(f);
    renamed = rename("probe.txt", "probe-renamed.txt") == 0;
    removed = remove("probe-renamed.txt") == 0;
    printf("tricore probe: TriCore %x, device %x, long %u, pointer %u, long long %u, "
           "double %u, long double %u, char %s, int lock-free %d, 64-bit lock-free %d, "
           "1/3 %.9f, 0x123456789 * 1000 0x%lx%08lx, malloc(1000000) %s, "
           "a file written and read back %s, renamed %s, removed %s\n",
           (unsigned)__TRICORE_CORE__, (unsigned)__TRICORE_NAME__, (unsigned)sizeof(long),
           (unsigned)sizeof(void *), (unsigned)sizeof(long long), (unsigned)sizeof(double),
           (unsigned)sizeof(long double),
#if defined(__CHAR_UNSIGNED__)
           "unsigned",
#else
           "signed",
#endif
           (int)__GCC_ATOMIC_INT_LOCK_FREE, (int)__GCC_ATOMIC_LLONG_LOCK_FREE, third,
           (unsigned long)(product >> 32), (unsigned long)(product & 0xffffffffu),
           heap != NULL ? "yes" : "no", files ? "yes" : "no", renamed ? "yes" : "no",
           removed ? "yes" : "no");
    free(heap);
    return 3;
}
'''
PROBE_STATUS = 3
# The controls: abort() must end with 128 and SIGABRT (sys.c); a word that
# is no TriCore instruction (its op1 0x31 none of binutils') must trap:
# QEMU raises class 2, IOPC, TIN 1, as measured on Ubuntu's QEMU 8.2 with
# a hand-made program before VERIFY-308.
ABORT = r'''#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    puts("tricore control: aborting");
    fflush(stdout);
    abort();
}
'''
ABORT_STATUS = 134
TRAP = r'''#include <stdio.h>

int main(void)
{
    puts("tricore control: trapping");
    fflush(stdout);
    __asm__ __volatile__(".long 0x00000031");
    puts("tricore control: not trapped");
    return 0;
}
'''
TRAP_WANTED = f'{TRAP_LINE} class 2, TIN 1, '
# Items moved one place on, downwards, in a function of its own and in main: at
# -Os GCC 13.4.1 read w[i - 2] in two of the tests, and wrote what was there
# (VERIFY-411). Reported, not held.
LOOP = r'''#include <stdio.h>

__attribute__((noinline)) void one_on(int *w, unsigned n, unsigned at)
{
    for (unsigned i = n; i > at; i--) { w[i] = w[i - 1u]; }
}

int main(void)
{
    volatile unsigned n = 5u, at = 1u;
    int w[6], x[6];
    for (unsigned i = 0u; i < 6u; i++) { w[i] = 10 + (int)i; x[i] = w[i]; }
    one_on(w, n, at);
    const unsigned m = n, to = at;
    for (unsigned i = m; i > to; i--) { x[i] = x[i - 1u]; }
    printf("tricore loop: %d %d %d %d %d, %d %d %d %d %d\n",
           w[1], w[2], w[3], w[4], w[5], x[1], x[2], x[3], x[4], x[5]);
    return 0;
}
'''
LOOP_WANTED = 'tricore loop: 11 11 12 13 14, 11 11 12 13 14'

sh, rel, shown, described = cortexm.sh, cortexm.rel, cortexm.shown, cortexm.described
why_not_built = msp430.why_not_built


# ---------------------------------------------------------------------------
# The binary's symbols, QEMU's GDB stub, and a run
# ---------------------------------------------------------------------------

def elf_symbols(path):
    """{name: value} of the symbol table of a little-endian ELF32 file."""
    with open(path, 'rb') as f:
        data = f.read()
    if data[:4] != b'\x7fELF' or data[4] != 1 or data[5] != 1:
        raise RuntimeError(f'{rel(path)}: not a little-endian ELF32 file')
    shoff, = struct.unpack_from('<I', data, 0x20)
    shentsize, shnum = struct.unpack_from('<HH', data, 0x2e)
    sections = [struct.unpack_from('<10I', data, shoff + i * shentsize) for i in range(shnum)]
    found = {}
    for s in sections:
        if s[1] != 2:            # SHT_SYMTAB
            continue
        strings = sections[s[6]][4]
        for at in range(s[4], s[4] + s[5], 16):
            name, value = struct.unpack_from('<II', data, at)
            if name:
                end = data.index(b'\0', strings + name)
                found.setdefault(data[strings + name:end].decode('ascii', 'replace'), value)
    return found


class Stub:
    """QEMU's GDB stub on a Unix socket: the requests a run needs, in GDB's
    remote protocol."""

    def __init__(self, path, qemu, wait=20.0):
        deadline = time.time() + wait
        while True:
            s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            try:
                s.connect(path)
                break
            except OSError:
                s.close()
                if qemu.poll() is not None:
                    raise RuntimeError(f'QEMU exited with {qemu.returncode} before its GDB stub '
                                       f'was up')
                if time.time() > deadline:
                    raise RuntimeError(f'no GDB stub after {wait:.0f} s')
                time.sleep(0.02)
        self.sock, self.buf = s, b''

    def close(self):
        self.sock.close()

    def packet(self, timeout):
        """The next packet's data, acknowledged; EOFError when the stub has
        gone, TimeoutError after timeout seconds."""
        deadline = time.time() + timeout
        while True:
            start = self.buf.find(b'$')
            end = self.buf.find(b'#', start + 1) if start >= 0 else -1
            if end >= 0 and len(self.buf) >= end + 3:
                data, self.buf = self.buf[start + 1:end], self.buf[end + 3:]
                self.sock.sendall(b'+')
                return data.decode('ascii', 'replace')
            left = deadline - time.time()
            if left <= 0:
                raise TimeoutError
            self.sock.settimeout(left)
            more = self.sock.recv(65536)
            if not more:
                raise EOFError
            self.buf += more

    def send(self, text):
        data = text.encode('ascii')
        self.sock.sendall(b'$' + data + b'#%02x' % (sum(data) & 0xff))

    def ask(self, text, timeout=10.0):
        self.send(text)
        return self.packet(timeout)

    def ok(self, text):
        reply = self.ask(text)
        if reply != 'OK':
            raise RuntimeError(f'GDB stub: {text} gave {reply!r}')

    def interrupt(self):
        self.sock.sendall(b'\x03')
        return self.packet(10)

    def memory(self, address, length):
        out = b''
        while len(out) < length:
            n = min(1024, length - len(out))
            reply = self.ask(f'm{address + len(out):x},{n:x}')
            if len(reply) != 2 * n or reply.startswith('E'):
                raise RuntimeError(f'GDB stub: m{address + len(out):x},{n:x} gave {reply!r}')
            out += bytes.fromhex(reply)
        return out

    def write_memory(self, address, data):
        for at in range(0, len(data), 1024):
            chunk = data[at:at + 1024]
            self.ok(f'M{address + at:x},{len(chunk):x}:{chunk.hex()}')

    def word(self, address):
        return struct.unpack('<I', self.memory(address, 4))[0]

    def register(self, n):
        reply = self.ask(f'p{n:x}')
        if len(reply) != 8:
            raise RuntimeError(f'GDB stub: p{n:x} gave {reply!r}')
        return struct.unpack('<I', bytes.fromhex(reply))[0]


class Files:
    """sys.c's file requests, done on the host's files in the working
    directory of exec, the test's: open, close, read, write, lseek, unlink
    and rename. Each writes back its result and error to canon_tc_req, and
    a read its bytes to canon_tc_out."""

    def __init__(self, syms):
        self.req, self.path0 = syms['canon_tc_req'], syms['canon_tc_path']
        self.out = syms['canon_tc_out']
        self.fds = {}

    def close_all(self):
        for fd in self.fds.values():
            os.close(fd)
        self.fds = {}

    def path(self, stub, which):
        raw = stub.memory(self.path0 + which * PATH_BYTES, PATH_BYTES)
        return raw.split(b'\0', 1)[0]

    def host(self, fd):
        if fd not in self.fds:
            raise OSError(errno.EBADF, 'not open')
        return self.fds[fd]

    def serve(self, stub):
        op, fd, flags, mode, length, offset = struct.unpack(
            f'<{REQ_WORDS}i', stub.memory(self.req, 4 * REQ_WORDS))[:6]
        error = 0
        try:
            if op == OPEN:
                how = (os.O_RDWR if flags & O_RDWR else os.O_WRONLY if flags & O_WRONLY
                       else os.O_RDONLY)
                for bit, host in ((O_APPEND, os.O_APPEND), (O_CREAT, os.O_CREAT),
                                  (O_TRUNC, os.O_TRUNC), (O_EXCL, os.O_EXCL)):
                    if flags & bit:
                        how |= host
                if len(self.fds) >= FILES:
                    raise OSError(errno.EMFILE, 'too many files')
                fd = next(n for n in range(3, 3 + FILES + 1) if n not in self.fds)
                self.fds[fd] = os.open(self.path(stub, 0), how, mode or 0o666)
                result = fd
            elif op == CLOSE:
                os.close(self.host(fd))
                del self.fds[fd]
                result = 0
            elif op == READ:
                data = os.read(self.host(fd), max(0, min(length, OUT_BYTES)))
                if data:
                    stub.write_memory(self.out, data)
                result = len(data)
            elif op == WRITE:
                n = max(0, min(length, OUT_BYTES))
                result = os.write(self.host(fd), stub.memory(self.out, n) if n else b'')
            elif op == LSEEK:
                if flags not in (0, 1, 2):
                    raise OSError(errno.EINVAL, 'whence')
                whence = (os.SEEK_SET, os.SEEK_CUR, os.SEEK_END)[flags]
                result = os.lseek(self.host(fd), offset, whence)
                if result > 0x7fffffff:
                    raise OSError(errno.EINVAL, 'offset')
            elif op == UNLINK:
                os.unlink(self.path(stub, 0))
                result = 0
            elif op == RENAME:
                os.replace(self.path(stub, 0), self.path(stub, 1))
                result = 0
            else:
                raise OSError(errno.EINVAL, f'operation {op}')
        except OSError as e:
            result, error = -1, ERRORS.get(e.errno, E_IO)
        stub.write_memory(self.req + 4 * REQ_RESULT, struct.pack('<ii', result, error))


def die_with_parent():
    """In QEMU's process, before it starts: SIGKILL when its parent dies,
    as when CTest's or run_test's limit kills exec."""
    import ctypes
    ctypes.CDLL(None, use_errno=True).prctl(1, signal.SIGKILL)   # PR_SET_PDEATHSIG


def qemu_command(core, elf, path):
    return [QEMU, '-M', MACHINE, '-cpu', CORES[core]['cpu'], '-display', 'none',
            '-monitor', 'none', '-serial', 'none', '-no-reboot', '-S',
            '-gdb', f'unix:{path},server=on,wait=off', '-kernel', elf]


def execute(core, elf, write, limit=None):
    """Run elf on QEMU at the core, its output to write() as it comes:
    (status, line). status is the program's exit status, its line None;
    TRAP_STATUS after a trap, or LOST_STATUS if QEMU ends or stops
    elsewhere, the line saying which; None after limit seconds, the line
    saying where."""
    syms = elf_symbols(elf)
    missing = [s for s in SYMBOLS if s not in syms]
    if missing:
        raise RuntimeError(f'{rel(elf)} has no {", ".join(missing)}: not linked with '
                           f'tools/tricore/sys.c and the toolchain\'s crt0')
    put, call, done = syms['canon_tc_put'], syms['canon_tc_call'], syms['canon_tc_exit']
    vectors = {syms['first_trap_table'] + 32 * c: c for c in range(8)}
    files = Files(syms)
    work = tempfile.mkdtemp(prefix='canon-tricore-')
    path, log = os.path.join(work, 'gdb'), os.path.join(work, 'qemu.log')
    with open(log, 'w') as qlog:
        qemu = subprocess.Popen(qemu_command(core, elf, path), stdin=subprocess.DEVNULL,
                                stdout=qlog, stderr=subprocess.STDOUT,
                                preexec_fn=die_with_parent)
    stub = None
    try:
        stub = Stub(path, qemu)
        for address in (put, call, done, *vectors):
            stub.ok(f'Z0,{address:x},2')
        stub.send('c')
        deadline = time.time() + limit if limit else None
        while True:
            try:
                stop = stub.packet(deadline - time.time() if deadline else 24 * 3600)
            except TimeoutError:
                stub.interrupt()
                return None, f'canon-tricore: timed out at {stub.register(REG_PC):#010x}'
            except EOFError:
                stop = 'EOF'
            if not stop.startswith(('T', 'S')):
                try:
                    status = qemu.wait(10)
                except subprocess.TimeoutExpired:
                    status = '?'
                with open(log, errors='replace') as f:
                    tail = ' '.join(f.read().split()[-40:])
                return LOST_STATUS, (f'{LOST_LINE} ended (stub {stop!r}, status {status}) '
                                     f'before the program\'s exit: {tail}')
            pc = stub.register(REG_PC)
            if pc in (put, call):
                if pc == put:
                    n = min(stub.word(syms['canon_tc_out_len']), OUT_BYTES)
                    if n:
                        write(stub.memory(syms['canon_tc_out'], n))
                else:
                    files.serve(stub)
                # Past the breakpoint: QEMU stops at it again on 'c' alone.
                stub.ok(f'z0,{pc:x},2')
                stub.ask('s')
                stub.ok(f'Z0,{pc:x},2')
                stub.send('c')
            elif pc == done:
                return stub.word(syms['canon_tc_status']) & 0xff, None
            elif pc in vectors:
                return TRAP_STATUS, (f'{TRAP_LINE} class {vectors[pc]}, TIN '
                                     f'{stub.register(REG_D15)}, from '
                                     f'{stub.register(REG_A11):#010x}')
            else:
                return LOST_STATUS, (f'{LOST_LINE} stopped at {pc:#010x}, no breakpoint of '
                                     f'tricore.py ({stop})')
    finally:
        files.close_all()
        if stub is not None:
            stub.close()
        if qemu.poll() is None:
            qemu.kill()
        qemu.wait()
        shutil.rmtree(work, ignore_errors=True)


def exec_main(core, elf):
    """CTest's emulator: the program's output to stdout, and its status."""
    out = sys.stdout.buffer
    last = [b'\n']

    def write(data):
        out.write(data)
        out.flush()
        last[0] = data[-1:]
    try:
        status, line = execute(core, elf, write)
    except (RuntimeError, OSError) as e:
        status, line = LOST_STATUS, f'{LOST_LINE} not run: {e}'
    if line:
        out.write((b'' if last[0] == b'\n' else b'\n') + line.encode() + b'\n')
        out.flush()
    return status


# ---------------------------------------------------------------------------
# The run: a probe, the controls, and the tests at the build types
# ---------------------------------------------------------------------------

def run_test(t, limit):
    """msp430.py's run_test, and a test that ends with exec's TRAP_LINE has
    trapped: "traps", not "fails"."""
    got = msp430.run_test(t, limit)
    if got['outcome'] == 'fails' and any(line.startswith(TRAP_LINE) for line in got['tail']):
        got['outcome'], got['fails'] = 'traps', None
    return got


def exec_command(core):
    """The command before a binary: this script's exec at the core."""
    return [sys.executable, os.path.join(HERE, 'tricore.py'), 'exec', core]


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
                                f'"not-built", "traps" and "times-out" none')
                continue
            pins.append({'line': n, 'test': test, 'core': core, 'builds': builds,
                         'outcome': outcome, 'fails': int(fails) if fails is not None else None})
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
    keys = ('__TRICORE_CORE__', '__TRICORE_NAME__', '__TRICORE_HAVE_DIV__',
            '__TRICORE_HAVE_FTOIZ__', '__TRICORE_HAVE_MOV64__', '__TRICORE_HAVE_POPCNT__',
            '__TRICORE_HAVE_LHA__', '__TRICORE_HAVE_CRCN__', '__TRICORE_HAVE_SHUFFLE__',
            '__TRICORE_HAVE_FTOHP__', '__CHAR_UNSIGNED__', '__SIZE_TYPE__',
            '__GCC_ATOMIC_INT_LOCK_FREE', '__GCC_ATOMIC_LLONG_LOCK_FREE',
            '__SIZEOF_LONG_DOUBLE__', '_WANT_IO_LONG_LONG', '_MB_CAPABLE')
    sizes = ', '.join(f'{k} {macros.get(k, "undefined")}' for k in keys)
    version = macros.get('_NEWLIB_VERSION', '?').strip('"')
    return f'newlib {version}; {sizes}'


def compile_flags(core):
    """The tests' flags, which toolchain.cmake reads from CANON_TRICORE_FLAGS."""
    return f'{CORES[core]["flags"]} {DEFINES}'


def support(core, out):
    """sys.c and tools/msp430/tmpfile.c compiled for the core: the objects
    every test links."""
    d = os.path.abspath(os.path.join(out, 'support', core))
    os.makedirs(d, exist_ok=True)
    objs = []
    for src in (os.path.join(HERE, 'sys.c'), TMPFILE_C):
        obj = os.path.join(d, os.path.basename(src)[:-2] + '.o')
        r = sh([GCC, *CORES[core]['flags'].split(), '-std=c99', '-O2', '-c', src, '-o', obj])
        if r.returncode != 0:
            shown(r.stdout + r.stderr)
            raise RuntimeError(f'{core}: {rel(src)} does not compile')
        objs.append(obj)
    return objs


def link_flags(objs):
    """The tests' link, which toolchain.cmake reads from CANON_TRICORE_LINK:
    the test board's memory, in place of the device's, the wraps and the
    support objects; the toolchain's crt0 and C library as its driver
    gives them."""
    return ['-T', MEMORY, *WRAPS, *objs]


def built(core, name, source, objs, out, level='-O1'):
    """A probe's or control's program, built for the core; its binary."""
    d = os.path.abspath(os.path.join(out, 'probe-' + core))
    os.makedirs(d, exist_ok=True)
    src, elf = os.path.join(d, name + '.c'), os.path.join(d, name)
    with open(src, 'w', encoding='utf-8') as f:
        f.write(source)
    r = sh([GCC, *CORES[core]['flags'].split(), '-std=c99', level, src, *link_flags(objs),
            '-o', elf])
    if r.returncode != 0:
        shown(r.stdout + r.stderr)
        raise RuntimeError(f'{core}: the {name} does not build')
    return elf


def run_program(core, elf, limit=60):
    """A probe's or control's run: (status, its output's lines)."""
    chunks = []
    status, line = execute(core, elf, chunks.append, limit)
    lines = b''.join(chunks).decode('utf-8', 'replace').splitlines()
    if line:
        lines.append(line)
    return status, lines


def probe(core, out, objs):
    """Build and run a program that prints the core's facts and exits with
    PROBE_STATUS: the GDB stub must carry both, or no test's result means
    anything. Then the controls: abort() must end with ABORT_STATUS, and a
    word that is no instruction must trap, class 2, TIN 1. Returns the
    probe's line and the controls'."""
    elf = built(core, 'probe', PROBE, objs, out)
    status, lines = run_program(core, elf)
    found = [line for line in lines if line.startswith('tricore probe:')]
    if status != PROBE_STATUS or not found:
        shown('\n'.join(lines[-20:]))
        raise RuntimeError(f'{core}: under QEMU the probe ends with {status}, not '
                           f'{PROBE_STATUS}, or prints no line: the GDB stub does not carry a '
                           f'program\'s output and exit status')
    want = (f'tricore probe: TriCore {CORES[core]["core"]:x}, '
            f'device {CORES[core]["device"]:x},')
    if not found[0].startswith(want):
        raise RuntimeError(f'{core}: the probe was not compiled for {CORES[core]["what"]}: '
                           f'{found[0]}')
    controls = []
    for name, source, want_status, want_line in (
            ('abort', ABORT, ABORT_STATUS, 'tricore control: aborting'),
            ('trap', TRAP, TRAP_STATUS, TRAP_WANTED)):
        elf = built(core, name, source, objs, out)
        status, lines = run_program(core, elf)
        if status != want_status or not any(line.startswith(want_line) for line in lines):
            shown('\n'.join(lines[-20:]))
            raise RuntimeError(f'{core}: the {name} control ends with {status}, not '
                               f'{want_status} with "{want_line}"')
        last = lines[-1] if name == 'trap' else 'aborts'
        controls.append(f'{name}: exit {status}, {last}')
    return found[0], '; '.join(controls)


def loops(core, out, objs):
    """LOOP at the optimizing levels, and its code where what it gives is
    wrong: a line that says which level gives what."""
    said = []
    for level in ('-O2', '-O3', '-Os'):
        elf = built(core, 'loop' + level, LOOP, objs, out, level)
        status, lines = run_program(core, elf)
        got = next((line for line in lines if line.startswith('tricore loop:')), f'exit {status}')
        if got == LOOP_WANTED:
            said.append(f'{level} right')
            continue
        said.append(f'{level} wrong ({got.replace("tricore loop: ", "")})')
        if shutil.which(OBJDUMP):
            text = sh([OBJDUMP, '-d', '--no-show-raw-insn', elf]).stdout
            for name in ('one_on', 'main'):
                code = re.search(r'^[0-9a-f]+ <' + name + r'>:\n(?:.+\n)+', text, re.M)
                print(f'{name} at {level}:')
                shown(code[0] if code else 'not found')
    return 'w[i] = w[i - 1], downwards: ' + ', '.join(said)


def environment(core, objs):
    env = dict(os.environ)
    env['CANON_TRICORE_FLAGS'] = compile_flags(core)
    env['CANON_TRICORE_LINK'] = ' '.join(link_flags(objs))
    env['CANON_TRICORE_EXEC'] = ';'.join(exec_command(core))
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
    """The binary's class, byte order, machine and flags, and whether its
    test was compiled with the core's flags (CMake's flags.make); and their
    problems."""
    r = sh([READELF, '-h', binary])
    head = dict(re.findall(r'^\s*(Class|Data|Machine|Flags):\s*(.*?)\s*$', r.stdout, re.M))
    problems = []
    if head.get('Class') != 'ELF32' or 'little endian' not in head.get('Data', '') \
            or 'tricore' not in head.get('Machine', '').lower() \
            or CORES[core]['elf'] not in head.get('Flags', ''):
        problems.append(f'it is {head.get("Class")}, {head.get("Data")}, {head.get("Machine")}, '
                        f'{head.get("Flags")}')
    flags = os.path.join(b, 'CMakeFiles', name + '.dir', 'flags.make')
    text = open(flags, encoding='utf-8').read() if os.path.exists(flags) else ''
    if CORES[core]['flags'] not in text:
        problems.append(f'its flags.make has no {CORES[core]["flags"]}')
    return (f'{head.get("Class")}, {head.get("Data")}, {head.get("Machine")}, '
            f'{head.get("Flags")}; compiled with {CORES[core]["flags"]}'), problems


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
    built_tests = [t for t in tests if os.path.exists(t['command'][-1])]
    if not built_tests:
        raise RuntimeError(f'{core} {build}: no test built')
    first = built_tests[0]
    attrs, attr_problems = attributes(b, first['name'], first['command'][-1], core)
    if attr_problems:
        raise RuntimeError(f'{core} {build}: {first["name"]} is not the {core}\'s: '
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
    failed = [r for r in rows if r['got']['outcome'] in ('fails', 'traps', 'times-out')]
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
    print(f'--- {core} {build}: {first["name"]}: {attrs}')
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
            problems.append(f'tools/tricore/{f}: no such file')
    if not os.path.exists(TMPFILE_C):
        problems.append(f'{rel(TMPFILE_C)}: no such file')
    for p in problems:
        print('  ' + p)
    print(f'tricore check: {len(pins)} pin{"" if len(pins) == 1 else "s"}, {len(tests)} tests '
          f'in CMakeLists.txt; {len(problems)} problem(s)')
    return 1 if problems else 0


def main(argv):
    if argv[:1] == ['check'] and len(argv) == 1:
        return check()
    if argv[:1] == ['exec'] and len(argv) == 3 and argv[1] in CORES:
        return exec_main(argv[1], argv[2])
    report_only = '--report-only' in argv
    args = [a for a in argv if a != '--report-only']
    if len(args) < 2 or args[0] != 'run' or args[1] not in CORES \
            or any(b not in BUILDS for b in args[2:]):
        print(__doc__)
        return 2
    core, builds = args[1], args[2:] or list(BUILDS)
    missing = [name for name in (GCC, READELF, QEMU) if not shutil.which(name)]
    if missing:
        print(f'::error title={TITLE} {core}::{", ".join(missing)} must be on the PATH')
        return 1
    for v in versions(core):
        print(v)
    print(f'C library and core: {facts(core)}')
    print(f'Core: {core}, {CORES[core]["what"]}; flags: {CORES[core]["flags"]} {DEFINES}; '
          f'link: -T tools/tricore/testboard.x {" ".join(WRAPS)}, tools/tricore/sys.c and '
          f'tools/msp430/tmpfile.c')
    print('QEMU: ' + ' '.join(qemu_command(core, 'ELF', 'SOCKET')))
    pins, problems = read_pins()
    os.makedirs(OUT, exist_ok=True)
    all_diffs = list(problems)
    try:
        objs = support(core, OUT)
        line, controls = probe(core, OUT, objs)
        print(line)
        print(f'controls: {controls}')
        found = loops(core, OUT, objs)
        print(found)
        print(f'::notice title={TITLE} {core} probe::{line}; controls: {controls}; {found}')
        env = environment(core, objs)
        for build in builds:
            line, diffs, _ = leg(core, build, OUT, env, pins)
            print(f'::notice title={TITLE} {core} {build}::{line}')
            all_diffs += diffs
    except RuntimeError as e:
        print(f'::error title={TITLE} {core}::{e}')
        return 1
    if all_diffs and ENFORCE and not report_only:
        print(f'::error title={TITLE} {core}::{len(all_diffs)} difference(s) from '
              f'tools/tricore/pins.txt')
        return 1
    if all_diffs:
        print(f'REPORT-ONLY: {len(all_diffs)} difference(s) from the pins, not failing '
              f'({"--report-only" if report_only else "ENFORCE is off"})')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
