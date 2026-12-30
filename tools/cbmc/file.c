/* file.c -- util/file.h's functions under CBMC, each against what the header
 * says, whatever the C library answers (tools/cbmc/cbmc.py, VERIFY-389).
 *
 * One harness a function, harness_<function>. The files are the harness's: one to
 * read, of up to MOST bytes, any, and one to write. Its fopen, fread, fwrite,
 * fclose, ferror, rename and remove note what they are asked, and each may fail as
 * C lets it: fopen and rename with any errno, fread and fwrite after any part, and
 * fclose. What is read, written, moved and removed is held to what the header
 * promises, and each file opened is closed, once. The chunks that file.h reads are
 * of 2 bytes here, and its longest path of 3 characters, so that both limits are
 * met.
 *
 * control_false_claim states something false of file_exists, and must fail: a
 * run in which CBMC finds nothing wrong there means nothing.
 */
#define FILE_READ_CHUNK_SIZE ((usize)2)
#define FILE_MAX_PATH ((usize)8)
#include "util/file.h"

#define MOST 4u     /* bytes in a file, at most */
#define NAME 4u     /* characters in a path, at most */
#define ROOM 24u    /* bytes in an arena */

u32 nondet_u32(void);
u8 nondet_u8(void);
int nondet_int(void);
bool nondet_bool(void);

static FILE g_stream;
static int g_open;                          /* files open now */
static char g_name[FILE_MAX_PATH], g_mode;  /* what the last one was opened as */
static char g_file[MOST];                   /* the file to read */
static usize g_long, g_at;
static bool g_bad, g_broken;                /* a read that is to fail, and one that did */
static char g_disk[MOST];                   /* what was written */
static usize g_stored, g_writes;
static bool g_fails_close;
static int g_errno;                         /* what a failure leaves there */
static char g_from[FILE_MAX_PATH], g_to[FILE_MAX_PATH], g_gone[FILE_MAX_PATH];
static u32 g_moves, g_removes;

static usize any_place(usize n)
{
    u32 i = nondet_u32();
    __CPROVER_assume(i < n);
    return i;
}

static void note(char* to, const char* s)
{
    usize i = 0u;
    while (s[i] != '\0') {
        __CPROVER_assert(i + 1u < FILE_MAX_PATH, "a name that ends");
        to[i] = s[i];
        i++;
    }
    to[i] = '\0';
}

static bool is(const char* a, const char* b)
{
    usize i = 0u;
    while (a[i] != '\0' && a[i] == b[i]) i++;
    return a[i] == b[i];
}

FILE* fopen(const char* path, const char* mode)
{
    __CPROVER_assert((mode[0] == 'r' || mode[0] == 'w') && mode[1] == 'b' && mode[2] == '\0', "to read or to write, in binary");
    __CPROVER_assert(errno == 0 || mode[0] == 'r', "errno 0 before it");
    note(g_name, path);
    g_mode = mode[0];
    if (nondet_bool()) { errno = g_errno; return NULL; }
    __CPROVER_assert(g_open == 0, "one at a time");
    g_open++;
    g_at = 0u;
    return &g_stream;
}

usize fread(void* to, usize size, usize n, FILE* f)
{
    __CPROVER_assert(f == &g_stream && g_open == 1 && size == 1u, "from the file that is open");
    usize k = g_long - g_at < n ? g_long - g_at : n;
    if (g_bad && nondet_bool()) {
        k = any_place(k + 1u);
        if (k < n) g_broken = true;
    }
    for (usize i = 0u; i < k; i++)
        ((char*)to)[i] = g_file[g_at + i];
    g_at += k;
    return k;
}

int ferror(FILE* f) { __CPROVER_assert(f == &g_stream, "of the same file"); return g_broken ? 1 : 0; }

usize fwrite(const void* from, usize size, usize n, FILE* f)
{
    __CPROVER_assert(f == &g_stream && g_open == 1 && g_mode == 'w' && size == 1u && n > 0u, "to the file that is open, something");
    usize k = nondet_bool() ? n : any_place(n);
    for (usize i = 0u; i < k; i++)
        g_disk[i] = ((const char*)from)[i];
    g_stored = k;
    g_writes++;
    return k;
}

int fclose(FILE* f)
{
    __CPROVER_assert(f == &g_stream && g_open == 1, "a file that is open, once");
    g_open--;
    return g_fails_close ? EOF : 0;
}

