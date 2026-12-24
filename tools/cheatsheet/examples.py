#!/usr/bin/env python3
"""examples.py: CHEATSHEET.md's SAFE blocks, compiled, and its table
checked (VERIFY-318). Run from the repository root; 17 · README examples
runs it.

The cheatsheet's table of C constructs links each construct to its
entry, an anchor `<a name="c-...">` and what follows it to the next, or
says the construct's entry is "not written yet". Each entry names the
headers its forms need in a ```c block inside its "> Header" quote, and
shows each case as a RAW block, the C a porter has, and a SAFE block, its
Canon-C form ("SAFER" and "SAFE-ER" too). RAW blocks are the C to compare
with, and are not built.

Each SAFE block is compiled inside its scaffold. tools/cheatsheet/ holds
a file per entry, named by its anchor (c-var.c), with a unit per SAFE
block of the entry, in their order, each beginning with a line
`// block: N`. A unit gives what its block leaves to the program around
it: the program's own names, declared, and a function to hold statements.
It gives no header of Canon-C's: the entry's include block goes to
/*@INCLUDES@*/, so that what the entry says it needs is what it needs,
and the block's own opening comments and directives to /*@DIRECTIVES@*/.
The rest goes to /*@FILE@*/, at file scope, or /*@BODY@*/, in the
function, or, where the unit names a line of the block with `// split:`,
the part before that line to the one and the part from it to the other.
A unit's `// flags:` line adds compiler flags, each said below it. #line
directives make a diagnostic name the cheatsheet's line. Each unit is
compiled, not linked, with each compiler at -O0 and -O2, at the
project's -std=c99 -Wall -Wextra -Wpedantic -Werror but the warnings of
names not used: a fragment's names are its program's to use.

The table: each link names an entry, each entry is linked once, and each
construct without a link says "not written yet".

The table by need, "What do you need?" (VERIFY-352): each row names a
header that exists; what it says to use is a word of that header; the case
it sends to is in the entry, and that case or the entry's own head names the
header. Every public header of the library is in a row: all of core/,
semantics/, data/, algo/ and util/ but the parts of another (_decl.h,
_defn.h, _impl.h, _mangle.h) and those NOT_PUBLIC names.

    CANON_CHEATSHEET_CC  the compilers, by name (gcc clang)
"""
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.getcwd()
HERE = os.path.join(ROOT, 'tools', 'cheatsheet')
SHEET = os.path.join(ROOT, 'CHEATSHEET.md')
WARN = ['-std=c99', '-Wall', '-Wextra', '-Wpedantic', '-Werror',
        '-Wno-unused', '-Wno-unused-parameter', '-Wno-unused-but-set-parameter']
ANCHOR = re.compile(r'<a name="(c-[a-z0-9-]+)"></a>')
NOT_YET = 'not written yet'
NEED = '## What do you need?'
LAYERS = ('core', 'semantics', 'data', 'algo', 'util')
NOT_PUBLIC = {'core/primitives/memops.h'}   # <string.h>'s functions, for the library's own headers


def code_blocks(lines, start, end):
    """The ```c blocks of lines[start:end]: (quoted, line of the first
    line, lines), a quoted block's '> ' taken off."""
    out, i = [], start
    while i < end:
        s = lines[i].strip()
        if s in ('```c', '> ```c'):
            quoted = s.startswith('>')
            j, body = i + 1, []
            while j < end:
                t = lines[j]
                if quoted:
                    t = t[2:] if t.startswith('> ') else t[1:] if t.startswith('>') else t
                if t.strip().startswith('```'):
                    break
                body.append(t)
                j += 1
            out.append((quoted, i + 2, body))
            i = j
        i += 1
    return out


