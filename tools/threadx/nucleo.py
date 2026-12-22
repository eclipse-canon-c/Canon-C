#!/usr/bin/env python3
"""nucleo.py -- Canon-C's ThreadX programs on the author's NUCLEO-F446RE
(VERIFY-324): what the board is to adapter.py, and the script the author
runs on it.

    python3 tools/threadx/nucleo.py DIR
    python3 tools/threadx/nucleo.py --qemu DIR

The board: an STM32F446RE, a Cortex-M4F with FPv4-SP-D16, 512 KiB of flash
at 0x08000000 and 128 KiB of RAM at 0x20000000, given to
tools/cortexm/cortexm.ld by its __canon_flash symbols; its processor runs
at reset from the 16 MHz HSI, which ThreadX's tick counts
(tools/threadx/cortex_m.c's CANON_THREADX_CLOCK_HZ). The programs are
linked as under QEMU otherwise (tools/cortexm/startup.c, newlib and its
semihosting library) and print by semihosting: the board runs them with
its debugger attached, by OpenOCD.

DIR holds what 20 · ThreadX's adapter-cortex-m (m4) job builds for the
board and attaches to its run as the artifact threadx-nucleo-f446re
(tools/threadx/adapter.py): the four programs, adapter_test-contracts.elf,
adapter_test-norequire.elf, failed_check.elf and producer_consumer.elf;
beside each, its .out, what it printed in that job under QEMU's
netduinoplus2, an STM32F405 with the same memory at the same addresses;
and SHA256SUMS, of the eight.

The script checks the eight against SHA256SUMS, then runs each program, in
a new empty directory:

    openocd -f board/st_nucleo_f4.cfg -c "gdb_port disabled" \\
        -c "tcl_port disabled" -c "telnet_port disabled" \\
        -c "program PROGRAM.elf verify" -c "arm semihosting enable" \\
        -c "reset run"

OpenOCD writes the program to the board's flash and checks it, enables
semihosting, resets the board, which starts at its 16 MHz, and runs it.
What the program prints is OpenOCD's standard output; OpenOCD's own
messages, its standard error. With no debugger connected, OpenOCD exits
when the program does. OpenOCD 0.12.0 offers no :semihosting-features, so
newlib reports each exit as a normal one, which OpenOCD exits 0 for,
whatever the program's status: what the program prints carries its
verdict. A program is as expected if it printed its .out, line for line,
took no fault (startup.c's "FAULT:" line on its standard error), and
OpenOCD exited 0, within 300 s. --qemu runs each on QEMU's netduinoplus2
instead, as CI does, its exit status the program's.

It prints a short report, to be pasted as it is: the tools' versions, the
board as OpenOCD finds it, and for each program its SHA-256, its verdict,
the SHA-256 and the lines of what it printed, and its time. Each
program's whole output is kept in DIR/board/ (DIR/qemu/ with --qemu). The
report holds no path of the computer it ran on.

Needs Python 3, OpenOCD (Ubuntu's openocd package, 0.12.0) and the board
on USB, its ST-LINK's driver as the openocd package installs it; or, with
--qemu, qemu-system-arm.
"""
import hashlib
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'cortexm'))
import cortexm  # noqa: E402

# The board, as adapter.py links its programs.
CLOCK_HZ = 16000000                     # the HSI, the processor's clock at reset
MEMORY = (('__canon_flash', 0x08000000), ('__canon_flash_size', 0x80000),
          ('__canon_ram', 0x20000000), ('__canon_ram_size', 0x20000))
LINK = [f'-Wl,--defsym={name}={value:#x}' for name, value in MEMORY]
DEFINES = [f'-DCANON_THREADX_CLOCK_HZ={CLOCK_HZ}UL']
PROGRAMS = ('adapter_test-contracts', 'adapter_test-norequire', 'failed_check',
            'producer_consumer')
ARTIFACT = 'threadx-nucleo-f446re'
SUMS = 'SHA256SUMS'
QEMU = ['qemu-system-arm', '-M', 'netduinoplus2'] + cortexm.SEMIHOSTING   # then the ELF
OPENOCD = ['openocd', '-f', 'board/st_nucleo_f4.cfg', '-c', 'gdb_port disabled',
           '-c', 'tcl_port disabled', '-c', 'telnet_port disabled']
LIMIT = 300          # seconds a program
SHOWN = 10           # differing lines shown


def sha256(path):
    with open(path, 'rb') as f:
        return hashlib.sha256(f.read()).hexdigest()


def sums_text(directory):
    """SHA256SUMS for the programs and their .out files, as sha256sum
    writes it."""
    names = sorted(f'{p}{ext}' for p in PROGRAMS for ext in ('.elf', '.out'))
    return ''.join(f'{sha256(os.path.join(directory, n))}  {n}\n' for n in names)


def first_line(cmd):
    try:
        r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=60)
    except (OSError, subprocess.TimeoutExpired) as e:
        return f'{cmd[0]}: not run ({e.__class__.__name__})'
    lines = r.stdout.decode(errors='replace').splitlines()
    return lines[0].strip() if lines else f'{cmd[0]}: no output'


