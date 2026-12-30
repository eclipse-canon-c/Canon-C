#!/usr/bin/env python3
"""examples.py: the examples in the headers' comments, built and run
(VERIFY-387). Run from the repository root; 17 · README examples runs it.

Every block of code in a comment of core/, semantics/, data/, algo/, util/ and
integrations/, between ```c and ``` or @code and @endcode, is an example. Each
is made a program, compiled with each compiler at the project's warnings and,
unless its setup says otherwise, run.

What a block leaves to the program around it is its setup. The files beside
this script hold them, one for each folder of the library, as units: a line
`// header: PATH`, then for each block of it that needs one a line
`// block: N`, N counted from 1 in the header, and what follows to the next.
A block with no unit is a program as it stands. In a unit

    // with: M          the header's block M goes before: the example goes on from it
    // in: C            statements before the block's
    // holds: EXPR      what is true after them, as the header says; the
                        program fails if it is not
    // then: C          statements after that, to give back what it took
    // flags: ...       more for the compilers, with the reason below it
    // apart: WHY       a comment after an empty line starts a part of its own,
                        with a scope of its own
    // compiled: WHY    not run, and why
    the rest            the names of the program's that the block uses, at file
                        scope: before what the block has there, or where a line
                        /*@FILE@*/ says, the unit's text around it

The block's lines go to file scope or into main: a directive, a definition of a
macro of the library's, a type and a function to the first, a statement to the
second, in their order. "{ ... }" is an empty block. A header that the block
does not include is included first.

What the tool holds without a unit:
  - a line "EXPR;  // -> VALUE", with the arrow the headers use, has that value,
    and so has "bool NAME = EXPR;  // true", or false;
  - a block that names files, "// In tasks.h:" and then "// In tasks.c", say, is
    those files, built with one that uses them, its own main.c or the unit's.
    task.h and my_types.h, beside this script, are the program's own headers;
  - a block of one prototype, "VecType fn(...);", at a macro IMPL_VEC_X of the
    library's, is the type of the function that the macro makes, at int.

    CANON_EXAMPLES_CC   the compilers, by name (gcc clang)
    examples.py [TEXT]  only the blocks of the headers whose path has TEXT
"""
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.getcwd()
HERE = os.path.dirname(os.path.abspath(__file__))
FOLDERS = ('core', 'semantics', 'data', 'algo', 'util', 'integrations')
FLAGS = ['-std=c99', '-D_POSIX_C_SOURCE=200809L', '-Wall', '-Wextra', '-Werror', '-Wno-unused', '-Wno-unused-parameter']
ARROW = '\u2192'
LABEL = re.compile(r'^\w+:$')
KEYS = ('with', 'in', 'holds', 'then', 'flags', 'apart', 'compiled')
FILE_NAME = re.compile(r'^// (?:In )?(\w*\.[hc])\b')      # "// In tasks.h:", "// main.c", "// In .c file"
CHECK = ('#include <stdio.h>\n'
         '#define EXAMPLE_HOLDS(e, at) do { if (!(e)) { fprintf(stderr, "%s: does not hold: %s\\n", '
         'at, #e); return 99; } } while (0)\n')
IMPL = '#define CANON_CONTRACT_IMPL\n#include "core/primitives/contract.h"\ntypedef int example_unit;\n'


def headers():
    out = []
    for top in FOLDERS:
        for d, _, files in os.walk(os.path.join(ROOT, top)):
            out += [os.path.relpath(os.path.join(d, f), ROOT) for f in files if f.endswith('.h')]
    return sorted(out)


