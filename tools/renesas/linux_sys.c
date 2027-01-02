/*
 * linux_sys.c -- newlib's system calls for a bare-metal program that runs
 * under QEMU's Linux user mode (VERIFY-448): PowerPC's 405 and the ColdFire
 * cores, which QEMU models there, and whose GCC, powerpc-eabi and m68k-elf,
 * has newlib and no Linux.
 *
 * A call goes to QEMU as Linux takes it on the processor: SC on PowerPC, its
 * number in r0, its arguments in r3 to r5, an error told by CR0's summary
 * overflow; TRAP #0 on the 68000 family, its number in d0, its arguments in
 * d1 to d3, an error a result between -4095 and -1. The two have the same
 * numbers for the calls made here. newlib calls them by their POSIX names on
 * both, and _exit with its underscore. open's flags are Linux's own, which
 * newlib numbers otherwise. The heap is a part of the program, as it is on
 * a board. Standard input, output and error are terminals for newlib, which
 * then writes them line by line. rename is Linux's too: newlib leaves it to
 * the board for the 68000 family, and for PowerPC makes it of link and
 * unlink, which never replace a file (VERIFY-450).
 */
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/types.h>

enum {
    LINUX_EXIT = 1, LINUX_READ = 3, LINUX_WRITE = 4, LINUX_OPEN = 5, LINUX_CLOSE = 6,
    LINUX_UNLINK = 10, LINUX_LSEEK = 19, LINUX_GETPID = 20, LINUX_KILL = 37,
    LINUX_RENAME = 38, LINUX_GETTIMEOFDAY = 78
};
enum {   /* Linux's open flags, on both */
    LINUX_O_CREAT = 0x40, LINUX_O_EXCL = 0x80, LINUX_O_TRUNC = 0x200, LINUX_O_APPEND = 0x400
};
enum { CANON_HEAP_BYTES = 8 * 1024 * 1024 };

void canon_linux_main(void) __attribute__((noreturn));
int write(int fd, const void *buf, size_t len);
int read(int fd, void *buf, size_t len);
int close(int fd);
off_t lseek(int fd, off_t offset, int whence);
int fstat(int fd, struct stat *st);
int isatty(int fd);
int open(const char *path, int flags, ...);
int unlink(const char *path);
int rename(const char *from, const char *to);
int kill(pid_t pid, int sig);
pid_t getpid(void);
void *sbrk(ptrdiff_t increment);
clock_t times(struct tms *t);
int gettimeofday(struct timeval *tv, void *tz);
void _exit(int status) __attribute__((noreturn));
void _init(void);
void _fini(void);
extern int main(void);
extern void exit(int status) __attribute__((noreturn));
extern void __libc_init_array(void);

/* newlib's arrays of constructors and destructors call these two, which the
 * start files that are not linked would give. */
void _init(void) {}
void _fini(void) {}

/* The result of the call, or -1 and errno. The registers are read before
 * errno, which is a call of newlib's and may use them. */
static __attribute__((noinline)) long linux_call(long number, long a, long b, long c)
{
    long result;
    int error;

#if defined(__PPC__) || defined(__powerpc__)
    register long r0 __asm__("r0") = number;
    register long r3 __asm__("r3") = a;
    register long r4 __asm__("r4") = b;
    register long r5 __asm__("r5") = c;

    __asm__ volatile ("sc\n\tmfcr %0"
                      : "+r"(r0), "+r"(r3), "+r"(r4), "+r"(r5)
                      :
                      : "r6", "r7", "r8", "r9", "r10", "r11", "r12", "cr0", "ctr", "memory");
    result = r3;
    error = ((r0 & 0x10000000) != 0) ? (int)result : 0;     /* CR0's summary overflow */
#elif defined(__m68k__)
    register long d0 __asm__("d0") = number;
    register long d1 __asm__("d1") = a;
    register long d2 __asm__("d2") = b;
    register long d3 __asm__("d3") = c;

    __asm__ volatile ("trap #0" : "+d"(d0) : "d"(d1), "d"(d2), "d"(d3) : "memory");
    result = d0;
    error = (result < 0 && result >= -4095) ? (int)-result : 0;
#else
#error "linux_sys.c: PowerPC or the 68000 family"
#endif
    if (error != 0) {
        errno = error;
        return -1;
    }
    return result;
}

int write(int fd, const void *buf, size_t len)
{
    return (int)linux_call(LINUX_WRITE, fd, (long)(uintptr_t)buf, (long)len);
}

int read(int fd, void *buf, size_t len)
{
    return (int)linux_call(LINUX_READ, fd, (long)(uintptr_t)buf, (long)len);
}

int close(int fd)
{
    return (int)linux_call(LINUX_CLOSE, fd, 0, 0);
}

off_t lseek(int fd, off_t offset, int whence)
{
    return (off_t)linux_call(LINUX_LSEEK, fd, (long)offset, whence);
}

int isatty(int fd)
{
    return fd >= 0 && fd <= 2;
}

int fstat(int fd, struct stat *st)
{
    static const struct stat none;

    *st = none;
    st->st_mode = isatty(fd) ? S_IFCHR : S_IFREG;
    st->st_blksize = 1024;
    return 0;
}

int open(const char *path, int flags, ...)
{
    long ours = flags & O_ACCMODE;
    long mode = 0;

    if ((flags & O_CREAT) != 0) {
        va_list ap;

        va_start(ap, flags);
        mode = va_arg(ap, int);
        va_end(ap);
        ours |= LINUX_O_CREAT;
    }
    ours |= ((flags & O_EXCL) != 0) ? LINUX_O_EXCL : 0;
    ours |= ((flags & O_TRUNC) != 0) ? LINUX_O_TRUNC : 0;
    ours |= ((flags & O_APPEND) != 0) ? LINUX_O_APPEND : 0;
    return (int)linux_call(LINUX_OPEN, (long)(uintptr_t)path, ours, mode);
}

int unlink(const char *path)
{
    return (int)linux_call(LINUX_UNLINK, (long)(uintptr_t)path, 0, 0);
}

int rename(const char *from, const char *to)
{
    return (int)linux_call(LINUX_RENAME, (long)(uintptr_t)from, (long)(uintptr_t)to, 0);
}

int kill(pid_t pid, int sig)
{
    return (int)linux_call(LINUX_KILL, pid, sig, 0);
}

pid_t getpid(void)
{
    return (pid_t)linux_call(LINUX_GETPID, 0, 0, 0);
}

int gettimeofday(struct timeval *tv, void *tz)
{
    long both[2] = {0, 0};          /* Linux's, two words of 32 bits */
    long r = linux_call(LINUX_GETTIMEOFDAY, (long)(uintptr_t)both, 0, 0);

    (void)tz;
    tv->tv_sec = both[0];
    tv->tv_usec = both[1];
    return (int)r;
}

clock_t times(struct tms *t)
{
    (void)t;
    errno = ENOSYS;
    return (clock_t)-1;
}

void *sbrk(ptrdiff_t increment)
{
    static union { char bytes[CANON_HEAP_BYTES]; long long word; double real; } heap;
    static size_t used;
    char *at = heap.bytes + used;

    if (increment > 0 ? (size_t)increment > sizeof heap.bytes - used
                      : (size_t)-increment > used) {
        errno = ENOMEM;
        return (void *)-1;
    }
    used = (size_t)((ptrdiff_t)used + increment);
    return at;
}

void _exit(int status)
{
    for (;;)
        (void)linux_call(LINUX_EXIT, status, 0, 0);
}

/* What the start file calls, on the stack that Linux gives. */
void canon_linux_main(void)
{
    __libc_init_array();
    exit(main());
}
