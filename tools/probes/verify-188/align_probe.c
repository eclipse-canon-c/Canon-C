/*
 * align_probe.c -- VERIFY-188's probe (to-do item '36): which alignment
 * checks a processor makes, as QEMU's user mode runs it or as the
 * processor itself does.
 *
 * Each test makes one access, an instruction written out in assembly so
 * that no compiler chooses another, at an address the instruction may
 * require aligned: a plain load, a load of two registers or of many, an
 * exclusive or atomic access, and on AArch64 a store through a stack
 * pointer that is not 16-byte aligned. It runs in a child process; the
 * child catches SIGBUS, SIGSEGV and SIGILL and reports the signal and its
 * si_code, or "ok" and the value it read. The parent prints one line a
 * test:
 *
 *     <test>: ok 0x...                 the access completed
 *     <test>: SIGBUS code 1 (BUS_ADRALN)   the access faulted
 *
 * and a last line counting them. It is an experiment, not a test of the
 * library: Canon-C makes no such access. Build it static, with the
 * target's GCC, and run it under qemu-<arch> or on the processor.
 */
#define _GNU_SOURCE
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>

static unsigned char buf[128] __attribute__((aligned(64)));

static void put(const char *s) { (void)!write(1, s, strlen(s)); }

static void put_int(long v) {
    char t[24], *e = t + sizeof t, *p = e;
    int neg = v < 0;
    unsigned long u = neg ? (unsigned long)(-v) : (unsigned long)v;
    do { *--p = (char)('0' + u % 10); u /= 10; } while (u);
    if (neg) *--p = '-';
    (void)!write(1, p, (size_t)(e - p));
}

static const char *code_name(int sig, int code) {
    if (sig == SIGBUS) {
        if (code == BUS_ADRALN) return "BUS_ADRALN";
        if (code == BUS_ADRERR) return "BUS_ADRERR";
        if (code == BUS_OBJERR) return "BUS_OBJERR";
    } else if (sig == SIGSEGV) {
        if (code == SEGV_MAPERR) return "SEGV_MAPERR";
        if (code == SEGV_ACCERR) return "SEGV_ACCERR";
    } else if (sig == SIGILL) {
        if (code == ILL_ILLOPC) return "ILL_ILLOPC";
        if (code == ILL_ILLOPN) return "ILL_ILLOPN";
        if (code == ILL_PRVOPC) return "ILL_PRVOPC";
    }
    return "other";
}

/* In the child: report the fault and leave. write() is safe here. */
static void on_fault(int sig, siginfo_t *si, void *ctx) {
    (void)ctx;
    put(sig == SIGBUS ? "SIGBUS" : sig == SIGSEGV ? "SIGSEGV" : sig == SIGILL ? "SIGILL" : "SIG?");
    put(" code ");
    put_int(si->si_code);
    put(" (");
    put(code_name(sig, si->si_code));
    put(")\n");
    _exit(3);
}

typedef uint64_t (*test_fn)(void);

static void run(const char *name, test_fn fn) {
    fflush(stdout);
    put(name);
    put(": ");
    pid_t pid = fork();
    if (pid == 0) {
        struct sigaction sa;
        memset(&sa, 0, sizeof sa);
        sa.sa_sigaction = on_fault;
        sa.sa_flags = SA_SIGINFO;
        sigaction(SIGBUS, &sa, NULL);
        sigaction(SIGSEGV, &sa, NULL);
        sigaction(SIGILL, &sa, NULL);
        uint64_t v = fn();
        char hex[19] = "0x";
        for (int i = 0; i < 16; i++)
            hex[2 + i] = "0123456789abcdef"[(v >> (60 - 4 * i)) & 15];
        hex[18] = 0;
        put("ok ");
        put(hex);
        put("\n");
        _exit(0);
    }
    int st = 0;
    waitpid(pid, &st, 0);
    if (WIFSIGNALED(st)) {
        put("killed by signal ");
        put_int(WTERMSIG(st));
        put("\n");
    } else if (WEXITSTATUS(st) != 0 && WEXITSTATUS(st) != 3) {
        put("exit ");
        put_int(WEXITSTATUS(st));
        put("\n");
    }
}

#define AT(k) ((void *)(buf + 64 + (k)))