def blocks(path):
    """The blocks of code in the header's comments: (line of the first line, lines)."""
    lines, out, i = open(os.path.join(ROOT, path), encoding='utf-8').read().split('\n'), [], 0
    while i < len(lines):
        if re.match(r'^\s*\*?\s*(```c|@code)\s*$', lines[i]):
            j = i + 1
            while not re.match(r'^\s*\*?\s*(```|@endcode)\s*$', lines[j]):
                j += 1
            text = [re.sub(r'^\s*\*( |$)', '', x) for x in lines[i + 1:j]]
            deep = min(len(x) - len(x.lstrip()) for x in text if x.strip() and not LABEL.match(x))
            out.append((i + 2, [x if LABEL.match(x) else x[deep:] for x in text]))
            i = j
        i += 1
    return out


def new_unit(at):
    return dict({k: [] for k in KEYS}, text=[], at=at)


def units():
    """(header, N) -> its setup: {with, in, holds, then, flags, apart, compiled, text}."""
    out = {}
    for name in sorted(os.listdir(HERE)):
        if not name.endswith('.c'):
            continue
        header = unit = None
        for k, line in enumerate(open(os.path.join(HERE, name), encoding='utf-8').read().split('\n'), 1):
            m = re.match(rf'^// (header|block|{"|".join(KEYS)}): (.*)$', line)
            if m and m.group(1) == 'header':
                header, unit = m.group(2).strip(), None
            elif m and m.group(1) == 'block':
                unit = new_unit(f'{name}:{k}')
                if (header, int(m.group(2))) in out:
                    sys.exit(f'FAIL: {name}:{k}: block {m.group(2)} of {header} has two units')
                out[(header, int(m.group(2)))] = unit
            elif m and unit is not None:
                unit[m.group(1)].append(m.group(2).strip())
            elif unit is not None:
                unit['text'].append(line)
    return out


FILE_LINE = re.compile(r'^(#|(DEFINE|DECLARE|CANON|TRACK)_\w+\(|typedef\b|static\b|static_require\()')
FUNCTION = re.compile(r'^(?!(?:if|else|while|for|switch|do|return|case|default|[A-Z][A-Z_]+)\b)'
                      r'[A-Za-z_][\w ()*]*[\w*)] +\*?\w+\(.*[\w*)]\)\s*\{')


def split(first, body):
    """The block's lines at file scope and those in main, each with its line."""
    top, inside, i = [], [], 0
    while i < len(body):
        line, start = body[i], i
        joined = line
        while i + 1 < len(body) and joined.count('(') > joined.count(')') and not line.startswith('#'):
            i += 1
            joined += ' ' + body[i].strip()
        if FILE_LINE.match(line) or FUNCTION.match(joined):
            while body[i].endswith('\\'):
                i += 1
            if FUNCTION.match(joined) and joined.count('{') > joined.count('}'):
                while not re.match(r'^\}', body[i]):
                    i += 1
            top += [(first + n, body[n]) for n in range(start, i + 1)]
        else:
            i = start
            inside.append((first + i, line))
        i += 1
    return top, inside


def said(line):
    """The check of a line "EXPR;  // -> VALUE", or none."""
    m = (re.match(rf'^\s*(.*?);?\s*// {ARROW} (-?\w+(?:\.\w+)?)', line)
         or re.match(r'^\s*(bool \w+\s*= .*);\s*// (true|false)\b', line))
    if not m:
        return None
    expr, value = m.groups()
    named = re.match(r'^(?:[A-Za-z_]\w* )*([A-Za-z_]\w*)\s*= .*$', expr)
    return f'({named.group(1) if named else expr}) == {value}'


def lines_of(path, part, checks=False):
    out = []
    for i, (k, line) in enumerate(part):
        text = re.sub(r'\.\.\.(?: [a-z ]+ \.\.\.)? \}', '}', line)        # what a body leaves out
        over = line.strip().startswith('// ' + ARROW) and i     # what the line above gives
        check = said(part[i - 1][1] + ' ' + line if over else line) if checks else None
        if check and not over and not re.search(r';\s*//', line):
            text = ''                      # an expression alone, not a statement
        out += [f'#line {k} "{path}"', text]
        if check:
            out.append(f'EXAMPLE_HOLDS({check}, "{path}:{k}");')
    return out


