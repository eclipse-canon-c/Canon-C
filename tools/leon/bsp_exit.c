/*
 * tools/leon/bsp_exit.c -- a test's exit status in Gaisler's own board
 * support package (tools/leon/leon.py --bsp, VERIFY-272).
 *
 * With --bsp, BCC2's start files, trap table, system calls and console run
 * the test, in place of start.S and sys.c, and BCC2's _exit ends the run;
 * QEMU's leon3_generic then stops by itself, its own status 0 whatever the
 * program's (VERIFY-270's probe). Linked with -Wl,--wrap=_exit, this writes
 * "canon-leon exit N" on a line of its own first, as sys.c's _exit does,
 * which tools/leon/qemu.sh turns into the exit status, and then calls
 * BCC2's _exit. It writes with write(), not stdio: exit() has flushed and
 * closed the streams before it calls _exit.
 */
#include <stddef.h>
#include <unistd.h>

void __real__exit(int status) __attribute__((noreturn));
void __wrap__exit(int status) __attribute__((noreturn));

void __wrap__exit(int status)
{
    static const char mark[] = "\ncanon-leon exit ";
    char line[sizeof mark + 13];
    char digits[12];
    unsigned int n = status < 0 ? 0u - (unsigned int)status : (unsigned int)status;
    size_t len;
    int i = 0;

    for (len = 0; len < sizeof mark - 1; len++)
        line[len] = mark[len];
    if (status < 0)
        line[len++] = '-';
    do {
        digits[i++] = (char)('0' + n % 10u);
        n /= 10u;
    } while (n != 0u);
    while (i > 0)
        line[len++] = digits[--i];
    line[len++] = '\n';
    (void)write(1, line, len);
    __real__exit(status);
}