def entries(lines):
    """Each entry: anchor -> (line of its anchor, its include block, its
    SAFE blocks), each block (line of its first line, lines)."""
    marks = [(i, m.group(1)) for i, l in enumerate(lines) for m in [ANCHOR.match(l)] if m]
    out = {}
    for k, (i, name) in enumerate(marks):
        end = marks[k + 1][0] if k + 1 < len(marks) else len(lines)
        includes, safes = None, []
        for quoted, first, body in code_blocks(lines, i, end):
            if quoted and includes is None and body and all(
                    l.strip().startswith('#include') for l in body if l.strip()):
                includes = (first, body)
            elif not quoted and body and body[0].lstrip().startswith('/* SAFE'):
                safes.append((first, body))
        if name in out:
            sys.exit(f'FAIL: CHEATSHEET.md:{i + 1}: the anchor {name} is there twice')
        out[name] = (i + 1, includes, safes)
    return out


def table(lines):
    """The table's items: (line, construct, anchor or None, text)."""
    try:
        start = lines.index('## Table of C constructs')
    except ValueError:
        sys.exit('FAIL: CHEATSHEET.md has no "## Table of C constructs"')
    out = []
    for i in range(start + 1, len(lines)):
        l = lines[i]
        if l.strip() == '---':
            break
        if not l.startswith('- '):
            continue
        m = re.match(r'- \[(.+?)\]\(#(c-[a-z0-9-]+)\)', l)
        if m:
            out.append((i + 1, m.group(1), m.group(2), l))
        else:
            out.append((i + 1, l[2:].split(' — ')[0], None, l))
    return out


def needs(lines, ents):
    """The table by need: (rows, headers named, what is wrong)."""
    if NEED not in lines:
        return 0, 0, [f'FAIL: CHEATSHEET.md has no "{NEED}"']
    marks = sorted(line for line, _, _ in ents.values()) + [len(lines) + 1]
    rows, named, bad = 0, set(), []
    start = lines.index(NEED)
    for i in range(start + 1, len(lines)):
        l = lines[i]
        if l.startswith('## '):
            break
        if not l.startswith('| ') or l.startswith('| You need |'):
            continue
        rows += 1
        cells = [c.strip() for c in l.strip().strip('|').split('|')]
        at = f'FAIL: CHEATSHEET.md:{i + 1}:'
        if len(cells) != 4:
            bad.append(f'{at} {len(cells)} cells, not 4')
            continue
        paths = re.findall(r'`([^`]+)`', cells[2])
        texts = []
        for path in paths:
            if os.path.isfile(os.path.join(ROOT, path)):
                named.add(path)
                texts.append(open(os.path.join(ROOT, path), encoding='utf-8').read())
            else:
                bad.append(f'{at} no header {path}')
        for use in re.findall(r'`([^`]+)`', cells[1]):
            word = re.match(r'[A-Za-z_][A-Za-z0-9_]*', use)
            if word is None:
                continue                    # a compiler's or CMake's option
            pattern = re.escape(word.group(0)).replace('_T_', '_(?:<T>|##type##|##type|T|int)_')
            if not any(re.search(r'\b' + pattern + r'\b', t) for t in texts):
                bad.append(f'{at} {word.group(0)} is not in {" or ".join(paths)}')
        shown = re.match(r'\[.+?\]\(#(c-[a-z0-9-]+)\)(?:, case (\d+))?$', cells[3])
        if shown is None:
            if cells[3] not in ('its header', 'their headers'):
                bad.append(f'{at} its last cell is neither an entry nor "its header"')
            continue
        anchor, case = shown.groups()
        if anchor not in ents:
            bad.append(f'{at} no entry {anchor}')
            continue
        first = ents[anchor][0] - 1
        entry = lines[first:next(m for m in marks if m > first + 1) - 1]
        heads = [k for k, x in enumerate(entry) if x.startswith('<summary><b>')]
        mine = [k for k in heads if case and entry[k].startswith(f'<summary><b>{case} — ')]
        if case and not mine:
            bad.append(f'{at} {anchor} has no case {case}')
            continue
        said = entry[:heads[0]] if heads else entry
        if mine:
            after = [k for k in heads if k > mine[0]]
            said = said + entry[mine[0]:after[0] if after else len(entry)]
        else:
            said = entry
        text = '\n'.join(said)
        for path in paths:
            if os.path.basename(path) not in text:
                bad.append(f'{at} {anchor}{", case " + case if case else ""} does not name {path}')
    public = set()
    for layer in LAYERS:
        for folder, _, files in os.walk(os.path.join(ROOT, layer)):
            public |= {os.path.relpath(os.path.join(folder, f), ROOT).replace(os.sep, '/')
                       for f in files if f.endswith('.h')
                       and not re.search(r'_(decl|defn|impl|mangle)\.h$', f)}
    for path in sorted(public - NOT_PUBLIC - named):
        bad.append(f'FAIL: CHEATSHEET.md: "What do you need?" does not name {path}')
    return rows, len(named), bad