def apart(path, inside):
    """The statements, those from each comment after an empty line in a scope of their own."""
    out, part = [], []
    for i, (k, line) in enumerate(inside):
        if part and line.startswith('//') and not inside[i - 1][1].strip():
            out += ['{', *lines_of(path, part, True), '}']
            part = []
        part.append((k, line))
    return out + ['{', *lines_of(path, part, True), '}']


def program(path, first, body, unit, others):
    """The block's program: name -> text."""
    before_top, before_in = [], []
    for m in unit['with']:
        t, s = split(*others[int(m) - 1])
        before_top += t
        before_in += s
    top, inside = split(first, body)
    n = 0
    while n < len(top) and (top[n][1].startswith('#') or not top[n][1].strip()):
        n += 1
    own = [] if any(x.lstrip().startswith('#include "') for _, x in before_top + top) else [f'#include "{path}"']
    text = unit['text']
    marks = [i for i, x in enumerate(text) if x.strip() == '/*@FILE@*/']
    at = f'#line 1 "tools/header_examples/{unit["at"].split(":")[0]}"'
    if marks:
        file = ([at] + text[:marks[0]] + lines_of(path, before_top) + lines_of(path, top)
                + text[marks[0] + 1:])
    else:
        file = (own + (lines_of(path, before_top) if before_top else []) + lines_of(path, top[:n])
                + [at] + text + lines_of(path, top[n:]))
    within = lines_of(path, inside, True)
    if unit['apart']:
        within = apart(path, inside)
    main = (['int main(void) {'] + lines_of(path, before_in, True) + unit['in'] + ['{'] + within
            + [f'EXAMPLE_HOLDS({e}, "{path}:{first}");' for e in unit['holds']] + unit['then']
            + ['}', 'return 0;', '}'])
    return CHECK + '\n'.join(file + main) + '\n'


def several(path, first, body, unit):
    """The files that the block names, and the program that uses them."""
    out, name = {}, None
    for k, line in enumerate(body):
        m = FILE_NAME.match(line)
        if m:
            name = m.group(1) if not m.group(1).startswith('.') else 'example' + m.group(1)
            out[name] = [first + k, []]
        out[name][1].append(line)
    header = next(n for n in out if n.endswith('.h'))
    at, main_ = out.pop('main.c', (first, [f'#include "{header}"']))
    guard = header.replace('.', '_').upper()
    files = {n: '\n'.join([f'#ifndef {guard}', f'#define {guard}'] * n.endswith('.h') + [f'#line {k} "{path}"']
                          + lines + ['#endif'] * n.endswith('.h')) + '\n' for n, (k, lines) in out.items()}
    return dict(files, **{'main.c': program(path, at, main_, unit, [])})


def prototype(path, first, body, whole):
    """The program that holds a block of one prototype to the function that the
    macro below it makes at int, or None."""
    line = body[0] if len(body) == 1 else ''
    m = re.match(r'^(.*?)\bfn(_alloc)?\((.*)\);$', line)
    if not m:
        return None
    macro = next((x for x in whole[first:] if x.startswith('#define IMPL_')), '')
    name = re.match(r'#define IMPL_([A-Z]+)_(\w+)\(', macro)
    if not name:
        return None
    family, what = name.group(1).lower(), name.group(2).lower()
    return family, f'{family}_int_{what}', re.sub(r'\bfn(_alloc)?\(', 'example_fn(', line)


FAMILY = {'vec': '''#include <stdlib.h>
#include "semantics/option/option.h"
#include "data/vec/vec.h"
#include "data/vec/vec_fmt.h"
#include "data/vec/vec_range.h"
CANON_OPTION(int)
DEFINE_VEC(static inline, int)
DEFINE_VEC_FMT(static inline, int)
DEFINE_VEC_RANGE(static inline, int)
typedef vec_int VecType;
typedef vec_int_iter IterType;
typedef vec_int_slice SliceType;
typedef option_int OptionType;
typedef int type;
''', 'deque': '''#include "semantics/option/option.h"
#include "data/deque/deque.h"
CANON_OPTION(int)
DEFINE_DEQUE(static inline, int)
typedef deque_int DequeType;
typedef option_int OptionType;
typedef int type;
'''}