class Report:
    def __init__(self, directory):
        self.hide = [(os.path.abspath(directory), 'DIR'),
                     (os.path.expanduser('~'), '~')]

    def clean(self, text):
        for path, name in self.hide:
            if path and path != '/':
                text = text.replace(path, name)
        return text

    def say(self, text=''):
        print(self.clean(text), flush=True)


def board_facts(err):
    """What OpenOCD's messages say of the board."""
    facts = []
    for pattern in (r'device id = (0x[0-9a-fA-F]+)', r'flash size = (\d+ ?[kKmM]i?B)',
                    r'(Cortex-M\d+ r\d+p\d+) processor detected'):
        found = re.search(pattern, err)
        facts.append(found.group(1) if found else '?')
    return f'device id {facts[0]}, flash size {facts[1]}, {facts[2]}'


def run_program(directory, name, qemu, results):
    """(status, stdout, stderr, seconds), the status None if the limit
    stopped it."""
    work = tempfile.mkdtemp(prefix='canon-nucleo-')
    try:
        shutil.copy(os.path.join(directory, name + '.elf'), os.path.join(work, name + '.elf'))
        if qemu:
            cmd = QEMU + [name + '.elf']
        else:
            cmd = OPENOCD + ['-c', f'program {name}.elf verify', '-c', 'arm semihosting enable',
                             '-c', 'reset run']
        start = time.monotonic()
        try:
            proc = subprocess.run(cmd, cwd=work, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                  timeout=LIMIT)
            status, out, err = proc.returncode, proc.stdout, proc.stderr
        except subprocess.TimeoutExpired as e:
            status, out, err = None, e.stdout or b'', e.stderr or b''
        seconds = time.monotonic() - start
    finally:
        shutil.rmtree(work, ignore_errors=True)
    for data, ext in ((out, '.stdout'), (err, '.stderr')):
        with open(os.path.join(results, name + ext), 'wb') as f:
            f.write(data)
    return status, out, err.decode(errors='replace'), seconds


def main(argv):
    qemu = argv[:1] == ['--qemu']
    args = argv[1:] if qemu else argv
    if len(args) != 1 or not os.path.isdir(args[0]):
        print(__doc__)
        return 2
    directory = args[0]
    report = Report(directory)
    where = "QEMU's netduinoplus2, an STM32F405" if qemu else 'the NUCLEO-F446RE'
    report.say(f"nucleo.py (VERIFY-324): Canon-C's ThreadX programs on {where}")
    tool = first_line((QEMU[:1] + ['--version']) if qemu else ['openocd', '--version'])
    report.say(f'tools: Python {platform.python_version()}; {tool}')
    try:
        with open(os.path.join(directory, SUMS)) as f:
            given = f.read()
        found = sums_text(directory)
    except OSError as e:
        report.say(f'files: {e.__class__.__name__}: {os.path.basename(str(e.filename))}')
        return 1
    if given != found:
        report.say(f'files: not as {SUMS} gives them; nothing run')
        return 1
    report.say(f'files: the {2 * len(PROGRAMS)} as {SUMS} gives them')
    results = os.path.join(directory, 'qemu' if qemu else 'board')
    os.makedirs(results, exist_ok=True)
    passed = 0
    board = None
    for name in PROGRAMS:
        status, out, err, seconds = run_program(directory, name, qemu, results)
        with open(os.path.join(directory, name + '.out'), 'rb') as f:
            expected = f.read()
        if not qemu:
            facts = board_facts(err)
            if facts != board:
                report.say(f'board: {facts}')
                board = facts
        fault = 'FAULT:' in err
        ok = status == 0 and out == expected and not fault
        passed += ok
        runner = 'QEMU' if qemu else 'OpenOCD'
        verdict = 'as under QEMU' if out == expected else 'NOT as under QEMU'
        lines = len(out.splitlines())
        report.say(f'{name}.elf {sha256(os.path.join(directory, name + ".elf"))}: {verdict}, '
                   f'{lines} line{"" if lines == 1 else "s"}, '
                   f'sha256 {hashlib.sha256(out).hexdigest()}; '
                   f'{runner} exit {status}' + ('; a fault' if fault else '')
                   + f'; {seconds:.1f} s')
        if not ok:
            got = out.decode(errors='replace').splitlines()
            want = expected.decode(errors='replace').splitlines()
            shown = 0
            for i in range(max(len(got), len(want))):
                a = got[i] if i < len(got) else '(none)'
                b = want[i] if i < len(want) else '(none)'
                if a != b and shown < SHOWN:
                    report.say(f'  line {i + 1}: printed "{a}", expected "{b}"')
                    shown += 1
            for line in err.splitlines()[-15:]:
                report.say(f'  {runner}: {line}')
    summary = (f'{passed} of {len(PROGRAMS)} as expected on {where}: each printed its .out, '
               f'line for line, took no fault, and {"QEMU" if qemu else "OpenOCD"} exited 0')
    report.say(f'nucleo.py: {summary}')
    if os.environ.get('GITHUB_ACTIONS') == 'true':
        print(f'::notice title=threadx nucleo.py{" --qemu" if qemu else ""}::{summary}',
              flush=True)
    return 0 if passed == len(PROGRAMS) else 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
