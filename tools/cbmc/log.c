/* log.c -- util/log/log.h's functions under CBMC, each against what the header
 * says, whatever the C library answers (tools/cbmc/cbmc.py, VERIFY-389).
 *
 * One harness a function, harness_<function>. The four functions of <stdio.h>
 * that a line goes through are the harness's: they note what is written, where,
 * and in which order, and one of them, any, may fail. A line is its level's
 * prefix, the text, a newline, and what the stream holds given to the system.
 *
 * control_false_claim states something false of log_msg, and must fail: a run
 * in which CBMC finds nothing wrong there means nothing.
 */
#include "util/log/log.h"

u32 nondet_u32(void);
bool nondet_bool(void);

static FILE g_file[3];              /* a stream, stdout and stderr */
static FILE* g_to;                  /* where all of it went */
static const char *g_prefix, *g_format;
static int g_first;                 /* what the format's first argument was */
static u32 g_step, g_fails;         /* how far the line came, and where it fails: 4 for nowhere */

static bool step(u32 k, FILE* f)
{
    __CPROVER_assert(g_step == k && (k == 0u || f == g_to), "in this order, each once, and to one stream");
    g_to = f;
    if (g_fails == k) return false;
    g_step++;
    return true;
}

int fputs(const char* s, FILE* f)  { g_prefix = s; return step(0u, f) ? 1 : EOF; }
int vfprintf(FILE* f, const char* fmt, va_list args)
{
    g_format = fmt;
    g_first = (fmt[0] == '%' && fmt[1] == 'd') ? va_arg(args, int) : 0;
    return step(1u, f) ? 1 : -1;
}
int fputc(int c, FILE* f)          { __CPROVER_assert(c == '\n', "a newline"); return step(2u, f) ? c : EOF; }
int fflush(FILE* f)                { return step(3u, f) ? 0 : EOF; }

static log_level any_level(void)
{
    u32 k = nondet_u32();
    __CPROVER_assume(k <= 2u);
    return k == 0u ? LOG_LEVEL_INFO : k == 1u ? LOG_LEVEL_WARN : LOG_LEVEL_ERROR;
}

static void any_answers(void)
{
    stdout = &g_file[1];
    stderr = &g_file[2];
    g_to = NULL;
    g_step = 0u;
    g_fails = nondet_u32();
    __CPROVER_assume(g_fails <= 4u);
}

static bool begins(const char* s, const char* with)
{
    usize i = 0u;
    while (with[i] != '\0' && s[i] == with[i]) i++;
    return with[i] == '\0' && s[i] == '\0';
}

/* A line of this level on this stream, as far as the C library let it come. */
static void a_line(result_bool_Error r, log_level level, FILE* to)
{
    __CPROVER_assert(g_to == to, "to the stream it is for");
    __CPROVER_assert(begins(g_prefix, level == LOG_LEVEL_INFO ? "[INFO] " : level == LOG_LEVEL_WARN ? "[WARN] " : "[ERROR] "), "the level's prefix first");
    if (g_fails < 4u)
        __CPROVER_assert(result_bool_Error_is_err(r) && result_bool_Error_unwrap_err(r) == ERR_IO_FAILED && g_step == g_fails, "a failure is said, and nothing written after it");
    else
        __CPROVER_assert(result_bool_Error_is_ok(r) && result_bool_Error_unwrap(r) && g_step == 4u, "else the whole line, given to the system");
}

static void refused(result_bool_Error r)
{
    __CPROVER_assert(result_bool_Error_is_err(r) && result_bool_Error_unwrap_err(r) == ERR_INVALID_ARG && g_to == NULL, "refused, and nothing written");
}

static result_bool_Error by_list(FILE* f, log_level level, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    result_bool_Error r = log_vfmt_to(f, level, fmt, args);
    va_end(args);
    return r;
}

void harness_log_vfmt_to(void)
{
    log_level level = any_level();
    int n = (int)nondet_u32();
    any_answers();
    a_line(by_list(&g_file[0], level, "%d", n), level, &g_file[0]);
    __CPROVER_assert(g_fails < 1u || g_first == n, "the text made of the arguments");
    any_answers();
    refused(by_list(NULL, level, "%d", n));
    refused(by_list(&g_file[0], level, NULL, n));
}

void harness_log_fmt_to(void)
{
    log_level level = any_level();
    int n = (int)nondet_u32();
    any_answers();
    a_line(log_fmt_to(&g_file[0], level, "%d", n), level, &g_file[0]);
    __CPROVER_assert(g_fails < 1u || g_first == n, "the text made of the arguments");
    any_answers();
    refused(log_fmt_to(NULL, level, "%d", n));
}

void harness_log_to(void)
{
    log_level level = any_level();
    any_answers();
    a_line(log_to(&g_file[0], level, "a text"), level, &g_file[0]);
    __CPROVER_assert(g_fails < 1u || begins(g_format, "%s"), "a text is no format");
    any_answers();
    refused(log_to(NULL, level, "a text"));
    refused(log_to(&g_file[0], level, NULL));
}

void harness_log_fmt(void)
{
    log_level level = any_level();
    int n = (int)nondet_u32();
    any_answers();
    a_line(log_fmt(level, "%d", n), level, level == LOG_LEVEL_ERROR ? stderr : stdout);
    __CPROVER_assert(g_fails < 1u || g_first == n, "the text made of the arguments");
}

void harness_log_msg(void)
{
    log_level level = any_level();
    any_answers();
    a_line(log_msg(level, "a text"), level, level == LOG_LEVEL_ERROR ? stderr : stdout);
    __CPROVER_assert(g_fails < 1u || begins(g_format, "%s"), "a text is no format");
    any_answers();
    refused(log_msg(level, NULL));
}

void control_false_claim(void)
{
    any_answers();
    __CPROVER_assert(result_bool_Error_is_ok(log_msg(LOG_LEVEL_INFO, "a text")), "FALSE: no line ever fails");
}