int rename(const char* from, const char* to)
{
    note(g_from, from);
    note(g_to, to);
    g_moves++;
    __CPROVER_assert(g_open == 0 && errno == 0, "once it is closed, errno 0 before it");
    if (nondet_bool()) { errno = g_errno; return -1; }
    return 0;
}

int remove(const char* path) { note(g_gone, path); g_removes++; return 0; }

/* Any files, any answers. */
static void any_files(void)
{
    g_open = 0;
    g_long = any_place(MOST + 1u);
    for (u32 i = 0u; i < MOST; i++)
        g_file[i] = (char)nondet_u8();
    g_bad = nondet_bool();
    g_broken = false;
    g_stored = g_writes = 0u;
    g_fails_close = nondet_bool();
    g_errno = nondet_int();
    g_moves = g_removes = 0u;
    errno = nondet_int();
}

/* Any path of 1 to NAME characters. */
static const char* any_path(char* buf)
{
    usize n = any_place(NAME) + 1u;
    for (u32 i = 0u; i < NAME; i++) {
        buf[i] = (char)nondet_u8();
        __CPROVER_assume(buf[i] != '\0');
    }
    buf[NAME] = '\0';
    return buf + (NAME - n);
}

static usize long_as(const char* s)
{
    usize n = 0u;
    while (s[n] != '\0') n++;
    return n;
}

static str_t any_text(char* buf)
{
    usize n = any_place(MOST + 1u);
    for (u32 i = 0u; i < MOST; i++)
        buf[i] = (char)nondet_u8();
    return str_from((n == 0u && nondet_bool()) ? NULL : buf, n);
}

static Error meant(int e)
{
    return e == ENOENT ? ERR_NOT_FOUND : (e == EACCES || e == EPERM) ? ERR_PERMISSION : ERR_IO_FAILED;
}

void harness_file_error_from_errno_(void)
{
    int e = nondet_int();
    __CPROVER_assert(file_error_from_errno_(e) == meant(e), "no such file, no right to it, or any other failure");
}

static u64 g_memory[ROOM / 8u];

/* An arena with any room left up to ROOM. */
static void any_arena(Arena* a)
{
    arena_init(a, g_memory, ROOM);
    usize gone = any_place(ROOM + 1u);
    if (gone > 0u) (void)arena_alloc(a, gone);
}

/* What a read gives, held to the file. */
static void as_read(result_str_t_Error r, const Arena* a, usize used)
{
    usize pad = ptr_align_padding((u8*)g_memory + used, CANON_DEFAULT_ALIGN);
    bool fits = used + pad + g_long + 1u <= ROOM;
    if (result_str_t_Error_is_ok(r)) {
        str_t s = result_str_t_Error_unwrap(r);
        usize i = any_place(MOST + 1u);
        __CPROVER_assert(!g_broken && fits && s.len == g_long && s.ptr[s.len] == '\0', "the whole file, a terminator after it");
        __CPROVER_assert(i >= s.len || s.ptr[i] == g_file[i], "each of its bytes");
        __CPROVER_assert(arena_used(a) == used + pad + g_long + 1u, "and no more of the arena");
    } else {
        Error e = result_str_t_Error_unwrap_err(r);
        __CPROVER_assert(e == (g_broken ? ERR_IO_FAILED : ERR_OUT_OF_MEMORY) && (g_broken || !fits), "a read failed, or it does not fit");
        __CPROVER_assert(arena_used(a) == used, "and the arena is as it was");
    }
}

void harness_file_read_stream_(void)
{
    Arena a;
    any_files();
    any_arena(&a);
    usize used = arena_used(&a);
    g_open = 1;
    g_at = 0u;
    as_read(file_read_stream_(&g_stream, &a), &a, used);
    __CPROVER_assert(g_open == 1, "it is left open");
}

void harness_file_read_all_arena(void)
{
    char name[NAME + 1u];
    const char* path = any_path(name);
    Arena a;
    any_files();
    any_arena(&a);
    usize used = arena_used(&a);
    g_at = MOST + 1u;                       /* until the file is opened */
    result_str_t_Error r = file_read_all_arena(path, &a);
    __CPROVER_assert(is(g_name, path) && g_mode == 'r' && g_open == 0, "the file of that name, closed again");
    if (g_at == MOST + 1u)
        __CPROVER_assert(result_str_t_Error_is_err(r) && result_str_t_Error_unwrap_err(r) == meant(g_errno) && arena_used(&a) == used, "why it could not be opened");
    else
        as_read(r, &a, used);
}

