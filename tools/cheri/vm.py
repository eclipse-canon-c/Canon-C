#!/usr/bin/env python3
"""VERIFY-300: run Canon-C's tests in CheriBSD, under QEMU-CHERI, in
Cambridge's CHERI SDK image; enforced since VERIFY-302.

Starts the command it is given, which boots the image's CheriBSD VM with
its console on the terminal (since VERIFY-301 the QEMU command
cheribuild.py run-riscv64-purecap --pretend prints: tools/cheri/run-tests.sh),
under a pseudo-terminal; waits for the login prompt and logs in as root,
as Cambridge's CHERI FAQ says to; prints `uname -a`; fetches the tests'
archive from the HTTP server the job runs in the container, which the VM
reaches at 10.0.2.2 through QEMU's user network, trying up to six times
(VERIFY-301); runs its run.sh, which
runs each test and prints "CANON-RESULT <test> <status>"; prints each
result, the summary, and a notice; and powers the VM off. It exits 0
only if CHERI_TESTS_EXPECTED tests ran and each passed, and 1 otherwise
(VERIFY-302; until then it exited 0 whatever happened). Python's standard
library only.

    vm.py [--] command...

    CHERI_TESTS_URL     the archive (default http://10.0.2.2:8000/tests.tar)
    CHERI_CONSOLE_LOG   where the console's output is kept (default console.log)
    CHERI_BOOT_TIMEOUT  seconds to wait for the login prompt (default 1500)
    CHERI_RUN_TIMEOUT   seconds to wait for the tests (default 3600)
    CHERI_TESTS_EXPECTED  how many tests the archive holds
"""
import os
import pty
import re
import select
import signal
import sys
import time

URL = os.environ.get("CHERI_TESTS_URL", "http://10.0.2.2:8000/tests.tar")
LOG_PATH = os.environ.get("CHERI_CONSOLE_LOG", "console.log")
BOOT_TIMEOUT = int(os.environ.get("CHERI_BOOT_TIMEOUT", "1500"))
RUN_TIMEOUT = int(os.environ.get("CHERI_RUN_TIMEOUT", "3600"))
EXPECTED = int(os.environ.get("CHERI_TESTS_EXPECTED", "0"))


class Console:
    """The VM's console, through a pseudo-terminal."""

    def __init__(self, cmd):
        self.log = open(LOG_PATH, "wb")
        self.pending = b""
        self.eof = False
        self.pid, self.fd = pty.fork()
        if self.pid == 0:
            try:
                os.execvp(cmd[0], cmd)
            finally:
                os._exit(127)

    def send(self, text):
        os.write(self.fd, text.encode() + b"\r")

    def until(self, pattern, timeout):
        """Read until pattern; return (text read, match), or (text, None)."""
        rx = re.compile(pattern)
        deadline = time.monotonic() + timeout
        while True:
            text = self.pending.decode("utf-8", "replace")
            m = rx.search(text)
            if m:
                cut = len(text[:m.end()].encode("utf-8", "replace"))
                self.pending = self.pending[cut:]
                return text[:m.end()], m
            left = deadline - time.monotonic()
            if left <= 0 or self.eof:
                self.pending = b""
                return text, None
            ready, _, _ = select.select([self.fd], [], [], min(left, 5.0))
            if not ready:
                continue
            try:
                data = os.read(self.fd, 65536)
            except OSError:
                data = b""
            if not data:
                self.eof = True
                continue
            self.log.write(data)
            self.log.flush()
            self.pending += data

    def stop(self):
        try:
            os.kill(self.pid, signal.SIGTERM)
        except OSError:
            pass


def tail(text, n=25):
    lines = [l.rstrip("\r") for l in text.splitlines() if l.strip()]
    return "\n".join("  | " + l[:200] for l in lines[-n:])


def notice(message):
    if os.environ.get("GITHUB_ACTIONS"):
        print("::notice title=cheri-run::" + message.replace("\n", " "))


def main(argv):
    cmd = argv[1:]
    if cmd and cmd[0] == "--":
        cmd = cmd[1:]
    if not cmd:
        print("usage: vm.py [--] command...")
        return 2
    start = time.monotonic()
    con = Console(cmd)
    text, m = con.until(r"login:", BOOT_TIMEOUT)
    if not m:
        why = ("the console closed after %.0f s" % (time.monotonic() - start)) if con.eof \
            else ("none in %d s" % BOOT_TIMEOUT)
        print("vm: no login prompt: %s" % why)
        print(tail(text))
        notice("no login prompt: %s" % why)
        con.stop()
        return 1
    boot = time.monotonic() - start
    print("vm: login prompt after %.0f s" % boot)
    con.send("root")
    # The marker, typed as CANON-READ""Y, is printed as CANON-READY: only
    # the shell's output matches, in sh and csh alike.
    ready = None
    for _ in range(12):
        time.sleep(5)
        con.send('echo CANON-READ""Y')
        text, ready = con.until(r"CANON-READY", 10)
        if ready:
            break
    if not ready:
        print("vm: no shell after logging in as root")
        print(tail(text))
        notice("login prompt after %.0f s; no shell as root" % boot)
        con.stop()
        return 1
    con.send('uname -a; echo CANON-UNAM""E')
    text, m = con.until(r"CANON-UNAME", 60)
    uname = ""
    for line in text.splitlines():
        if "CheriBSD" in line or "FreeBSD" in line:
            if "uname" not in line:
                uname = line.strip()
    print("vm: uname: %s" % (uname or "?"))
    # VERIFY-301: up to six tries, each of at most 30 s, 10 s apart, in sh
    # whatever root's shell, in case the network is not yet up at login.
    con.send("cd /tmp && sh -c 'for i in 1 2 3 4 5 6; do fetch -q -T 30 %s && exit 0; sleep 10; done; exit 1'"
             ' && tar xf tests.tar && echo CANON-FETC""HED || echo CANON-NOFETC""H' % URL)
    text, m = con.until(r"CANON-FETCHED|CANON-NOFETCH", 900)
    if not m or m.group(0) != "CANON-FETCHED":
        print("vm: the tests were not fetched from %s" % URL)
        print(tail(text))
        notice("login prompt after %.0f s; %s; the tests not fetched" % (boot, uname or "uname ?"))
        con.send("poweroff")
        con.until(r"(?!)", 120)
        con.stop()
        return 1
    print("vm: fetched the tests")
    con.send("sh /tmp/tests/run.sh")
    text, m = con.until(r"CANON-ALL-DONE", RUN_TIMEOUT)
    results = re.findall(r"CANON-RESULT (\S+) (\d+)", text)
    for line in text.splitlines():
        if line.startswith("CANON-LOG "):
            print("vm: " + line.rstrip("\r")[len("CANON-LOG "):][:300])
    for name, status in results:
        print("vm: %s: status %s" % (name, status))
    failed = [(n, s) for n, s in results if s != "0"]
    summary = "%d run, %d passed, %d failed%s" % (
        len(results), len(results) - len(failed), len(failed),
        (": " + ", ".join("%s (%s)" % f for f in failed)) if failed else "")
    if not m:
        summary += "; the run did not end in %d s" % RUN_TIMEOUT
    if len(results) != EXPECTED:
        summary += "; %d result(s), not the %d tests the archive holds" % (len(results), EXPECTED)
    summary += "; login prompt after %.0f s; %s" % (boot, uname or "uname ?")
    print("vm: " + summary)
    notice(summary)
    con.send("poweroff")
    con.until(r"(?!)", 180)
    con.stop()
    return 0 if (m and not failed and len(results) == EXPECTED) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
