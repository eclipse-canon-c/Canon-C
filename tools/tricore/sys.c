/*
 * sys.c -- the system calls of the tests on TriCore
 * (tools/tricore/tricore.py, VERIFY-308, VERIFY-309): a test's output,
 * its files and its end, which tricore.py serves through QEMU's GDB stub,
 * in place of those of the community toolchain's libos. libos's write()
 * and the rest of its virtual I/O stop at a "debug" instruction for a
 * debugger to serve them, and QEMU runs that instruction as a nop: under
 * QEMU they return what their registers held.
 *
 * write() copies the bytes for stdout and stderr into canon_tc_out and
 * calls canon_tc_put(), where tricore.py stops QEMU, reads them and
 * carries on. A file's open(), close(), read(), write() and lseek(),
 * unlink() and rename() (-Wl,--wrap=rename) put their request in
 * canon_tc_req, their paths in canon_tc_path and their bytes in
 * canon_tc_out, and call canon_tc_call(), where tricore.py does it on
 * the host's files, in the test's working directory, and writes back its
 * result and its error, and the bytes a read gives (VERIFY-309). Without
 * tricore.py there, a request fails with ENOSYS. _exit
 * (-Wl,--wrap=_exit) stores the status in canon_tc_status and calls
 * canon_tc_exit(), where tricore.py reads it and ends QEMU; without
 * tricore.py there, the test board's device at 0xf0000000 ends QEMU with
 * the status. main is wrapped too (-Wl,--wrap=main): the toolchain's crt0
 * goes from main's return to _exit, not exit(), so that stdio would not be
 * flushed nor atexit's functions called; __wrap_main calls exit() with
 * main's value. abort() ends with 134, 128 and SIGABRT, unflushed. stdin
 * is at its end. libos keeps the rest: sbrk() within the heap of the
 * linker script (testboard.x), fstat() and isatty() (stdin, stdout and
 * stderr are terminals, and fstat() fails on a file), getpid(),
 * gettimeofday() (0), and kill() and link(), which call abort().
 */
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#define CANON_TC_OUT_BYTES 1024u
#define CANON_TC_PATH_BYTES 256u
#define CANON_TC_SIGABRT 6
/* QEMU's tricore_testboard: a word written here ends QEMU with its value. */
#define CANON_TC_TEST_DEVICE ((volatile unsigned int *)0xf0000000u)

/* A file request's words in canon_tc_req, as tricore.py reads them. */
enum {
    CANON_TC_REQ_OP, CANON_TC_REQ_FD, CANON_TC_REQ_FLAGS, CANON_TC_REQ_MODE,
    CANON_TC_REQ_LENGTH, CANON_TC_REQ_OFFSET, CANON_TC_REQ_RESULT, CANON_TC_REQ_ERROR,
    CANON_TC_REQ_WORDS
};
/* Its operations. */
#define CANON_TC_OPEN 1
#define CANON_TC_CLOSE 2
#define CANON_TC_READ 3
#define CANON_TC_WRITE 4
#define CANON_TC_LSEEK 5
#define CANON_TC_UNLINK 6
#define CANON_TC_RENAME 7
/* open()'s flags, as tricore.py takes them, whatever the C library's. */
#define CANON_TC_O_WRONLY 0x01
#define CANON_TC_O_RDWR 0x02
#define CANON_TC_O_APPEND 0x10
#define CANON_TC_O_CREAT 0x20
#define CANON_TC_O_TRUNC 0x40
#define CANON_TC_O_EXCL 0x80
/* The errors, as tricore.py gives them, made the C library's errno here. */
#define CANON_TC_E_NOENT 1
#define CANON_TC_E_EXIST 2
#define CANON_TC_E_ACCES 3
#define CANON_TC_E_BADF 4
#define CANON_TC_E_INVAL 5
#define CANON_TC_E_ISDIR 6
#define CANON_TC_E_NOTDIR 7
#define CANON_TC_E_NOSPC 8
#define CANON_TC_E_MFILE 9
#define CANON_TC_E_SPIPE 10
#define CANON_TC_E_NAMETOOLONG 11
#define CANON_TC_E_NOSYS 12

char canon_tc_out[CANON_TC_OUT_BYTES];
volatile unsigned int canon_tc_out_len;
volatile int canon_tc_status;
volatile int canon_tc_req[CANON_TC_REQ_WORDS];
char canon_tc_path[2][CANON_TC_PATH_BYTES];

void canon_tc_put(void) __attribute__((noipa));
void canon_tc_call(void) __attribute__((noipa));
void canon_tc_exit(void) __attribute__((noipa));
int __real_main(int argc, char **argv);
int __wrap_main(int argc, char **argv);
void __wrap__exit(int status) __attribute__((noreturn));
int __wrap_rename(const char *from, const char *to);
int write(int fd, const void *buf, size_t len);
int read(int fd, void *buf, size_t len);
int close(int fd);
off_t lseek(int fd, off_t offset, int whence);
int unlink(const char *path);

/* tricore.py's breakpoints: empty, and not inlined, so that each call
 * stops at its address. */
void canon_tc_put(void)
{
    __asm__ __volatile__("" ::: "memory");
}

void canon_tc_call(void)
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