def run(cmd, cwd=None):
    p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, errors='replace', timeout=120)
    return p.returncode, (p.stdout + p.stderr).rstrip()


def main(argv):
    ccs = os.environ.get('CANON_EXAMPLES_CC', 'gcc clang').split()
    for cc in ccs:
        print(f'{cc}: {run([cc, "--version"])[1].splitlines()[0]}')
    setups, used = units(), set()
    count = {'run': 0, 'compiled': 0, 'prototype': 0}
    fails = files = held = 0
    with tempfile.TemporaryDirectory() as tmp:
        with open(os.path.join(tmp, 'impl.c'), 'w', encoding='utf-8') as f:
            f.write(IMPL)
        for path in headers():
            if argv and argv[0] not in path:
                continue
            found = blocks(path)
            files += bool(found)
            whole = open(os.path.join(ROOT, path), encoding='utf-8').read().split('\n')
            for n, (first, body) in enumerate(found, 1):
                unit = setups.get((path, n))
                used.add((path, n))
                proto = None if unit else prototype(path, first, body, whole)
                unit = unit or new_unit('none:0')
                if proto:
                    family, name, line = proto
                    program_ = {'main.c': FAMILY[family] + f'#line {first} "{path}"\n{line}\n'
                                f'extern __typeof__({name})* example_same;\n'
                                'extern __typeof__(example_fn)* example_same;\nint main(void) { return 0; }\n'}
                elif FILE_NAME.match(body[0]):
                    program_ = several(path, first, body, unit)
                else:
                    program_ = {'main.c': program(path, first, body, unit, found)}
                kind = 'prototype' if proto else 'compiled' if unit['compiled'] else 'run'
                here = os.path.join(tmp, 'x')
                os.makedirs(here, exist_ok=True)
                for f, text in program_.items():
                    with open(os.path.join(here, f), 'w', encoding='utf-8') as g:
                        g.write(text)
                ok = True
                for cc in ccs:
                    cmd = [cc, *FLAGS, *' '.join(unit['flags']).split(), '-I', ROOT, '-I', here, '-I', HERE]
                    src = [os.path.join(here, f) for f in program_ if f.endswith('.c')]
                    exe = os.path.join(here, 'x')
                    st, out = run(cmd + (['-fsyntax-only', *src] if kind != 'run' else
                                         [*src, os.path.join(tmp, 'impl.c'), '-o', exe, '-lm']))
                    if st == 0 and kind == 'run':
                        st, out = run([exe], here)
                    if st != 0:
                        fails, ok = fails + 1, False
                        print(f'FAIL: {path}:{first}, block {n}, {cc}: '
                              + ('exit status ' + str(st) if kind == 'run' and out.count('error') == 0 else
                                 'does not compile') + '\n' + '\n'.join('    ' + x for x in out.splitlines()[:14]))
                        break
                count[kind] += ok
                if ok and kind == 'run':
                    held += sum(text.count('\nEXAMPLE_HOLDS(') for text in program_.values())
                for f in program_:
                    os.remove(os.path.join(here, f))
        if not argv:
            for path, n in sorted(set(setups) - used):
                fails += 1
                print(f'FAIL: tools/header_examples: no block {n} in {path}')
    summary = (f"the headers' examples, with {' and '.join(ccs)}: {count['run']} programs built and run, "
               f"in which {held} statements of theirs hold; {count['compiled']} built only; "
               f"{count['prototype']} prototypes as the macros make them; "
               f'{sum(count.values())} blocks of {files} headers, {fails} failed')
    print(summary)
    if os.environ.get('GITHUB_ACTIONS'):
        print(f'::notice title=headers::{summary}')
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
