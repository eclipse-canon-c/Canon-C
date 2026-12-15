/*
 * sys.c -- newlib's system calls for the tests on bare-metal RISC-V
 * (tools/riscv/riscv.py --toolchain ncc-1.0.11, VERIFY-276): NCC's newlib
 * on QEMU's virt machine. newlib for RISC-V calls them with an
 * underscore, _write and the rest; its libc gives write and the others
 * over them.
 *
 * They go through QEMU's semihosting of RISC-V, which is Arm's with
 * RISC-V's call (start.S's canon_riscv_semihost), and which QEMU 8.2
 * carries out on the host when it is given -semihosting-config enable=on
 * (qemu.sh). Standard input, output and error are the files ":tt" opens,
 * QEMU's own, terminals, which newlib's output then buffers by line. A
 * file is the host's, opened where the test runs. Semihosting seeks from
 * the start of a file only, and opens with fopen's modes: the position of
 * each file is kept here, and open's flags are made a mode. It has no
 * link, of which newlib makes rename, with unlink: rename here is
 * semihosting's, the host's, which replaces a file that has the name, as
 * POSIX's does. Its clock: SYS_TIME's seconds and SYS_CLOCK's hundredths
 * of a second. The heap runs from the end of the program to 1 MB below
 * the top of RAM, where the stack is. _exit's status is QEMU's
 * (SYS_EXIT_EXTENDED).
 *
 * canon_riscv_fault runs in machine mode, at rv64 at physical addresses
 * (start.S): it calls nothing of newlib's and reads no pointer from
 * memory. It is built, as this file is, with -mno-relax and
 * -fno-jump-tables (riscv.py): no address of its comes from gp or from a
 * table, and at rv64 every one is relative to the PC (-mcmodel=medany).
 */
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/types.h>
#include <time.h>

enum {
    SYS_OPEN = 0x01, SYS_CLOSE = 0x02, SYS_WRITE0 = 0x04, SYS_WRITE = 0x05,
    SYS_READ = 0x06, SYS_SEEK = 0x0a, SYS_FLEN = 0x0c, SYS_REMOVE = 0x0e,
    SYS_RENAME = 0x0f, SYS_CLOCK = 0x10, SYS_TIME = 0x11, SYS_ERRNO = 0x13,
    SYS_EXIT_EXTENDED = 0x20
};
#define ADP_STOPPED_APPLICATION_EXIT 0x20026L

/* Semihosting's modes: fopen's "r", "r+", "w", "w+", "a" and "a+", each
 * binary. */
enum { MODE_R = 1, MODE_RW = 3, MODE_W = 5, MODE_WR = 7, MODE_A = 9, MODE_AR = 11 };

#define FILES 16        /* open at once, besides the three standard ones */

struct file {
    int used;
    int append;
    long handle;        /* semihosting's */
    long pos;           /* where the next read or write is */
};

extern char end[];
extern char __stack_top[];
extern unsigned long __bss_start[];
extern unsigned long __bss_end[];
extern int main(void);
extern void __libc_init_array(void);
extern long canon_riscv_semihost(long op, void *block);

/* misa, as start.S read it in machine mode: the probe's. */
unsigned long canon_riscv_misa;

static long console[3];
static struct file files[FILES];

void canon_riscv_main(unsigned long misa) __attribute__((noreturn));
void canon_riscv_fault(unsigned long cause, unsigned long epc, unsigned long value)
    __attribute__((noreturn));
void _init(void);
void _fini(void);
int _write(int fd, const void *buf, size_t len);
int _read(int fd, void *buf, size_t len);
int _close(int fd);
off_t _lseek(int fd, off_t offset, int whence);
int _fstat(int fd, struct stat *st);
int _stat(const char *path, struct stat *st);
int _isatty(int fd);
int _open(const char *path, int flags, ...);
int _unlink(const char *path);
int _link(const char *from, const char *to);
int rename(const char *from, const char *to);
int _kill(pid_t pid, int sig);
pid_t _getpid(void);
clock_t _times(struct tms *t);
int _gettimeofday(struct timeval *tv, void *tz);
void *_sbrk(ptrdiff_t increment);
void _exit(int status);

/* newlib's constructors and destructors call _init and _fini, which the
 * start files it is linked without would give. */
void _init(void) {}
void _fini(void) {}

static long call(long op, long a, long b, long c, long d)
{
    long block[4];

    block[0] = a;
    block[1] = b;
    block[2] = c;
    block[3] = d;
    return canon_riscv_semihost(op, block);
}

static void failed(void)
{
    errno = (int)canon_riscv_semihost(SYS_ERRNO, NULL);
}

static long open_mode(const char *path, long mode)
{
    return call(SYS_OPEN, (long)(uintptr_t)path, mode, (long)strlen(path), 0);
}

static long length(long handle)
{
    return call(SYS_FLEN, handle, 0, 0, 0);
}

