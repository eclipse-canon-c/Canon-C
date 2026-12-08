/*
 * sys.c -- newlib's system calls for the tests on MIPS under QEMU's malta
 * (tools/mips/mips.py, VERIFY-209). newlib for mips-elf calls them by
 * their POSIX names, write and the rest; _exit keeps its underscore.
 *
 * They go through QEMU's semihosting of MIPS, UHI: SDBBP 1, the operation
 * in $25, its arguments in $4 to $6, the result in $2 and errno in $3,
 * which QEMU 8.2 carries out on the host when it is given -semihosting.
 * The instruction is written as its word, which MIPS I's assembler does
 * not know. The output goes to QEMU's own; a file is the host's, opened
 * where the test runs; _exit's status is QEMU's. QEMU 8.2's UHI has no
 * link, which its list names but it does not carry out, an operation it
 * does not know stopping QEMU itself: link fails here with ENOSYS, and
 * rename with it, which newlib makes of link and unlink. Nor has it a
 * clock: times and gettimeofday fail with ENOSYS. Standard input, output
 * and error are terminals, which newlib's output then buffers by line,
 * and are not closed. The heap runs from the end of the program to 1 MB
 * below the top of RAM, where the stack is.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/types.h>

enum {
    UHI_EXIT = 1, UHI_OPEN = 2, UHI_CLOSE = 3, UHI_READ = 4, UHI_WRITE = 5,
    UHI_LSEEK = 6, UHI_UNLINK = 7, UHI_FSTAT = 8
};

/* UHI's stat, as QEMU writes it (target/mips/tcg/sysemu/mips-semi.c). */
struct uhi_stat {
    int16_t dev;
    uint16_t ino;
    uint32_t mode;
    uint16_t nlink;
    uint16_t uid;
    uint16_t gid;
    int16_t rdev;
    uint64_t size;
    uint64_t atime;
    uint64_t spare1;
    uint64_t mtime;
    uint64_t spare2;
    uint64_t ctime;
    uint64_t spare3;
    uint64_t blksize;
    uint64_t blocks;
    uint64_t spare4[2];
};

extern char end[];
extern char __stack_top[];
extern unsigned long __bss_start[];
extern unsigned long __bss_end[];
extern int main(void);
extern void __libc_init_array(void);

void canon_mips_main(void);
void canon_mips_fault(unsigned long cause, unsigned long epc, unsigned long badvaddr)
    __attribute__((noreturn));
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

/* Not inlined: the registers are set from the arguments, and nothing
 * else runs, before the call. */
static __attribute__((noinline)) long uhi(long op, long a0, long a1, long a2)
{
    register long r_op __asm__("$25") = op;
    register long r_a0 __asm__("$4") = a0;
    register long r_a1 __asm__("$5") = a1;
    register long r_a2 __asm__("$6") = a2;
    register long r_v0 __asm__("$2");
    register long r_v1 __asm__("$3");

    __asm__ volatile (".word 0x7000007f"        /* sdbbp 1 */
                      : "=r"(r_v0), "=r"(r_v1)
                      : "r"(r_op), "r"(r_a0), "r"(r_a1), "r"(r_a2)
                      : "memory");
    if (r_v0 == -1)
        errno = (int)r_v1;
    return r_v0;
}

int write(int fd, const void *buf, size_t len)
{
    return (int)uhi(UHI_WRITE, fd, (long)(uintptr_t)buf, (long)len);
}

int read(int fd, void *buf, size_t len)
{
    return (int)uhi(UHI_READ, fd, (long)(uintptr_t)buf, (long)len);
}

int close(int fd)
{
    if (fd >= 0 && fd <= 2)
        return 0;
    return (int)uhi(UHI_CLOSE, fd, 0, 0);
}

off_t lseek(int fd, off_t offset, int whence)
{
    return (off_t)uhi(UHI_LSEEK, fd, (long)offset, whence);
}

int fstat(int fd, struct stat *st)
{
    struct uhi_stat u;

    memset(st, 0, sizeof *st);
    if (fd >= 0 && fd <= 2) {
        st->st_mode = S_IFCHR;
        return 0;
    }
    if (uhi(UHI_FSTAT, fd, (long)(uintptr_t)&u, 0) == -1)
        return -1;
    st->st_mode = (mode_t)u.mode;
    st->st_nlink = (nlink_t)u.nlink;
    st->st_size = (off_t)u.size;
    st->st_blksize = (long)u.blksize;
    st->st_blocks = (long)u.blocks;
    return 0;
}

int isatty(int fd)
{
    if (fd >= 0 && fd <= 2)
        return 1;
    errno = ENOTTY;
    return 0;
}

/* newlib's open flags are UHI's: O_APPEND 0x8, O_CREAT 0x200, O_TRUNC
 * 0x400, O_EXCL 0x800. */
int open(const char *path, int flags, ...)
{
    va_list ap;
    int mode = 0;

    va_start(ap, flags);
    if (flags & O_CREAT)
        mode = va_arg(ap, int);
    va_end(ap);
    return (int)uhi(UHI_OPEN, (long)(uintptr_t)path,
                    flags & (O_ACCMODE | O_APPEND | O_CREAT | O_TRUNC | O_EXCL), mode);
}

int unlink(const char *path)
{
    return (int)uhi(UHI_UNLINK, (long)(uintptr_t)path, 0, 0);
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
    int fd = open(path, O_RDONLY);
    int r;

    if (fd == -1)
        return -1;
    r = fstat(fd, st);
    close(fd);
    return r;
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
    uhi(UHI_EXIT, status, 0, 0);
    for (;;)
        ;
}

static void put(const char *s)
{
    uhi(UHI_WRITE, 1, (long)(uintptr_t)s, (long)strlen(s));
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

/* From start.S's vector: the exception's code (Cause's ExcCode), named as
 * MIPS32's manual names it, its EPC and BadVAddr; exit status 70. */
void canon_mips_fault(unsigned long cause, unsigned long epc, unsigned long badvaddr)
{
    static const char *const names[32] = {
        "Int", "Mod", "TLBL", "TLBS", "AdEL", "AdES", "IBE", "DBE",
        "Sys", "Bp", "RI", "CpU", "Ov", "Tr", "?", "FPE",
        "?", "?", "C2E", "?", "?", "?", "MDMX", "WATCH",
        "MCheck", "?", "?", "?", "?", "?", "CacheErr", "?"
    };
    unsigned long code = (cause >> 2) & 31u;
    char digits[3];

    digits[0] = (char)('0' + code / 10u);
    digits[1] = (char)('0' + code % 10u);
    digits[2] = '\0';
    put("\ncanon-mips: exception ");
    put(digits[0] == '0' ? digits + 1 : digits);
    put(" (");
    put(names[code]);
    put(") at 0x");
    put_hex(epc);
    put(", address 0x");
    put_hex(badvaddr);
    put("\n");
    uhi(UHI_EXIT, 70, 0, 0);
    for (;;)
        ;
}

/* From start.S, with the stack set up: .bss zeroed, the constructors run,
 * and main's status to exit. */
void canon_mips_main(void)
{
    unsigned long *w;

    for (w = __bss_start; w < __bss_end; w++)
        *w = 0;
    __libc_init_array();
    exit(main());
}