#if defined(__aarch64__)
#define ARCH "aarch64"
static uint64_t t_ldr_x(void) { uint64_t v; __asm__ volatile("ldr %x0, [%1]" : "=r"(v) : "r"(AT(1)) : "memory"); return v; }
static uint64_t t_ldp_x(void) { uint64_t a, b; __asm__ volatile("ldp %x0, %x1, [%2]" : "=&r"(a), "=r"(b) : "r"(AT(1)) : "memory"); return a ^ b; }
static uint64_t t_ldar_x(void) { uint64_t v; __asm__ volatile("ldar %x0, [%1]" : "=r"(v) : "r"(AT(1)) : "memory"); return v; }
static uint64_t t_ldxr_x(void) { uint64_t v; __asm__ volatile("ldxr %x0, [%1]\n\tclrex" : "=r"(v) : "r"(AT(1)) : "memory"); return v; }
static uint64_t t_ldxr_w(void) { uint32_t v; __asm__ volatile("ldxr %w0, [%1]\n\tclrex" : "=r"(v) : "r"(AT(2)) : "memory"); return v; }
static uint64_t t_ldadd_w1(void) { uint32_t v, one = 1; __asm__ volatile(".arch_extension lse\n\tldadd %w1, %w0, [%2]" : "=r"(v) : "r"(one), "r"(AT(1)) : "memory"); return v; }
static uint64_t t_ldadd_w14(void) { uint32_t v, one = 1; __asm__ volatile(".arch_extension lse\n\tldadd %w1, %w0, [%2]" : "=r"(v) : "r"(one), "r"(AT(14)) : "memory"); return v; }
static uint64_t t_sp(void) {
    __asm__ volatile("sub sp, sp, #8\n\tstr xzr, [sp]\n\tadd sp, sp, #8" ::: "memory");
    return 0;
}
static const struct { const char *name; test_fn fn; } tests[] = {
    {"ldr x @+1", t_ldr_x}, {"ldp x @+1", t_ldp_x}, {"ldar x @+1", t_ldar_x},
    {"ldxr x @+1", t_ldxr_x}, {"ldxr w @+2", t_ldxr_w},
    {"ldadd w @+1 (LSE)", t_ldadd_w1}, {"ldadd w @+14 (LSE, across 16 bytes)", t_ldadd_w14},
    {"str through sp - 8", t_sp},
};
#elif defined(__arm__)
#define ARCH "arm"
static uint64_t t_ldr(void) { uint32_t v; __asm__ volatile("ldr %0, [%1]" : "=r"(v) : "r"(AT(1)) : "memory"); return v; }
static uint64_t t_ldrh(void) { uint32_t v; __asm__ volatile("ldrh %0, [%1]" : "=r"(v) : "r"(AT(1)) : "memory"); return v; }
static uint64_t t_ldrd(void) {
    uint32_t a, b;
    __asm__ volatile("ldrd r2, r3, [%2]\n\tmov %0, r2\n\tmov %1, r3" : "=r"(a), "=r"(b) : "r"(AT(2)) : "r2", "r3", "memory");
    return ((uint64_t)a << 32) | b;
}
static uint64_t t_ldm(void) {
    uint32_t a, b;
    __asm__ volatile("ldm %2, {r2, r3}\n\tmov %0, r2\n\tmov %1, r3" : "=r"(a), "=r"(b) : "r"(AT(2)) : "r2", "r3", "memory");
    return ((uint64_t)a << 32) | b;
}
static uint64_t t_ldrex(void) { uint32_t v; __asm__ volatile("ldrex %0, [%1]\n\tclrex" : "=r"(v) : "r"(AT(2)) : "memory"); return v; }
static uint64_t t_vldr(void) {
    uint64_t v;
    __asm__ volatile("vldr d7, [%1]\n\tvmov %Q0, %R0, d7" : "=r"(v) : "r"(AT(2)) : "d7", "memory");
    return v;
}
static const struct { const char *name; test_fn fn; } tests[] = {
    {"ldr @+1", t_ldr}, {"ldrh @+1", t_ldrh}, {"ldrd @+2", t_ldrd}, {"ldm @+2", t_ldm},
    {"ldrex @+2", t_ldrex}, {"vldr d @+2", t_vldr},
};
#elif defined(__powerpc__) && !defined(__powerpc64__)
#define ARCH "ppc"
static uint64_t t_lwz(void) { uint32_t v; __asm__ volatile("lwz %0, 0(%1)" : "=r"(v) : "b"(AT(1)) : "memory"); return v; }
static uint64_t t_lhz(void) { uint32_t v; __asm__ volatile("lhz %0, 0(%1)" : "=r"(v) : "b"(AT(1)) : "memory"); return v; }
static uint64_t t_lfd(void) {
    double d; uint64_t v;
    __asm__ volatile("lfd %0, 0(%1)" : "=d"(d) : "b"(AT(1)) : "memory");
    memcpy(&v, &d, sizeof v);
    return v;
}
static uint64_t t_lwarx(void) { uint32_t v; __asm__ volatile("lwarx %0, 0, %1" : "=r"(v) : "r"(AT(2)) : "memory"); return v; }
static const struct { const char *name; test_fn fn; } tests[] = {
    {"lwz @+1", t_lwz}, {"lhz @+1", t_lhz}, {"lfd @+1", t_lfd}, {"lwarx @+2", t_lwarx},
};
#elif defined(__s390x__)
#define ARCH "s390x"
static uint64_t t_l(void) { uint32_t v; __asm__ volatile("l %0, 0(%1)" : "=d"(v) : "a"(AT(1)) : "memory"); return v; }
static uint64_t t_lg(void) { uint64_t v; __asm__ volatile("lg %0, 0(%1)" : "=d"(v) : "a"(AT(1)) : "memory"); return v; }
static uint64_t t_cs(void) {
    uint32_t old = 0, nw = 1;
    __asm__ volatile("cs %0, %2, 0(%1)" : "+d"(old) : "a"(AT(2)), "d"(nw) : "cc", "memory");
    return old;
}
static uint64_t t_csg(void) {
    uint64_t old = 0, nw = 1;
    __asm__ volatile("csg %0, %2, 0(%1)" : "+d"(old) : "a"(AT(4)), "d"(nw) : "cc", "memory");
    return old;
}
static const struct { const char *name; test_fn fn; } tests[] = {
    {"l @+1", t_l}, {"lg @+1", t_lg}, {"cs @+2", t_cs}, {"csg @+4", t_csg},
};
#elif defined(__riscv) && __riscv_xlen == 64
#define ARCH "riscv64"
static uint64_t t_lw(void) { uint32_t v; __asm__ volatile("lw %0, 0(%1)" : "=r"(v) : "r"(AT(1)) : "memory"); return v; }
static uint64_t t_ld(void) { uint64_t v; __asm__ volatile("ld %0, 0(%1)" : "=r"(v) : "r"(AT(1)) : "memory"); return v; }
static uint64_t t_lrw(void) { uint32_t v; __asm__ volatile("lr.w %0, (%1)" : "=r"(v) : "r"(AT(2)) : "memory"); return v; }
static uint64_t t_amoadd(void) { uint32_t v, one = 1; __asm__ volatile("amoadd.w %0, %1, (%2)" : "=r"(v) : "r"(one), "r"(AT(2)) : "memory"); return v; }
static const struct { const char *name; test_fn fn; } tests[] = {
    {"lw @+1", t_lw}, {"ld @+1", t_ld}, {"lr.w @+2", t_lrw}, {"amoadd.w @+2", t_amoadd},
};
#elif defined(__x86_64__)
#define ARCH "x86_64"
static uint64_t t_mov(void) { uint64_t v; __asm__ volatile("movq (%1), %0" : "=r"(v) : "r"(AT(1)) : "memory"); return v; }
static uint64_t t_xadd(void) { uint32_t v = 1; __asm__ volatile("lock xaddl %0, (%1)" : "+r"(v) : "r"(AT(1)) : "memory"); return v; }
static uint64_t t_cmpxchg(void) {
    uint64_t old = 0, nw = 1;
    __asm__ volatile("lock cmpxchgq %2, (%1)" : "+a"(old) : "r"(AT(1)), "r"(nw) : "memory", "cc");
    return old;
}
static const struct { const char *name; test_fn fn; } tests[] = {
    {"mov q @+1", t_mov}, {"lock xadd l @+1", t_xadd}, {"lock cmpxchg q @+1", t_cmpxchg},
};
#else
#error "align_probe.c: no tests for this architecture"
#endif

int main(void) {
    for (unsigned i = 0; i < sizeof buf; i++)
        buf[i] = (unsigned char)i;
    unsigned n = sizeof tests / sizeof tests[0];
    /* The machine the kernel, or QEMU, says this process runs on: to 32-bit
     * Arm code, QEMU says armv7l, and an arm64 kernel running it itself
     * aarch64, or armv8l under linux32 (VERIFY-188's run 1). */
    struct utsname u;
    put("arch " ARCH ", uname ");
    put(uname(&u) == 0 ? u.machine : "?");
    put(", ");
    put_int((long)n);
    put(" tests\n");
    for (unsigned i = 0; i < n; i++)
        run(tests[i].name, tests[i].fn);
    put("done\n");
    return 0;
}