/* That the disk holds a text, all of it. */
static bool on_disk(str_t s)
{
    if (s.len == 0u) return g_writes == 0u;
    for (usize i = 0u; i < s.len; i++)
        if (g_disk[i] != s.ptr[i]) return false;
    return g_writes == 1u && g_stored == s.len;
}

void harness_file_store_(void)
{
    char x[MOST];
    str_t s = any_text(x);
    any_files();
    g_open = 1;
    g_mode = 'w';
    bool ok = file_store_(&g_stream, s);
    __CPROVER_assert(g_open == 0, "closed");
    __CPROVER_assert(ok == (!g_fails_close && (s.len == 0u || g_stored == s.len)), "true where all of it is stored, the last of it as it closes");
    __CPROVER_assert(!ok || on_disk(s), "each byte of it");
}

void harness_file_write_all(void)
{
    char name[NAME + 1u], x[MOST];
    const char* path = any_path(name);
    str_t s = any_text(x);
    any_files();
    g_at = MOST + 1u;
    result_usize_Error r = file_write_all(path, s);
    __CPROVER_assert(is(g_name, path) && g_mode == 'w' && g_open == 0 && g_moves == 0u && g_removes == 0u, "that file, closed again, and no other");
    if (g_at == MOST + 1u)
        __CPROVER_assert(result_usize_Error_is_err(r) && result_usize_Error_unwrap_err(r) == meant(g_errno) && g_writes == 0u, "why it could not be opened");
    else if (result_usize_Error_is_ok(r))
        __CPROVER_assert(result_usize_Error_unwrap(r) == s.len && on_disk(s) && !g_fails_close, "all of it written");
    else
        __CPROVER_assert(result_usize_Error_unwrap_err(r) == ERR_IO_FAILED && (g_fails_close || g_stored < s.len), "or that it was not");
}

void harness_file_write_all_atomic(void)
{
    char name[NAME + 1u], x[MOST], tmp[NAME + 5u];
    const char* path = any_path(name);
    usize n = long_as(path);
    str_t s = any_text(x);
    for (usize i = 0u; i < n; i++)
        tmp[i] = path[i];
    for (usize i = 0u; i < 5u; i++)
        tmp[n + i] = ".tmp"[i];
    any_files();
    g_at = MOST + 1u;
    g_name[0] = '\0';
    result_usize_Error r = file_write_all_atomic(path, s);
    __CPROVER_assert(g_open == 0, "closed");
    if (n + 5u > FILE_MAX_PATH) {
        __CPROVER_assert(result_usize_Error_is_err(r) && result_usize_Error_unwrap_err(r) == ERR_BUFFER_TOO_SMALL && g_name[0] == '\0', "a path too long: nothing is touched");
        return;
    }
    __CPROVER_assert(is(g_name, tmp) && g_mode == 'w', "the file beside it is written");
    if (g_at == MOST + 1u) {
        __CPROVER_assert(result_usize_Error_is_err(r) && result_usize_Error_unwrap_err(r) == meant(g_errno) && g_moves + g_removes == 0u, "why it could not be opened, and nothing removed");
    } else if (g_moves == 0u) {
        __CPROVER_assert(result_usize_Error_is_err(r) && result_usize_Error_unwrap_err(r) == ERR_IO_FAILED && (g_fails_close || g_stored < s.len), "it was not all written");
        __CPROVER_assert(g_removes == 1u && is(g_gone, tmp), "so it is removed, and path as it was");
    } else {
        __CPROVER_assert(g_moves == 1u && is(g_from, tmp) && is(g_to, path) && on_disk(s) && !g_fails_close, "moved onto path once all of it is stored");
        if (result_usize_Error_is_ok(r))
            __CPROVER_assert(result_usize_Error_unwrap(r) == s.len && g_removes == 0u, "path is the new file");
        else
            __CPROVER_assert(result_usize_Error_unwrap_err(r) == meant(g_errno) && g_removes == 1u && is(g_gone, tmp), "or why not, and what was written is removed");
    }
}

void harness_file_exists(void)
{
    char name[NAME + 1u];
    const char* path = any_path(name);
    any_files();
    g_at = MOST + 1u;
    bool there = file_exists(path);
    __CPROVER_assert(there == (g_at == 0u) && is(g_name, path) && g_mode == 'r' && g_open == 0 && g_writes == 0u, "whether it can be opened to read, and closed again");
}

void control_false_claim(void)
{
    char name[NAME + 1u];
    any_files();
    __CPROVER_assert(file_exists(any_path(name)), "FALSE: every file exists");
}