static int canon_tc_errno(int error)
{
    switch (error) {
    case CANON_TC_E_NOENT: return ENOENT;
    case CANON_TC_E_EXIST: return EEXIST;
    case CANON_TC_E_ACCES: return EACCES;
    case CANON_TC_E_BADF: return EBADF;
    case CANON_TC_E_INVAL: return EINVAL;
    case CANON_TC_E_ISDIR: return EISDIR;
    case CANON_TC_E_NOTDIR: return ENOTDIR;
    case CANON_TC_E_NOSPC: return ENOSPC;
    case CANON_TC_E_MFILE: return EMFILE;
    case CANON_TC_E_SPIPE: return ESPIPE;
    case CANON_TC_E_NAMETOOLONG: return ENAMETOOLONG;
    case CANON_TC_E_NOSYS: return ENOSYS;
    default: return EIO;
    }
}

/* One request: its result, or -1 with errno set. */
static int canon_tc_request(int op)
{
    canon_tc_req[CANON_TC_REQ_OP] = op;
    canon_tc_req[CANON_TC_REQ_RESULT] = -1;
    canon_tc_req[CANON_TC_REQ_ERROR] = CANON_TC_E_NOSYS;
    canon_tc_call();
    if (canon_tc_req[CANON_TC_REQ_RESULT] < 0) {
        errno = canon_tc_errno(canon_tc_req[CANON_TC_REQ_ERROR]);
        return -1;
    }
    return canon_tc_req[CANON_TC_REQ_RESULT];
}

static int canon_tc_path_in(int which, const char *path)
{
    size_t n;

    if (path == NULL) {
        errno = EFAULT;
        return -1;
    }
    n = strlen(path);
    if (n >= CANON_TC_PATH_BYTES) {
        errno = ENAMETOOLONG;
        return -1;
    }
    memcpy(canon_tc_path[which], path, n + 1);
    return 0;
}

int open(const char *path, int flags, ...)
{
    int mode = 0;
    int how = 0;

    if ((flags & O_CREAT) != 0) {
        va_list ap;

        va_start(ap, flags);
        mode = va_arg(ap, int);
        va_end(ap);
    }
    if (canon_tc_path_in(0, path) != 0)
        return -1;
    if ((flags & O_ACCMODE) == O_WRONLY)
        how = CANON_TC_O_WRONLY;
    else if ((flags & O_ACCMODE) == O_RDWR)
        how = CANON_TC_O_RDWR;
    if ((flags & O_APPEND) != 0)
        how |= CANON_TC_O_APPEND;
    if ((flags & O_CREAT) != 0)
        how |= CANON_TC_O_CREAT;
    if ((flags & O_TRUNC) != 0)
        how |= CANON_TC_O_TRUNC;
    if ((flags & O_EXCL) != 0)
        how |= CANON_TC_O_EXCL;
    canon_tc_req[CANON_TC_REQ_FLAGS] = how;
    canon_tc_req[CANON_TC_REQ_MODE] = mode & 0777;
    return canon_tc_request(CANON_TC_OPEN);
}

int close(int fd)
{
    if (fd >= 0 && fd <= 2) {
        errno = EBADF;
        return -1;
    }
    canon_tc_req[CANON_TC_REQ_FD] = fd;
    return canon_tc_request(CANON_TC_CLOSE);
}

int read(int fd, void *buf, size_t len)
{
    int n;

    if (fd == 0)
        return 0;
    if (fd == 1 || fd == 2) {
        errno = EBADF;
        return -1;
    }
    if (len > CANON_TC_OUT_BYTES)
        len = CANON_TC_OUT_BYTES;
    canon_tc_req[CANON_TC_REQ_FD] = fd;
    canon_tc_req[CANON_TC_REQ_LENGTH] = (int)len;
    n = canon_tc_request(CANON_TC_READ);
    if (n > (int)len)
        n = (int)len;
    if (n > 0)
        memcpy(buf, canon_tc_out, (size_t)n);
    return n;
}

int write(int fd, const void *buf, size_t len)
{
    const char *p = buf;
    size_t done = 0;

    if (fd == 0) {
        errno = EBADF;
        return -1;
    }
    while (done < len) {
        size_t n = len - done;

        if (n > CANON_TC_OUT_BYTES)
            n = CANON_TC_OUT_BYTES;
        memcpy(canon_tc_out, p + done, n);
        if (fd == 1 || fd == 2) {
            canon_tc_out_len = (unsigned int)n;
            canon_tc_put();
        } else {
            int r;

            canon_tc_req[CANON_TC_REQ_FD] = fd;
            canon_tc_req[CANON_TC_REQ_LENGTH] = (int)n;
            r = canon_tc_request(CANON_TC_WRITE);
            if (r < 0)
                return done > 0 ? (int)done : -1;
            if ((size_t)r < n)
                return (int)(done + (size_t)r);
        }
        done += n;
    }
    return (int)len;
}

off_t lseek(int fd, off_t offset, int whence)
{
    if (fd >= 0 && fd <= 2) {
        errno = ESPIPE;
        return (off_t)-1;
    }
    canon_tc_req[CANON_TC_REQ_FD] = fd;
    canon_tc_req[CANON_TC_REQ_OFFSET] = (int)offset;
    canon_tc_req[CANON_TC_REQ_FLAGS] = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? 1
                                     : whence == SEEK_END ? 2 : -1;
    return (off_t)canon_tc_request(CANON_TC_LSEEK);
}

int unlink(const char *path)
{
    if (canon_tc_path_in(0, path) != 0)
        return -1;
    return canon_tc_request(CANON_TC_UNLINK);
}

/* POSIX's rename, which replaces a file the new name has: in place of
 * newlib's, which makes it of link() and unlink(), and libos's link()
 * calls abort() (VERIFY-308). */
int __wrap_rename(const char *from, const char *to)
{
    if (canon_tc_path_in(0, from) != 0 || canon_tc_path_in(1, to) != 0)
        return -1;
    return canon_tc_request(CANON_TC_RENAME);
}
