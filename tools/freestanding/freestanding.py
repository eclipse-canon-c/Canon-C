#!/usr/bin/env python3
"""freestanding.py: the headers a build without a C library can use (to-do
item '34, VERIFY-177 and VERIFY-178). Run from the repository root; 2 ·
Platforms' job freestanding runs it.

A freestanding build has C99's freestanding headers, <float.h>, <iso646.h>,
<limits.h>, <stdarg.h>, <stdbool.h>, <stddef.h> and <stdint.h> (C99 4p6),
and from its environment memcpy, memmove, memset and memcmp, which GCC
requires of it (its manual, "C Language"), and strlen, which C23 requires
of a freestanding implementation; core/primitives/memops.h declares the
five. With CANON_FREESTANDING defined, contract.h asks for nothing more: no
<stdio.h>, no <stdlib.h>, and no default handler, the program installing
its own. And there is no heap: memory.h has no <stdlib.h>, mem_alloc,
mem_free, mem_alloc_array_checked or their two macros, the vec no
vec_T_alloc or vec_T_free, and util/str no cstr_alloc_* or cstr_free. For
each compiler:

  Part 1  every public header, alone, at x86-64 and at i386 (-m32), with
          -ffreestanding, the compiler's own headers only (-nostdinc, and
          its include directory), CANON_FREESTANDING and the project's
          warning flags: each pinned freestanding compiles, and the system
          headers Canon-C's files include are C99's freestanding ones; each
          other is refused, at the C library header pinned for it, which
          the compiler does not have, or at an #error of its own.
  Part 2  each freestanding one, its generic module instantiated as
          tools/size/size.py instantiates it, every function its unit
          defines kept (their addresses taken), at both targets, at -O0 and
          -O2, with -fno-stack-protector and -fno-pic, so that the calls are
          the code's: it calls memops.h's five, canon_contract_handler, and
          the compiler's helpers pinned for that compiler and target, and
          nothing else but the unit's own canon_tu_ functions, the hash and
          equality the hashmap's program supplies.
  Part 3  each other one that stops at a missing header, compiled likewise
          but hosted, at x86-64 and -O0:
          the C library's functions it calls, beyond the five and libgcc's
          helpers, are those pinned for it, by glibc's names (errno is
          __errno_location).
  Part 4  contract.h's stop, at run time, at x86-64, at -O0 and -O2, with
          and without CANON_NO_GNU_EXTENSIONS: handler.c, a hosted program
          that includes contract.h with CANON_FREESTANDING, run once for each
          of its cases. A handler installed is called with the violation's
          file, line, function, condition and message. With none installed,
          with none after contract_set_handler(NULL), and after a handler
          that returns, the program stops: at __builtin_trap(), SIGILL on
          x86, and under CANON_NO_GNU_EXTENSIONS in an endless loop, ended
          here after LOOP_SECONDS.

The public headers are those tools/tier_check.sh classifies, and the
hashmap's five, each in the unit tools/embedded_compile_check.sh compiles it
in. pins.txt holds, for every header, "freestanding", or "refused", the
header it is refused at and what Part 3 finds it calls; and the helpers. A
header that compiles and is not pinned freestanding fails Part 1, as does a
pinned one that does not, so that the list stays exact both ways.

    python3 -I tools/freestanding/freestanding.py          check, against pins.txt
    python3 -I tools/freestanding/freestanding.py measure  print pins.txt's lines, as measured

    CANON_FS_CC  the compilers, by name (gcc clang); GCC is needed in any case
"""
import os
import re
import signal
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'size'))
import size  # noqa: E402  the generic modules' instantiations (GENERIC), and the hashmap's prelude

PINS = os.path.join(ROOT, 'tools', 'freestanding', 'pins.txt')
HANDLER = 'tools/freestanding/handler.c'
WARN = ['-std=c99', '-Wall', '-Wextra', '-Wpedantic', '-Werror']
INC = []
for _d in ('.', 'core/primitives', 'core', 'semantics', 'data', 'algo', 'util',
           'integrations/autosar', 'test/integrations/autosar/stubs'):
    INC += ['-I', _d]
