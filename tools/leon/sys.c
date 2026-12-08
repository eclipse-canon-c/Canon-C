/*
 * sys.c -- newlib's system calls for the tests on SPARC
 * (tools/leon/leon.py): LEON3 under QEMU's leon3_generic (VERIFY-207), and
 * ERC32 under GDB's simulator of it, built with -DCANON_ERC32
 * (VERIFY-208). newlib for sparc-elf calls them by their POSIX names,
 * write and the rest, where other ports call _write; _exit keeps its
 * underscore.
 *
 * The output goes to LEON3's first APBUART, at 0x80000100, or to ERC32's
 * UART A, in the MEC, at 0x01f800e0, which the simulator carries to its
 * standard output; there is no input and no file system, so that a file
 * cannot be opened (ENOSYS). The heap runs from the end of the program to
 * 1 MB below the top of RAM, where the stack is. _exit writes
 * "canon-leon exit N" on a line of its own, which tools/leon/qemu.sh and
 * sis.sh turn into the exit status, and stops the run (start.S).
 */
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/types.h>

#if defined(CANON_ERC32)
#define UART_DATA ((volatile uint32_t *)0x01f800e0u)  /* the MEC's UART A */
#else
#define UART_DATA ((volatile uint32_t *)0x80000100u)  /* the first APBUART */
#endif

extern char end[];
extern char __stack_top[];
extern unsigned long __bss_start[];
extern unsigned long __bss_end[];
extern int main(void);
extern void __libc_init_array(void);
extern void canon_leon_halt(void) __attribute__((noreturn));

void canon_leon_main(void);
void _init(void);
void _fini(void);
int write(int fd, const void *buf, size_t len);
int read(int fd, void *buf, size_t len);
int close(int fd);
off_t lseek(int fd, off_t offset, int whence);
int isatty(int fd);
int open(const char *path, int flags, ...);
int unlink(const char *path);
int link(const char *from, const char *to);
int kill(pid_t pid, int sig);
pid_t getpid(void);
void *sbrk(ptrdiff_t increment);
void _exit(int status);

/* newlib's constructors and destructors call _init and _fini, which the
 * start files it is linked without would give. */
void _init(void) {}
void _fini(void) {}

static void put(char c)
{
    *UART_DATA = (uint32_t)(unsigned char)c;
}

int write(int fd, const void *buf, size_t len)
{
    const char *p = buf;
    size_t i;

    if (fd != 1 && fd != 2) {
        errno = EBADF;
        return -1;
    }
    for (i = 0; i < len; i++)
        put(p[i]);
    return (int)len;
}

int read(int fd, void *buf, size_t len)
{
    (void)fd;
    (void)buf;
    (void)len;
    return 0;
}

int close(int fd)
{
    (void)fd;
    errno = EBADF;
    return -1;
}

off_t lseek(int fd, off_t offset, int whence)
{
    (void)fd;
    (void)offset;
    (void)whence;
    errno = ESPIPE;
    return (off_t)-1;
}

int fstat(int fd, struct stat *st)
{
    (void)fd;
    st->st_mode = S_IFCHR;
    return 0;
}

int isatty(int fd)
{
    return fd >= 0 && fd <= 2;
}

int open(const char *path, int flags, ...)
{
    (void)path;
    (void)flags;
    errno = ENOSYS;
    return -1;
}

int unlink(const char *path)
{
    (void)path;
    errno = ENOSYS;
    return -1;
}

int link(const char *from, const char *to)
{
    (void)from;
    (void)to;
    errno = ENOSYS;
    return -1;
}

int kill(pid_t pid, int sig)
{
    (void)pid;
    (void)sig;
    errno = EINVAL;
    return -1;
}

pid_t getpid(void)
{
    return 1;
}

clock_t times(struct tms *t)
{
    (void)t;
    errno = ENOSYS;
    return (clock_t)-1;
}

int stat(const char *path, struct stat *st)
{
    (void)path;
    (void)st;
    errno = ENOSYS;
    return -1;
}

int gettimeofday(struct timeval *tv, void *tz)
{
    (void)tv;
    (void)tz;
    errno = ENOSYS;
    return -1;
}

void *sbrk(ptrdiff_t increment)
{
    static uintptr_t brk;
    uintptr_t start = (uintptr_t)end;
    uintptr_t limit = (uintptr_t)__stack_top - 0x100000u;
    uintptr_t old;

    if (brk == 0u)
        brk = start;
    old = brk;
    if ((increment > 0 && (uintptr_t)increment > limit - brk)
        || (increment < 0 && (uintptr_t)-increment > brk - start)) {
        errno = ENOMEM;
        return (void *)-1;
    }
    brk += (uintptr_t)increment;
    return (void *)old;
}

void _exit(int status)
{
    static const char mark[] = "\ncanon-leon exit ";
    char digits[12];
    unsigned int n = status < 0 ? 0u - (unsigned int)status : (unsigned int)status;
    int i = 0;
    const char *p;

    for (p = mark; *p; p++)
        put(*p);
    if (status < 0)
        put('-');
    do {
        digits[i++] = (char)('0' + n % 10u);
        n /= 10u;
    } while (n != 0u);
    while (i > 0)
        put(digits[--i]);
    put('\n');
    canon_leon_halt();
}

/* From start.S, with the stack and the traps set up: .bss zeroed, the
 * constructors run, and main's status to exit. */
void canon_leon_main(void)
{
    unsigned long *w;

    for (w = __bss_start; w < __bss_end; w++)
        *w = 0;
    __libc_init_array();
    exit(main());
}
