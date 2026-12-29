#!/usr/bin/env python3
"""refused_check.py: what a compiler must refuse (VERIFY-385). Run from the
repository root; 2 · Platforms' job finite-math runs it.

A check at compile time that has stopped checking lets every program compile,
and no test that runs can see it. Each case here is a program that one of the
library's checks must refuse, for that check's own reason, and its twin: the
same program with the one thing right, which must compile without a warning.
With each compiler, at C99 and at C11.

    CANON_RC_CC  the compilers, by name (gcc clang)
"""
import os
import re
import subprocess
import sys
import tempfile

WARN = ['-Wall', '-Wextra', '-Wpedantic', '-Werror', '-Wno-unused-function']
INC = ['-I', '.', '-I', 'core/primitives', '-I', 'core', '-I', 'semantics']

ALLOCATORS = '''#include "core/arena.h"
#include "core/pool.h"
typedef struct { CACHE_ALIGNED int x; } Line;
bool use(Pool* p, Arena* a);
bool use(Pool* p, Arena* a) { return pool_init_type(p, a, @, 2u); }
'''
FORMAT = '''#include "data/stringbuf.h"
#include "data/convenience/dynstring.h"
bool use(StringBuf* b, DynString* d);
bool use(StringBuf* b, DynString* d) { (void)b; (void)d; return @; }
'''
BORROW = '''#include "core/arena.h"
#include "core/slice.h"
#include "semantics/borrow.h"
DEFINE_SLICE(int)
DEFINE_BORROWED_SLICE(int)
borrowed_slice_int use(slice_int s, const Arena* a);
borrowed_slice_int use(slice_int s, const Arena* a) { return borrowed_slice_int_from_lifetime(s, @, a); }
'''
OWNED = '''#include "core/ownership.h"
DEFINE_OWNED(int)
int use(owned_int* o);
int use(owned_int* o) { const int* p = @; return *p; }
'''
STATIC = '#include "core/primitives/contract.h"\n'
SIZES = '#include "core/primitives/sizes.h"\n'
CLOCK = '#include "util/stopwatch.h"\nbool use(Stopwatch* s);\nbool use(Stopwatch* s) { stopwatch_start(s); return true; }\n'

# (what, the program with @ for the one thing, wrong, right, the reason, flags)
CASES = [
    ('static_require, a false condition',
     STATIC + 'static_require(@, never);\n', '1 > 2', '2 > 1',
     r'negative width|static assertion failed', []),
    ('static_require, the same in a function',
     STATIC + 'int f(void);\nint f(void) { static_require(@, never); return 0; }\n', '1 > 2', '2 > 1',
     r'negative width|static assertion failed', []),
    ('static_require in a function, a condition that is no constant',
     STATIC + 'int f(int n);\nint f(int n) { static_require(@, positive); return n; }\n', 'n > 0', 'sizeof n > 0u',
     r'constant|not an integer', []),
    ('CANON_DEFAULT_ALIGN, no power of two', '#define CANON_DEFAULT_ALIGN ((usize)@)\n' + SIZES, '24', '32',
     r'canon_sizes_assert_default_align_is_a_power_of_two_', []),
    ('CANON_ARENA_MAX_SIZE, a limit of 0', '#define CANON_ARENA_MAX_SIZE ((usize)@)\n' + SIZES, '0', '4096',
     r'canon_sizes_assert_arena_max_size_is_not_0_', []),
    ('CANON_VEC_MAX_CAPACITY, a limit of 0', '#define CANON_VEC_MAX_CAPACITY ((usize)@)\n' + SIZES, '0', '4096',
     r'canon_sizes_assert_vec_max_capacity_is_not_0_', []),
    ('pool_init_type, a type aligned more strictly than a slot', ALLOCATORS, 'Line', 'int',
     r'array size is negative|size of (unnamed )?array.*is negative', []),
    ('stringbuf_append_fmt, an argument its format does not fit', FORMAT,
     'stringbuf_append_fmt(b, "%d", "text")', 'stringbuf_append_fmt(b, "%s", "text")', r'-W(error=)?.*format', []),
    ('dynstring_append_fmt, the same', FORMAT,
     'dynstring_append_fmt(d, "%s", 7)', 'dynstring_append_fmt(d, "%d", 7)', r'-W(error=)?.*format', []),
    ('borrowed_slice_T_from_lifetime, an owner for its lifetime', BORROW, 'a', '&a->lt',
     r'incompatible', ['-DCANON_LIFETIME_DEBUG']),
    ('owned_T, a wrapper for a pointer', OWNED, 'o', 'owned_int_borrow(o)', r'incompatible', []),
]
if sys.platform == 'linux':        # glibc hides clock_gettime under a strict -std
    CASES.append(('stopwatch.h after a system header, under a strict -std', '@' + CLOCK,
                  '#include <stdio.h>\n', '', r'util/stopwatch\.h needs clock_gettime', []))


def compile_one(cc, std, text, flags, tmp):
    src = os.path.join(tmp, 'c.c')
    with open(src, 'w', encoding='utf-8') as f:
        f.write(text)
    p = subprocess.run([cc, f'-std={std}', *WARN, *flags, *INC, '-c', src, '-o', src + '.o'],
                       capture_output=True, text=True, env=dict(os.environ, LC_ALL='C'))
    return p.returncode, p.stdout + p.stderr


def main():
    ccs = os.environ.get('CANON_RC_CC', 'gcc clang').split()
    total = 0
    with tempfile.TemporaryDirectory(prefix='canon-rc-') as tmp:
        for cc in ccs:
            p = subprocess.run([cc, '--version'], capture_output=True, text=True)
            print(f'{cc}: {(p.stdout or p.stderr).splitlines()[0].strip()}')
            fails = 0
            for std in ('c99', 'c11'):
                for what, text, wrong, right, reason, flags in CASES:
                    st, out = compile_one(cc, std, text.replace('@', wrong), flags, tmp)
                    said = [e for e in out.splitlines() if 'error' in e]
                    if st == 0:
                        print(f'FAIL: {std}: {what}: it compiles'); fails += 1
                    elif not any(re.search(reason, e) for e in said):
                        print(f'FAIL: {std}: {what}: refused, but not for that: {(said or ["?"])[0][:160]}'); fails += 1
                    else:
                        print(f'  refused: {std}: {what}')
                    st, out = compile_one(cc, std, text.replace('@', right), flags, tmp)
                    if st != 0:
                        said = [e for e in out.splitlines() if 'error' in e]
                        print(f'FAIL: {std}: {what}: its twin does not compile: {(said or ["?"])[0][:160]}'); fails += 1
            line = (f'{len(CASES)} wrong uses at C99 and at C11, each refused for its own reason, and its twin '
                    f'compiling; {fails} check(s) failed')
            total += fails
            print(f'{cc}: {line}')
            if os.environ.get('GITHUB_ACTIONS'):
                print(f'::notice title=refused {cc}::{line}')
    print(f'FAIL: {total} check(s) failed' if total else 'OK')
    return 1 if total else 0


if __name__ == '__main__':
    sys.exit(main())