FREE = {'float.h', 'iso646.h', 'limits.h', 'stdarg.h', 'stdbool.h', 'stddef.h', 'stdint.h'}
ENV = {'memcpy', 'memmove', 'memset', 'memcmp', 'strlen'}
OWN = {'canon_contract_handler'}
TARGETS = [('x86_64', []), ('i386', ['-m32'])]
LEVELS = ['-O0', '-O2']
CODE = ['-fno-stack-protector', '-fno-pic']
HASHMAP = ('hashmap', 'hashmap_decl', 'hashmap_defn', 'hashmap_range', 'hashmap_fmt')
CASES = ('handler', 'returns', 'null', 'none')
LOOP_SECONDS = 2
EXPECT = re.compile(r'^before\nhandler: tools/freestanding/handler\.c:\d+ checked: x > 0: '
                    r'x must be positive\n$')


def public_headers():
    out = []
    for top in ('core', 'semantics', 'data', 'algo', 'util'):
        for d, _, files in os.walk(os.path.join(ROOT, top)):
            for f in files:
                p = os.path.relpath(os.path.join(d, f), ROOT).replace(os.sep, '/')
                if not p.endswith('.h') or re.search(r'_(impl|mangle)\.h$', p):
                    continue
                if re.fullmatch(r'data/hashmap/hashmap(_decl|_defn|_range|_fmt)?\.h', p):
                    continue
                out.append(p)
    return sorted(out) + [f'data/hashmap/{h}.h' for h in HASHMAP]


def unit(header):
    """Part 1's unit: the header alone; the hashmap's in their unit."""
    name = os.path.basename(header)[:-2]
    if header.startswith('data/hashmap/') and name in HASHMAP:
        text = size.HASHMAP_PRELUDE
        if name == 'hashmap_range':
            text += '#include "data/hashmap/hashmap.h"\n#include "test/support/hashmap_vecs.h"\n'
        elif name == 'hashmap_fmt':
            text += ('#include "data/hashmap/hashmap.h"\n#include "data/stringbuf.h"\n'
                     'bool canon_tu_fmt_key(StringBuf* sb, const u64* k);\n'
                     'bool canon_tu_fmt_val(StringBuf* sb, const int* v);\n'
                     '#define HASHMAP_FMT_KEY_FN canon_tu_fmt_key\n'
                     '#define HASHMAP_FMT_VAL_FN canon_tu_fmt_val\n')
        return text + f'#include "data/hashmap/{name}.h"\n' + size.TAIL
    return f'#include "{header}"\n' + size.TAIL


def code_unit(header):
    """Parts 2 and 3: a generic module instantiated, as size.py does."""
    if header in size.GENERIC:
        base, inst = size.GENERIC[header]
        return base + inst + size.TAIL
    return unit(header)


def keep(text, names):
    """The unit, every function it defines kept: their addresses taken."""
    if not names:
        return text
    refs = ',\n    '.join(f'(void (*)(void)){n}' for n in sorted(names))
    return text + f'void (*const canon_fs_keep_[])(void) = {{\n    {refs}\n}};\n'


def nm(obj, which):
    """An object's undefined symbols ('u'), or the functions it defines ('f')."""
    names = set()
    for line in subprocess.run(['nm', obj], capture_output=True, text=True).stdout.split('\n'):
        cells = line.split()
        if which == 'u' and len(cells) == 2 and cells[0] == 'U':
            names.add(cells[1])
        elif which == 'f' and len(cells) == 3 and cells[1] in 'tT' and '.' not in cells[2]:
            names.add(cells[2])
    return names


def first_error(err):
    m = re.search(r'error: .*', err)
    return (m.group(0) if m else (err.strip().split('\n')[0] if err.strip() else '?'))[:140]


def refused_at(err):
    """The header a compile stopped at, missing: GCC's words, or Clang's; or
    own-error, where a header of Canon-C's says that it needs the C library."""
    m = (re.search(r'fatal error: ([\w/.]+\.h): No such file or directory', err)
         or re.search(r"fatal error: '([\w/.]+\.h)' file not found", err))
    if not m and re.search(r'error: .*which a build without a C library does not have', err):
        return 'own-error'
    return f'<{m.group(1)}>' if m else None