/* The file of fd, or NULL (EBADF). */
static struct file *file_of(int fd)
{
    if (fd < 3 || fd >= 3 + FILES || !files[fd - 3].used) {
        errno = EBADF;
        return NULL;
    }
    return &files[fd - 3];
}

static int exists(const char *path)
{
    long h = open_mode(path, MODE_R);

    if (h == -1)
        return 0;
    call(SYS_CLOSE, h, 0, 0, 0);
    return 1;
}

int _open(const char *path, int flags, ...)
{
    int access = flags & O_ACCMODE;
    int exclusive = (flags & (O_CREAT | O_EXCL)) == (O_CREAT | O_EXCL);
    int as_is = access != O_RDONLY && !(flags & (O_APPEND | O_TRUNC));
    int slot, there = 0;
    long mode, h;

    for (slot = 0; slot < FILES && files[slot].used; slot++)
        ;
    if (slot == FILES) {
        errno = EMFILE;
        return -1;
    }
    if (exclusive || as_is)
        there = exists(path);
    if (exclusive && there) {
        errno = EEXIST;
        return -1;
    }
    if (access == O_RDONLY)
        mode = MODE_R;
    else if (flags & O_APPEND)
        mode = access == O_WRONLY ? MODE_A : MODE_AR;
    else if (flags & O_TRUNC)
        mode = access == O_WRONLY ? MODE_W : MODE_WR;
    else if (there)
        mode = MODE_RW;         /* as it is: neither emptied nor appended to */
    else if (flags & O_CREAT)
        mode = access == O_WRONLY ? MODE_W : MODE_WR;
    else {
        errno = ENOENT;
        return -1;
    }
    h = open_mode(path, mode);
    if (h == -1) {
        failed();
        return -1;
    }
    files[slot].used = 1;
    files[slot].append = mode == MODE_A || mode == MODE_AR;
    files[slot].handle = h;
    files[slot].pos = files[slot].append ? length(h) : 0;
    return 3 + slot;
}

int _close(int fd)
{
    struct file *f;

    if (fd >= 0 && fd <= 2)
        return 0;
    if ((f = file_of(fd)) == NULL)
        return -1;
    f->used = 0;
    if (call(SYS_CLOSE, f->handle, 0, 0, 0) != 0) {
        failed();
        return -1;
    }
    return 0;
}

int _write(int fd, const void *buf, size_t len)
{
    struct file *f = NULL;
    long handle, left;

    if (fd == 1 || fd == 2)
        handle = console[fd];
    else if ((f = file_of(fd)) != NULL)
        handle = f->handle;
    else
        return -1;
    left = call(SYS_WRITE, handle, (long)(uintptr_t)buf, (long)len, 0);
    if (left < 0 || (size_t)left > len) {
        errno = EIO;
        return -1;
    }
    if (f != NULL)
        f->pos = f->append ? length(handle) : f->pos + (long)(len - (size_t)left);
    return (int)(len - (size_t)left);
}

int _read(int fd, void *buf, size_t len)
{
    struct file *f = NULL;
    long handle, left;

    if (fd == 0)
        handle = console[0];
    else if ((f = file_of(fd)) != NULL)
        handle = f->handle;
    else
        return -1;
    left = call(SYS_READ, handle, (long)(uintptr_t)buf, (long)len, 0);
    if (left < 0 || (size_t)left > len) {
        errno = EIO;
        return -1;
    }
    if (f != NULL)
        f->pos += (long)(len - (size_t)left);
    return (int)(len - (size_t)left);
}

off_t _lseek(int fd, off_t offset, int whence)
{
    struct file *f;
    long to;

    if (fd >= 0 && fd <= 2) {
        errno = ESPIPE;
        return (off_t)-1;
    }
    if ((f = file_of(fd)) == NULL)
        return (off_t)-1;
    if (whence == SEEK_SET)
        to = (long)offset;
    else if (whence == SEEK_CUR)
        to = f->pos + (long)offset;
    else if (whence == SEEK_END)
        to = length(f->handle) + (long)offset;
    else
        to = -1;
    if (to < 0) {
        errno = EINVAL;
        return (off_t)-1;
    }
    if (call(SYS_SEEK, f->handle, to, 0, 0) != 0) {
        failed();
        return (off_t)-1;
    }
    f->pos = to;
    return (off_t)to;
}

int _fstat(int fd, struct stat *st)
{
    struct file *f;

    memset(st, 0, sizeof *st);
    if (fd >= 0 && fd <= 2) {
        st->st_mode = S_IFCHR;
        return 0;
    }
    if ((f = file_of(fd)) == NULL)
        return -1;
    st->st_mode = S_IFREG;
    st->st_size = (off_t)length(f->handle);
    return 0;
}

int _stat(const char *path, struct stat *st)
{
    long h = open_mode(path, MODE_R);

    memset(st, 0, sizeof *st);
    if (h == -1) {
        failed();
        return -1;
    }
    st->st_mode = S_IFREG;
    st->st_size = (off_t)length(h);
    call(SYS_CLOSE, h, 0, 0, 0);
    return 0;
}