def scaffold_units(name):
    """The scaffold's units: N -> (split line, flags, text)."""
    path = os.path.join(HERE, name + '.c')
    if not os.path.exists(path):
        return None
    text = open(path, encoding='utf-8').read()
    parts = re.split(r'^// block: *(\d+) *$', text, flags=re.M)
    units = {}
    for k in range(1, len(parts), 2):
        n, body = int(parts[k]), parts[k + 1]
        meta = dict(re.findall(r'^// (split|flags): (.*)$', body, re.M))
        if n in units:
            sys.exit(f'FAIL: tools/cheatsheet/{name}.c: block {n} is there twice')
        units[n] = (meta.get('split', '').strip(), meta.get('flags', '').split(), body)
    return units


def split(body):
    """How many of the block's first lines are comments and directives."""
    n, in_comment = 0, False
    while n < len(body):
        s = body[n].strip()
        if in_comment:
            in_comment = '*/' not in s
        elif s == '' or s.startswith('#'):
            pass
        elif s.startswith('/*'):
            in_comment = '*/' not in s
        else:
            break
        n += 1
    return n


def place(name, text, parts):
    """The unit with each part in place, between #line directives."""
    out = []
    for k, line in enumerate(text.split('\n'), 1):
        marker = re.fullmatch(r'/\*@(INCLUDES|DIRECTIVES|FILE|BODY)@\*/', line.strip())
        if not marker:
            out.append(line)
            continue
        first, lines = parts.get(marker.group(1), (None, []))
        if lines:
            out.append(f'#line {first} "CHEATSHEET.md"')
            out.extend(lines)
        out.append(f'#line {k + 1} "tools/cheatsheet/{name}.c"')
    return '\n'.join(out)


def run(cmd):
    p = subprocess.run(cmd, capture_output=True, text=True)
    return p.returncode, p.stdout, p.stderr