def system_includes(err):
    """From -H's tree: the system headers a Canon-C file, or the unit, includes."""
    stack, out = [], set()
    inside = lambda p: not os.path.isabs(p) or os.path.normpath(p).startswith(ROOT + os.sep)
    for line in err.split('\n'):
        m = re.match(r'^(\.+) (.*)$', line)
        if not m:
            continue
        depth, path = len(m.group(1)), m.group(2)
        while stack and stack[-1][0] >= depth:
            stack.pop()
        if not inside(path) and (not stack or inside(stack[-1][1])):
            out.add(os.path.basename(path))
        stack.append((depth, path))
    return out


class Compiler:
    def __init__(self, cc):
        self.cc = cc
        self.name = 'clang' if 'clang' in cc else 'gcc'
        if self.name == 'clang':
            res = subprocess.run([cc, '-print-resource-dir'], capture_output=True, text=True)
            self.include = os.path.join(res.stdout.strip(), 'include')
        else:
            self.include = subprocess.run([cc, '-print-file-name=include'],
                                          capture_output=True, text=True).stdout.strip()
        p = subprocess.run([cc, '--version'], capture_output=True, text=True)
        self.version = (p.stdout or p.stderr).splitlines()[0].strip()

    def free(self, target):
        return ['-ffreestanding', '-nostdinc', '-isystem', self.include,
                '-DCANON_FREESTANDING'] + target

    def compile(self, flags, text, tmp, name='u'):
        src, obj = os.path.join(tmp, name + '.c'), os.path.join(tmp, name + '.o')
        with open(src, 'w', encoding='utf-8') as f:
            f.write(text)
        p = subprocess.run([self.cc] + flags + INC + ['-c', src, '-o', obj],
                           cwd=ROOT, capture_output=True, text=True)
        return p.returncode, p.stderr, obj


def defined_functions(gcc, header, tmp, free):
    """The functions the header's code unit defines: GCC, every inline one
    kept, without -Werror: a static function the unit does not call is one
    (dynvec's)."""
    flags = ['-std=c99'] + (gcc.free([]) if free else ['-DCANON_FREESTANDING'])
    st, err, obj = gcc.compile(flags + ['-O0', '-fkeep-inline-functions'], code_unit(header), tmp, 'names')
    if st != 0:
        return None, first_error(err)
    return {n for n in nm(obj, 'f') if not n.startswith('canon_tu_')}, None


def libgcc_helpers(gcc):
    """Every function libgcc defines, at x86-64: the compiler's helpers."""
    lib = subprocess.run([gcc.cc, '-print-libgcc-file-name'], capture_output=True, text=True).stdout.strip()
    out = subprocess.run(['nm', '--defined-only', lib], capture_output=True, text=True).stdout
    return {c[2] for c in (l.split() for l in out.split('\n')) if len(c) == 3 and c[1] == 'T'}


def read_pins():
    headers, helpers = {}, {}
    with open(PINS, encoding='utf-8') as f:
        for line in f:
            s = line.split('#', 1)[0].split()
            if not s:
                continue
            if s[0] == 'helpers':
                helpers[(s[1], s[2])] = set(s[3:]) - {'none'}
            elif s[1] == 'freestanding':
                headers[s[0]] = ('freestanding', None, set())
            else:
                headers[s[0]] = ('refused', s[2], set(s[3:]) - {'-'})
    return headers, helpers


def run_case(exe, case, loops):
    """One run of handler.c: (as expected, what happened)."""
    try:
        p = subprocess.run([exe, case], capture_output=True, text=True, timeout=LOOP_SECONDS)
    except subprocess.TimeoutExpired as e:
        out = e.stdout.decode() if isinstance(e.stdout, bytes) else (e.stdout or '')
        if case == 'handler' or not loops:
            return False, 'did not end'
        return said(case, out, 'loops')
    if case == 'handler':
        ok = p.returncode == 0 and EXPECT.match(p.stdout) is not None
        return ok, ('the handler called, with the violation' if ok
                    else f'status {p.returncode}, output {p.stdout!r}')
    if loops:
        return False, f'status {p.returncode}, where the loop was to hold it'
    if p.returncode != -signal.SIGILL:
        return False, f'status {p.returncode}, not SIGILL'
    return said(case, p.stdout, 'SIGILL')