int _isatty(int fd)
{
    if (fd >= 0 && fd <= 2)
        return 1;
    errno = ENOTTY;
    return 0;
}

int _unlink(const char *path)
{
    if (call(SYS_REMOVE, (long)(uintptr_t)path, (long)strlen(path), 0, 0) != 0) {
        failed();
        return -1;
    }
    return 0;
}

int _link(const char *from, const char *to)
{
    (void)from;
    (void)to;
    errno = ENOSYS;
    return -1;
}

int rename(const char *from, const char *to)
{
    if (call(SYS_RENAME, (long)(uintptr_t)from, (long)strlen(from), (long)(uintptr_t)to,
             (long)strlen(to)) != 0) {
        failed();
        return -1;
    }
    return 0;
}

int _kill(pid_t pid, int sig)
{
    (void)pid;
    (void)sig;
    errno = EINVAL;
    return -1;
}

pid_t _getpid(void)
{
    return 1;
}

clock_t _times(struct tms *t)
{
    long hundredths = canon_riscv_semihost(SYS_CLOCK, NULL);
    clock_t ticks;

    if (hundredths < 0) {
        errno = EIO;
        return (clock_t)-1;
    }
    ticks = (clock_t)((long long)hundredths * CLOCKS_PER_SEC / 100);
    if (t != NULL) {
        t->tms_utime = ticks;
        t->tms_stime = 0;
        t->tms_cutime = 0;
        t->tms_cstime = 0;
    }
    return ticks;
}

int _gettimeofday(struct timeval *tv, void *tz)
{
    (void)tz;
    if (tv != NULL) {
        tv->tv_sec = (time_t)canon_riscv_semihost(SYS_TIME, NULL);
        tv->tv_usec = 0;
    }
    return 0;
}

void *_sbrk(ptrdiff_t increment)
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
    call(SYS_EXIT_EXTENDED, ADP_STOPPED_APPLICATION_EXIT, status, 0, 0);
    for (;;)
        ;
}

static void put(const char *s)
{
    canon_riscv_semihost(SYS_WRITE0, (void *)(uintptr_t)s);
}

static void put_hex(unsigned long v)
{
    char b[2 * sizeof v + 1];
    int i;

    for (i = (int)(2 * sizeof v) - 1; i >= 0; i--) {
        b[i] = (char)((v & 15u) < 10u ? '0' + (v & 15u) : 'a' + (v & 15u) - 10u);
        v >>= 4;
    }
    b[2 * sizeof v] = '\0';
    put(b);
}

/* The privileged specification's name of an exception's code. */
static const char *named(unsigned long code)
{
    if (code == 0)
        return "instruction address misaligned";
    if (code == 1)
        return "instruction access fault";
    if (code == 2)
        return "illegal instruction";
    if (code == 3)
        return "breakpoint";
    if (code == 4)
        return "load address misaligned";
    if (code == 5)
        return "load access fault";
    if (code == 6)
        return "store/AMO address misaligned";
    if (code == 7)
        return "store/AMO access fault";
    if (code == 8 || code == 9 || code == 11)
        return "environment call";
    if (code == 12)
        return "instruction page fault";
    if (code == 13)
        return "load page fault";
    if (code == 15)
        return "store/AMO page fault";
    return "?";
}

/* From start.S's canon_riscv_trap: the trap's cause, its PC and its value
 * (mtval), on the output; exit status 70. */
void canon_riscv_fault(unsigned long cause, unsigned long epc, unsigned long value)
{
    unsigned long code = cause << 1 >> 1;
    char digits[4];
    int n = 0;

    do {
        digits[2 - n] = (char)('0' + code % 10u);
        code /= 10u;
        n++;
    } while (code != 0u && n < 3);
    digits[3] = '\0';
    put("\ncanon-riscv: ");
    put((long)cause < 0 ? "interrupt " : "trap ");
    put(digits + 3 - n);
    put(" (");
    put((long)cause < 0 ? "?" : named(cause));
    put(") at 0x");
    put_hex(epc);
    put(", mtval 0x");
    put_hex(value);
    put("\n");
    call(SYS_EXIT_EXTENDED, ADP_STOPPED_APPLICATION_EXIT, 70, 0, 0);
    for (;;)
        ;
}

/* From start.S, with gp and the stack set up, at rv64 in supervisor mode:
 * .bss zeroed, misa kept, the standard files opened, the constructors run,
 * and main's status to exit. */
void canon_riscv_main(unsigned long misa)
{
    unsigned long *w;

    for (w = __bss_start; w < __bss_end; w++)
        *w = 0;
    canon_riscv_misa = misa;
    console[0] = open_mode(":tt", 0);   /* "r": standard input */
    console[1] = open_mode(":tt", 4);   /* "w": standard output */
    console[2] = open_mode(":tt", 8);   /* "a": standard error */
    __libc_init_array();
    exit(main());
}