def main():
    ccs = os.environ.get('CANON_CHEATSHEET_CC', 'gcc clang').split()
    for cc in ccs:
        st, out, err = run([cc, '--version'])
        print(f'{cc}: {(out or err).splitlines()[0].strip()}')
    lines = open(SHEET, encoding='utf-8').read().split('\n')
    ents = entries(lines)
    fails = 0

    print('=== The table of C constructs ===')
    items = table(lines)
    linked = {}
    written = not_yet = 0
    for line, what, anchor, text in items:
        if anchor is None:
            if NOT_YET in text:
                not_yet += 1
            else:
                print(f'FAIL: CHEATSHEET.md:{line}: {what} links to no entry and does not say "{NOT_YET}"')
                fails += 1
        elif anchor not in ents:
            print(f'FAIL: CHEATSHEET.md:{line}: {what} links to #{anchor}, which no entry has')
            fails += 1
        elif anchor in linked:
            print(f'FAIL: CHEATSHEET.md:{line}: #{anchor} is linked twice')
            fails += 1
        else:
            linked[anchor] = line
            written += 1
    for anchor, (line, _, _) in sorted(ents.items()):
        if anchor not in linked:
            print(f'FAIL: CHEATSHEET.md:{line}: the entry {anchor} is not in the table')
            fails += 1
    print(f'  {len(items)} constructs: {written} with an entry, {not_yet} {NOT_YET}')

    print('=== The table by need ===')
    rows, named_headers, bad = needs(lines, ents)
    for b in bad:
        print(b)
    fails += len(bad)
    print(f'  {rows} needs, {named_headers} headers')

    print('=== Each SAFE block, compiled in its scaffold ===')
    tmp = tempfile.mkdtemp(prefix='canon-cheatsheet-')
    blocks = compiled = compiles = 0
    named = set()
    for anchor, (line, includes, safes) in ents.items():
        units = scaffold_units(anchor)
        if safes and units is None:
            print(f'FAIL: CHEATSHEET.md:{line}: {anchor} has {len(safes)} SAFE block(s) and no tools/cheatsheet/{anchor}.c')
            fails += 1
            continue
        named.add(anchor)
        units = units or {}
        for n in sorted(set(units) - set(range(1, len(safes) + 1))):
            print(f'FAIL: tools/cheatsheet/{anchor}.c: block {n}, and {anchor} has {len(safes)} SAFE block(s)')
            fails += 1
        for n, (first, body) in enumerate(safes, 1):
            blocks += 1
            if n not in units:
                print(f'FAIL: CHEATSHEET.md:{first}: SAFE block {n} of {anchor} has no unit in tools/cheatsheet/{anchor}.c')
                fails += 1
                continue
            at, flags, text = units[n]
            k = split(body)
            rest_first, rest = first + k, body[k:]
            parts = {'DIRECTIVES': (first, body[:k])}
            if includes:
                parts['INCLUDES'] = includes
            if at:
                hits = [i for i, l in enumerate(rest) if l.strip() == at]
                if len(hits) != 1:
                    print(f'FAIL: tools/cheatsheet/{anchor}.c, block {n}: its split line is in the block {len(hits)} times')
                    fails += 1
                    continue
                parts['FILE'] = (rest_first, rest[:hits[0]])
                parts['BODY'] = (rest_first + hits[0], rest[hits[0]:])
            elif '/*@BODY@*/' in text:
                parts['BODY'] = (rest_first, rest)
            else:
                parts['FILE'] = (rest_first, rest)
            src = os.path.join(tmp, f'{anchor}-{n}.c')
            with open(src, 'w', encoding='utf-8') as f:
                f.write(place(anchor, text, parts))
            results = []
            for cc in ccs:
                for opt in ('-O0', '-O2'):
                    st, out, err = run([cc] + WARN + flags + [opt, '-I', ROOT,
                                                              '-c', src, '-o', src + '.o'])
                    if st != 0:
                        print(f'FAIL: CHEATSHEET.md:{first} ({anchor}, block {n}), {cc} {opt}:')
                        print(err.rstrip())
                        fails += 1
                    results.append(st == 0)
            compiled += sum(results)
            compiles += len(results)
            print(f'  CHEATSHEET.md:{first} {anchor} {n}: {sum(results)} of {len(results)} compiled'
                  + (f' (with {" ".join(flags)})' if flags else ''))
    for name in sorted(os.listdir(HERE)):
        if name.endswith('.c') and name[:-2] not in named:
            print(f'FAIL: tools/cheatsheet/{name}: no entry of the cheatsheet is its')
            fails += 1

    names = ' and '.join(ccs)
    summary = (f'{len(items)} constructs in the table, {written} with an entry, {not_yet} {NOT_YET}; '
               f'{rows} needs, {named_headers} headers; '
               f'{blocks} SAFE blocks compiled in their scaffolds with {names} at -O0 and -O2: '
               f'{compiled} of {compiles}; {fails} failed')
    print(summary)
    if os.environ.get('GITHUB_ACTIONS'):
        print(f'::notice title=cheatsheet::{summary}')   # VERIFY-050
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