def said(case, out, how):
    if case == 'returns':
        ok = EXPECT.match(out) is not None
        return ok, (f'the handler called, then {how}' if ok else f'output {out!r}')
    ok = out == 'before\n'
    return ok, (f'no handler called, {how}' if ok else f'output {out!r}')


def check_compiler(comp, gcc, headers, pins, tmp, cache, measured):
    """Parts 1 to 4 for one compiler: (failures, its line)."""
    fails = 0
    first = not measured['headers']

    def status(h, k=0):
        if pins is not None:
            return pins[0][h][k] if h in pins[0] else None
        return measured['headers'][h][k]

    counts = {}
    for tname, tflags in TARGETS:
        print(f'=== {comp.cc} {tname}, Part 1: every public header, freestanding ===')
        n = {'freestanding': 0, 'refused': 0}
        for h in headers:
            st, err, _ = comp.compile(WARN + comp.free(tflags) + ['-H'], unit(h), tmp)
            if st == 0:
                got = ('freestanding', None)
                extra = sorted(system_includes(err) - FREE)
                if extra:
                    print(f'FAIL: {h}: compiles, and includes {" ".join(extra)}'); fails += 1
            else:
                got = ('refused', refused_at(err))
                if got[1] is None:
                    print(f'FAIL: {h}: refused, not at a missing header: {first_error(err)}'); fails += 1
            n[got[0]] += 1
            print(f'  {got[0]:<12} {got[1] or "":<12} {h}')
            if first and tname == TARGETS[0][0]:
                measured['headers'][h] = [got[0], got[1], set()]
            if pins is not None:
                want = pins[0].get(h)
                if want is None:
                    print(f'FAIL: {h}: {got[0]}, and not in pins.txt'); fails += 1
                elif (want[0], want[1]) != got:
                    print(f'FAIL: {h}: {got[0]} {got[1] or ""}, pinned {want[0]} {want[1] or ""}')
                    fails += 1
        if pins is not None:
            for h in sorted(set(pins[0]) - set(headers)):
                print(f'FAIL: {h}: pinned, and no such header'); fails += 1
        counts[tname] = n
        print(f'  {len(headers)} headers: {n["freestanding"]} freestanding, {n["refused"]} refused')

        print(f'=== {comp.cc} {tname}, Part 2: what the freestanding ones call, at -O0 and -O2 ===')
        found = {}
        for h in headers:
            if status(h) != 'freestanding':
                continue
            if ('free', h) not in cache:
                cache[('free', h)] = defined_functions(gcc, h, tmp, True)
            names, why = cache[('free', h)]
            if names is None:
                print(f'FAIL: {h}: its unit does not compile freestanding with {gcc.cc}: {why}'); fails += 1
                continue
            for lvl in LEVELS:
                st, err, obj = comp.compile(WARN + comp.free(tflags) + CODE + [lvl], keep(code_unit(h), names), tmp)
                if st != 0:
                    print(f'FAIL: {h} {lvl}: {first_error(err)}'); fails += 1
                    continue
                for s in nm(obj, 'u') - ENV - OWN:
                    if not s.startswith('canon_tu_'):   # the unit's own, the hashmap's hash and eq
                        found.setdefault(s, set()).add(h)
        measured['helpers'][(comp.name, tname)] = set(found)
        for s in sorted(found):
            print(f'  {s}: {", ".join(sorted(found[s]))}')
        if not found:
            print('  nothing beyond the five')
        if pins is not None:
            want = pins[1].get((comp.name, tname))
            if want is None:
                print(f'FAIL: no helpers line for {comp.name} {tname}'); fails += 1
            else:
                for s in sorted(set(found) - want):
                    print(f'FAIL: {s}, called by {", ".join(sorted(found[s]))}: not pinned'); fails += 1
                for s in sorted(want - set(found)):
                    print(f'FAIL: {s}: pinned, and not called'); fails += 1

    print(f'=== {comp.cc} x86_64, Part 3: what the others call of the C library, hosted ===')
    helpers = cache.setdefault('libgcc', libgcc_helpers(gcc))
    for h in headers:
        if status(h) != 'refused' or status(h, 1) == 'own-error':
            continue
        if ('hosted', h) not in cache:
            cache[('hosted', h)] = defined_functions(gcc, h, tmp, False)
        names, why = cache[('hosted', h)]
        if names is None:
            print(f'FAIL: {h}: its unit does not compile hosted with {gcc.cc}: {why}'); fails += 1
            continue
        st, err, obj = comp.compile(WARN + ['-DCANON_FREESTANDING'] + CODE + ['-O0'], keep(code_unit(h), names), tmp)
        if st != 0:
            print(f'FAIL: {h}, hosted: {first_error(err)}'); fails += 1
            continue
        calls = {s for s in nm(obj, 'u') - ENV - OWN - helpers if not s.startswith('canon_tu_')}
        if first:
            measured['headers'][h][2] = calls
        print(f'  {h}: {" ".join(sorted(calls)) or "-"}')
        if pins is not None and h in pins[0] and pins[0][h][2] != calls:
            print(f'FAIL: {h}: calls {" ".join(sorted(calls)) or "-"}, pinned '
                  f'{" ".join(sorted(pins[0][h][2])) or "-"}'); fails += 1

    print(f'=== {comp.cc} x86_64, Part 4: contract.h\'s freestanding stop, at run time ===')
    runs = good = 0
    exe = os.path.join(tmp, 'handler')
    for lvl in LEVELS:
        for gnu in ([], ['-DCANON_NO_GNU_EXTENSIONS']):
            label = ' '.join([lvl] + gnu)
            p = subprocess.run([comp.cc] + WARN + [lvl] + gnu + INC + [HANDLER, '-o', exe],
                               cwd=ROOT, capture_output=True, text=True)
            if p.returncode != 0:
                print(f'FAIL: handler.c, {label}: {first_error(p.stderr)}'); fails += 1
                continue
            for case in CASES:
                runs += 1
                ok, what = run_case(exe, case, bool(gnu))
                good += ok
                if not ok:
                    fails += 1
                print(f'  {"" if ok else "FAIL: "}{case}, {label}: {what}')
    a, b = counts[TARGETS[0][0]], counts[TARGETS[1][0]]
    same = 'at x86-64 and i386' if a == b else f'at i386 {b["freestanding"]} and {b["refused"]}'
    line = (f'{len(headers)} headers: {a["freestanding"]} freestanding, {a["refused"]} refused, '
            f'{same}; contract.h\'s stop: {good} of {runs} runs as expected; '
            f'{fails} check(s) failed')
    return fails, line


