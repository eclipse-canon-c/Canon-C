/*
 * sys.c -- picolibc's standard streams and system calls for the tests on
 * ESP8266's core, the LX106, under QEMU's sim machine
 * (tools/xtensa/xtensa.py, VERIFY-210).
 *
 * They go through QEMU's semihosting of Xtensa: SIMCALL, the call's number
 * in a2 and its arguments in a3 to a5, the result in a2 and errno in a3,
 * which QEMU 8.2 carries out on the host when it is given -semihosting
 * (target/xtensa/xtensa-semi.c): exit, read, write, open, close and lseek,
 * and nothing more. So unlink, fstat and stat fail with ENOSYS, and
 * remove() with them; times and gettimeofday too. QEMU hands open's flags
 * to the host's open as they come: picolibc's O_EXCL, 0x800, is Linux's
 * 0x80, its others Linux's own. Standard input, output and error are one
 * stream, unbuffered, each character a call; the input is empty.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/times.h>
#include <unistd.h>

enum { SYS_EXIT = 1, SYS_READ = 3, SYS_WRITE = 4, SYS_OPEN = 5, SYS_CLOSE = 6, SYS_LSEEK = 19 };

#define HOST_O_EXCL 0x80        /* Linux's */

void canon_xtensa_fault(unsigned long cause, unsigned long epc, unsigned long vaddr)
    __attribute__((noreturn));

/* Not inlined: the registers are set from the arguments, and nothing else
 * runs, before the call. */
static __attribute__((noinline)) long simcall(long n, long a, long b, long c)
{
    register long r2 __asm__("a2") = n;
    register long r3 __asm__("a3") = a;
    register long r4 __asm__("a4") = b;
    register long r5 __asm__("a5") = c;

    __asm__ volatile ("simcall" : "+r"(r2), "+r"(r3) : "r"(r4), "r"(r5) : "memory");
    if (r2 == -1)
        errno = (int)r3;
    return r2;
}

static int canon_putc(char c, FILE *f)
{
    (void)f;
    simcall(SYS_WRITE, 1, (long)(uintptr_t)&c, 1);
    return (unsigned char)c;
}

static int canon_getc(FILE *f)
{
    (void)f;
    return EOF;
}

static FILE canon_stdio = FDEV_SETUP_STREAM(canon_putc, canon_getc, NULL, _FDEV_SETUP_RW);
FILE *const stdin = &canon_stdio;
FILE *const stdout = &canon_stdio;
FILE *const stderr = &canon_stdio;

ssize_t write(int fd, const void *buf, size_t n)
{
    return simcall(SYS_WRITE, fd, (long)(uintptr_t)buf, (long)n);
}

ssize_t read(int fd, void *buf, size_t n)
{
    return simcall(SYS_READ, fd, (long)(uintptr_t)buf, (long)n);
}

int open(const char *path, int flags, ...)
{
    va_list ap;
    int mode = 0;
    int host = flags & (O_ACCMODE | O_APPEND | O_CREAT | O_TRUNC);

    va_start(ap, flags);
    if (flags & O_CREAT)
        mode = va_arg(ap, int);
    va_end(ap);
    if (flags & O_EXCL)
        host |= HOST_O_EXCL;
    return (int)simcall(SYS_OPEN, (long)(uintptr_t)path, host, mode);
}

int close(int fd)
{
    if (fd >= 0 && fd <= 2)
        return 0;
    return (int)simcall(SYS_CLOSE, fd, 0, 0);
}

off_t lseek(int fd, off_t offset, int whence)
{
    return (off_t)simcall(SYS_LSEEK, fd, (long)offset, whence);
}

int unlink(const char *path)
{
    (void)path;
    errno = ENOSYS;
    return -1;
}

int fstat(int fd, struct stat *st)
{
    (void)fd;
    (void)st;
    errno = ENOSYS;
    return -1;
}

int stat(const char *path, struct stat *st)
{
    (void)path;
    (void)st;
    errno = ENOSYS;
    return -1;
}

clock_t times(struct tms *t)
{
    (void)t;
    errno = ENOSYS;
    return (clock_t)-1;
}

int gettimeofday(struct timeval *tv, void *tz)
{
    (void)tv;
    (void)tz;
    errno = ENOSYS;
    return -1;
}

void _exit(int status)
{
    simcall(SYS_EXIT, status, 0, 0);
    for (;;)
        ;
}

static void put(const char *s)
{
    simcall(SYS_WRITE, 1, (long)(uintptr_t)s, (long)strlen(s));
}

static void put_hex(unsigned long v)
{
    char b[9];
    int i;

    for (i = 7; i >= 0; i--) {
        b[i] = "0123456789abcdef"[v & 15u];
        v >>= 4;
    }
    b[8] = '\0';
    put(b);
}

/* From start.S's vectors: the exception's cause (EXCCAUSE: 9 an unaligned
 * load or store, 0 an illegal instruction, 6 a division by zero), EPC1 and
 * EXCVADDR; exit status 70. */
void canon_xtensa_fault(unsigned long cause, unsigned long epc, unsigned long vaddr)
{
    char digits[3];

    cause &= 63u;
    digits[0] = (char)('0' + cause / 10u);
    digits[1] = (char)('0' + cause % 10u);
    digits[2] = '\0';
    put("\ncanon-xtensa: exception ");
    put(digits[0] == '0' ? digits + 1 : digits);
    put(" at 0x");
    put_hex(epc);
    put(", address 0x");
    put_hex(vaddr);
    put("\n");
    simcall(SYS_EXIT, 70, 0, 0);
    for (;;)
        ;
}
