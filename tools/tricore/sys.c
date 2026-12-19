/*
 * sys.c -- the system calls of the tests on TriCore
 * (tools/tricore/tricore.py, VERIFY-308): a test's output and its end,
 * which tricore.py reads through QEMU's GDB stub, in place of those of the
 * community toolchain's libos. libos's write() and the rest of its
 * virtual I/O stop at a "debug" instruction for a debugger to serve them,
 * and QEMU runs that instruction as a nop: under QEMU they return what
 * their registers held.
 *
 * write() copies the bytes for stdout and stderr into canon_tc_out and
 * calls canon_tc_put(), where tricore.py stops QEMU, reads them and
 * carries on. _exit (-Wl,--wrap=_exit) stores the status in
 * canon_tc_status and calls canon_tc_exit(), where tricore.py reads it and
 * ends QEMU; without tricore.py there, the test board's device at
 * 0xf0000000 ends QEMU with the status. main is wrapped too
 * (-Wl,--wrap=main): the toolchain's crt0 goes from main's return to
 * _exit, not exit(), so that stdio would not be flushed nor atexit's
 * functions called; __wrap_main calls exit() with main's value. abort()
 * ends with 134, 128 and SIGABRT, unflushed. There is no file system:
 * open() fails with ENOSYS, unlink() too, and stdin is at its end.
 * libos keeps the rest: sbrk() within the heap of the linker script
 * (testboard.x), fstat() and isatty() (stdin, stdout and stderr are
 * terminals), getpid(), gettimeofday() (0), kill() and link(), which
 * call abort().
 */
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#define CANON_TC_OUT_BYTES 1024u
#define CANON_TC_SIGABRT 6
/* QEMU's tricore_testboard: a word written here ends QEMU with its value. */
#define CANON_TC_TEST_DEVICE ((volatile unsigned int *)0xf0000000u)

char canon_tc_out[CANON_TC_OUT_BYTES];
volatile unsigned int canon_tc_out_len;
volatile int canon_tc_status;

void canon_tc_put(void) __attribute__((noipa));
void canon_tc_exit(void) __attribute__((noipa));
int __real_main(int argc, char **argv);
int __wrap_main(int argc, char **argv);
void __wrap__exit(int status) __attribute__((noreturn));
int write(int fd, const void *buf, size_t len);
int read(int fd, void *buf, size_t len);
int open(const char *path, int flags, ...);
int close(int fd);
off_t lseek(int fd, off_t offset, int whence);
int unlink(const char *path);

/* tricore.py's breakpoints: empty, and not inlined, so that each call
 * stops at its address. */
void canon_tc_put(void)
{
    __asm__ __volatile__("" ::: "memory");
}

void canon_tc_exit(void)
{
    __asm__ __volatile__("" ::: "memory");
}

int __wrap_main(int argc, char **argv)
{
    exit(__real_main(argc, argv));
}

void __wrap__exit(int status)
{
    canon_tc_status = status;
    canon_tc_exit();
    *CANON_TC_TEST_DEVICE = (unsigned int)status;
    for (;;) {
    }
}

void abort(void)
{
    __wrap__exit(128 + CANON_TC_SIGABRT);
}

int write(int fd, const void *buf, size_t len)
{
    const char *p = buf;
    size_t done = 0;

    if (fd != 1 && fd != 2) {
        errno = EBADF;
        return -1;
    }
    while (done < len) {
        size_t n = len - done;

        if (n > CANON_TC_OUT_BYTES)
            n = CANON_TC_OUT_BYTES;
        memcpy(canon_tc_out, p + done, n);
        canon_tc_out_len = (unsigned int)n;
        canon_tc_put();
        done += n;
    }
    return (int)len;
}

int read(int fd, void *buf, size_t len)
{
    (void)buf;
    (void)len;
    if (fd != 0) {
        errno = EBADF;
        return -1;
    }
    return 0;
}

int open(const char *path, int flags, ...)
{
    (void)path;
    (void)flags;
    errno = ENOSYS;
    return -1;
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

int unlink(const char *path)
{
    (void)path;
    errno = ENOSYS;
    return -1;
}