def main(argv):
    mode = argv[1] if len(argv) > 1 else 'check'
    if mode not in ('check', 'measure') or len(argv) > 2:
        print(__doc__)
        return 2
    compilers = [Compiler(cc) for cc in os.environ.get('CANON_FS_CC', 'gcc clang').split()]
    gcc = next((c for c in compilers if c.name == 'gcc'), None) or Compiler('gcc')
    for c in compilers:
        print(f'{c.cc}: {c.version}; its own headers: {c.include}')
    headers = public_headers()
    pins = read_pins() if mode == 'check' else None
    measured = {'headers': {}, 'helpers': {}}
    total, lines, cache = 0, [], {}
    with tempfile.TemporaryDirectory(prefix='canon-fs-') as tmp:
        for comp in compilers:
            fails, line = check_compiler(comp, gcc, headers, pins, tmp, cache, measured)
            total += fails
            lines.append((comp.cc, line))
    if mode == 'measure':
        print('---- pins.txt, as measured ----')
        for h in headers:
            st, at, calls = measured['headers'][h]
            print(f'{h:<34} freestanding' if st == 'freestanding'
                  else f'{h:<34} refused       {at or "?":<13} {" ".join(sorted(calls)) or "-"}')
        for (name, t), found in sorted(measured['helpers'].items()):
            print(f'helpers {name:<5} {t:<6} {" ".join(sorted(found)) or "none"}')
        return 0
    for cc, line in lines:
        print(f'{cc}: {line}')
        if os.environ.get('GITHUB_ACTIONS'):
            print(f'::notice title=freestanding {cc}::{line}')   # VERIFY-050
    if total:
        print(f'FAIL: {total} check(s) failed')
        return 1
    print('OK')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
