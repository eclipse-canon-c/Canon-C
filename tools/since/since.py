#!/usr/bin/env python3
"""
since.py -- RELEASES.md names what a program of v1.3.0 has to change
(VERIFY-409).

The page has tables under "Names and files to change": what is gone since
the last release, or takes other arguments, and what to write instead. They
were written from memory, and nothing said whether they were whole. This
check reads the public names of the headers as they are, compares them with
v1.3.0's, which v1.3.0.tsv holds, and asks the tables for each that is gone
or has another shape:

- a function: what it returns, and the types of its parameters;
- a macro: how many arguments it takes, or which number it is;
- a type, a field of a struct, and an enum's name with its number;
- a setting: a name that a program may define, and a header tests;
- a header.

A name that a macro makes is written with T for the element's type, and N
for a number: vec_T_push. The tables have a name if it stands there in code
marks. For canon_vec_T, canon_deque_T, canon_stack_T and canon_queue_T one
row speaks of "their functions": the check looks for each of these behind
the type's new name, and at its shape there. A field goes with its type.

Not seen: a name that begins or ends with an underscore, IMPL_..., include
guards and ..._DEFINED, which are the library's own; a name that the tables
have, changed once more; and what a function does with the arguments it is
given. The page's list of that, "Behaviour", is written by hand.

    python3 tools/since/since.py check          exit 1 if the tables miss one
    python3 tools/since/since.py new            the names v1.3.0 did not have
    python3 tools/since/since.py take TREE      a tree's names, as the .tsv
                                                has them: v1.3.0.tsv is
                                                `take` of the tag v1.3.0
"""
import os
import re
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
PINS = os.path.join(HERE, 'v1.3.0.tsv')
LAYERS = ('core', 'semantics', 'data', 'algo', 'util')
# what the headers' macros call the element's type, and an error's
TYPES = {'type': 'T', 'T': 'T', 'U': 'U', '_t': 'T', 't': 'T', 'type_value': 'T', 'value_type': 'T', 'Type': 'T',
         'InType': 'T', 'OutType': 'U', '_e': 'E', 'e': 'E', 'type_error': 'E', 'error_type': 'E'}
# the names that a type's parameters stand for, where a macro takes them all
STANDS = {'VecType': 'MANGLE_VEC_TYPE', 'IterType': 'MANGLE_VEC_ITER_TYPE', 'SliceType': 'MANGLE_VEC_SLICE_TYPE',
          'DequeType': 'MANGLE_DEQUE_TYPE', 'HASHMAP_TYPE_NAME': 'hashmap', 'HASHMAP_SLOT_NAME': 'hashmap_slot', 'HM_KEY_ALIAS_': 'hashmap_key_t',
          'HM_VAL_ALIAS_': 'hashmap_val_t', 'HM_OPT_T_': 'option_hashmap_val_t',
          'HM_RES_T_': 'result_hashmap_val_t_Error'}
# types that have another name now: a function that takes one has its old shape
RENAMED = {'str_view_t': 'str_t', 'hm_key_t': 'hashmap_key_t', 'hm_val_t': 'hashmap_val_t',
           'option_hm_val_t': 'option_hashmap_val_t', 'result_hm_val_t_Error': 'result_hashmap_val_t_Error'}
# and those whose functions kept their names but for the type's
FAMILIES = {'canon_%s_T' % c: '%s_T' % c for c in ('vec', 'deque', 'stack', 'queue')}
SETTINGS = r'\b(?:ALGO|BITSET|CANON|DIAG|DYNSTRING|DYNVEC|FILE|HASHMAP|INTERN|LOG|MANGLE|REGION|SMALLVEC)_\w+\b'
KEYWORDS = {'if', 'for', 'while', 'switch', 'do', 'return', 'sizeof', 'else', 'defined'}


def headers(tree):
    out = []
    for layer in LAYERS:
        for d, _, names in os.walk(os.path.join(tree, layer)):
            out += [os.path.relpath(os.path.join(d, n), tree).replace(os.sep, '/') for n in names if n.endswith('.h')]
    return sorted(out)


def text(path):
    """A header without comments, strings' contents and continued lines."""
    t = open(path, encoding='utf-8').read()
    t = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"',
               lambda m: '""' if m.group(0)[0] == '"' else ' ', t, flags=re.S)
    return re.sub(r'\\\n', ' ', t)


def code(t):
    """The macros of a header that it leaves defined, what it tests, and its code outside of both."""
    macros, tests, plain, gone = [], set(), [], set()
    for line in t.split('\n'):
        m = re.match(r'\s*#\s*define\s+(\w+)(\([^)]*\))?(.*)$', line)
        if m:
            args = None if m.group(2) is None else [a.strip() for a in m.group(2)[1:-1].split(',')]
            macros.append((m.group(1), args, m.group(3).strip()))
            gone.discard(m.group(1))
        elif re.match(r'\s*#\s*undef\b', line):
            gone |= set(re.findall(r'\w+', line)[1:2])
        elif re.match(r'\s*#\s*(if|elif)', line):
            tests |= set(re.findall(SETTINGS, line))
        elif not re.match(r'\s*#', line):
            plain.append(line)
    return macros, gone, tests, '\n'.join(plain)


def pasted(name):
    """A pasted name, with T for a type and N for a number."""
    return ''.join(TYPES.get(p, p) for p in re.split(r'\s*##\s*', name))


def expand(t, mangle):
    """MANGLE_...(type) and HASHMAP_FN(name) as what they make."""
    t = re.sub(r'\bCANON_(ENUM_LIKE|PRINTF|COPYABLE)_\s*\([^()]*\)', ' ', t)
    t = re.sub(r'\b_?HM_RANGE_VEC_?\s*\(\s*HASHMAP_(KEY|VAL)_TYPE\s*\)', r'vec_\1', t)
    for _ in range(3):
        t = re.sub(r'\b(MANGLE_\w+)\s*\(\s*([\w\s,]*?)\s*\)',
                   lambda m: mangle.get(m.group(1), m.group(0)), t)
    t = re.sub(r'\b_?HM_\w+\b', lambda m: mangle.get(m.group(0), m.group(0)), t)
    t = re.sub(r'\bHASHMAP_FN\s*\(\s*(\w+)\s*\)', r'hashmap_\1', t)
    return re.sub(r'\b(%s)\b' % '|'.join(STANDS), lambda m: mangle.get(STANDS[m.group(1)], STANDS[m.group(1)]), t)


def cut(s):
    out, depth, cur = [], 0, ''
    for c in s:
        depth += {'(': 1, ')': -1}.get(c, 0)
        if c == ',' and depth == 0:
            out.append(cur)
            cur = ''
        else:
            cur += c
    return out + [cur]


def shape(s):
    """A type, or a parameter without its name."""
    s = re.sub(r'\b(owned|borrowed|dropped)\s*(?=\()', '', s)
    s = re.sub(r'\b(restrict|static|inline|extern|linkage|_linkage|noexcept)\b|\b\w+_(LINKAGE|NOINLINE|LINKAGE_)\b', ' ', s)
    s = re.sub(r'\bCANON_[A-Z_]+_\b(?!\s*\()', ' ', s)             # CANON_C_BEGIN_ and the like
    s = re.sub(r'(\w+)((?:\s*##\s*\w+)+)', lambda m: pasted(m.group(0)), s)
    s = re.sub(r'\b(%s)\b' % '|'.join(sorted(set(TYPES) - {'t', 'e'})), lambda m: TYPES[m.group(1)], s)
    while re.search(r'\((\s*\w[\w\s*]*)\)', re.sub(r'\(\s*\*\s*\w*\s*\)\s*\([^()]*\)', '', s)):
        s = re.sub(r'(\(\s*\*\s*\w*\s*\)\s*\([^()]*\))|\((\s*\w[\w\s*]*)\)', lambda m: m.group(1) or ' %s ' % m.group(2), s)
    s = re.sub(r'\s*\*\s*', '* ', s)
    return re.sub(r'\s+', ' ', s).strip()


def parameter(s):
    s = shape(s)
    if '(' in s:
        return re.sub(r'\(\*\s*\w*\s*\)', '(*)', s)
    m = re.match(r'(.*[*\s])\w+(\[\w*\])?$', s)
    return (m.group(1).strip() + (m.group(2) or '')) if m and m.group(1).strip() not in ('const', 'struct') else s


def functions(t, own=None):
    """The functions defined in a piece of code: name, what it returns, parameters."""
    out, depth, i, start = [], 0, 0, 0
    while i < len(t):
        c = t[i]
        if c == '{':
            if depth == 0:
                head = t[start:i].strip()
                m = re.search(r'((?:\w+\s*##\s*)*\w+)\s*\(((?:[^()]|\((?:[^()]|\([^()]*\))*\))*)\)$', head)
                if m and m.group(1) not in KEYWORDS and re.search(r'[\w*)]\s*$', head[:m.start()]):
                    name = own if m.group(1) == 'fn' and own else pasted(m.group(1))
                    ret = re.sub(r'^.*[;}]', '', head[:m.start()], flags=re.S)
                    ret = re.sub(r'\b[A-Z][A-Z0-9_]*\s*\([^()]*\)', ' ', ret)      # CANON_OPTION(T) before it
                    out.append((name, shape(ret), ', '.join(parameter(p) for p in cut(m.group(2)))))
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                start = i + 1
        elif c == ';' and depth == 0:
            start = i + 1
        i += 1
    return out


def types(t):
    """The types and an enum's values, and a struct's fields."""
    out = []
    for m in re.finditer(r'(\btypedef\s+)?\b(struct|union|enum)\b\s*(\w*)[^;{}()=]*\{', t):
        i, depth = m.end(), 1
        while i < len(t) and depth:
            depth += {'{': 1, '}': -1}.get(t[i], 0)
            i += 1
        n = re.match(r'\s*((?:\w+\s*##\s*)*\w+)\s*;?', t[i:]) if m.group(1) else m.group(3) and m
        if not n:
            continue
        name = pasted(n.group(1) if m.group(1) else m.group(3))
        out.append(('type', name))
        inside = t[m.end():i - 1]
        if m.group(2) == 'enum':
            n = -1
            for v, how in re.findall(r'(?:^|,)\s*(\w+)(?:\s*=\s*(\d+))?', inside):
                n = int(how) if how else n + 1
                out.append(('value', v, '%d' % n))
        else:
            flat = re.sub(r'\{[^{}]*\}', ' ', inside)
            flat = re.sub(r'\(\s*\*\s*(\w+)\s*\)\s*\([^;{}]*\)', r'* \1', flat)      # a pointer to a function
            for f in flat.split(';'):
                g = re.search(r'(\w+)\s*(\[[^\]]*\])?\s*$', f.strip())
                if g and re.search(r'[\w*)]\s+\**\s*\w+\s*(\[[^\]]*\])?\s*$|\*\s*\w+\s*$|\)\s*\w+\s*$', f.strip()):
                    out.append(('field', '%s.%s' % (name, g.group(1))))
    for m in re.finditer(r'\btypedef\s+([^;{}]*?)\b((?:\w+\s*##\s*)*\w+)\s*;', t):
        out.append(('type', pasted(m.group(2))))
    for m in re.finditer(r'\btypedef\s+[^;{}]*?\(\s*\*\s*(\w+)\s*\)\s*\([^;{}]*\)\s*;', t):
        out.append(('type', m.group(1)))
    return out


def public(name):
    base = name.split('.')[-1]
    return not (base.startswith('_') or base.endswith('_') or name.startswith(('_', 'IMPL_')) or
                name.endswith(('_H', '_DEFINED')) or 'lifetime_open' in name or 'lifetime_close' in name or
                len(base) < 2 and '.' not in name)


def take(tree):
    """What a tree's headers make: (kind, name) -> (header, shape)."""
    out = {}
    read = {h: code(text(os.path.join(tree, h))) for h in headers(tree)}
    mangle = {n: pasted(b) for macros, _, _, _ in read.values() for n, a, b in macros
              if n.startswith('MANGLE_') and a and re.fullmatch(r'(\w+\s*##\s*)*\w+', b)}
    mangle.update({n: re.sub(r'^HASHMAP_FN\((\w+)\)$', r'hashmap_\1', b) for macros, _, _, _ in read.values()
                   for n, a, b in macros if a is None and re.fullmatch(r'HASHMAP_FN\(\w+\)', b)})

    def add(kind, name, header, how=''):
        if public(name) and (kind, name) not in out:
            out[kind, name] = (header, how)
    numbers = {}
    for macros, _, _, _ in read.values():
        for n, a, b in macros:
            m = re.fullmatch(r'\(*\s*(?:\(\s*\w+\s*\))?\s*\(?(\d+|0[xX][0-9a-fA-F]+)[uUlL]*\s*\)*', b)
            if a is None and m:
                numbers.setdefault(n, set()).add(m.group(1))
    for h, (macros, gone, tests, plain) in read.items():
        add('header', h, h)
        for n in tests:
            add('setting', n, h)
        for piece, own in [(plain, None)] + [(b, n) for n, a, b in macros if a is not None]:
            piece = expand(piece, mangle)
            own = mangle.get('MANGLE_' + own[5:]) if own and own.startswith('IMPL_') else None
            for name, ret, args in functions(piece, own):
                add('function', name, h, '%s (%s)' % (ret, args))
            for kind, name, *how in types(piece):
                add(kind, name, h, *how)
        for n, a, b in macros:
            if n.startswith('MANGLE_'):
                if a and n in mangle:
                    add('name', mangle[n], h)
            elif not (a is None and not b) and n not in gone:     # not an include guard, nor a mark
                add('macro', n, h, '%d' % len([x for x in a if x]) if a is not None else
                    ' or '.join(sorted(numbers.get(n, ()))))
    made = {n for k, n in out if k in ('function', 'type')}
    given = {n for k, n in out if k == 'macro'}
    return {k: v for k, v in out.items()
            if not (k[0] == 'name' and k[1] in made or k[0] == 'setting' and k[1] in given)}


def pins():
    out = {}
    for line in open(PINS, encoding='utf-8'):
        if line.strip() and not line.startswith('#'):
            kind, name, header, how = (line.rstrip('\n').split('\t') + [''])[:4]
            out[kind, name] = (header, how)
    return out


def tables():
    """The words in code marks in the tables, and the types whose functions they speak of."""
    t = open(os.path.join(ROOT, 'RELEASES.md'), encoding='utf-8').read()
    t = t[t.index('### Names and files to change'):t.index('### Behaviour')]
    marks = ' '.join(re.findall(r'`([^`]+)`', t))
    whole = re.search(r'\|((?: `\w+`,)+) and their functions \|', t)
    return set(re.findall(r'[\w./]+', marks)) | set(re.findall(r'\w+', marks)), re.findall(r'\w+', whole.group(1))


def check():
    then, now = pins(), take(ROOT)
    words, families = tables()
    at = {n: k for k, n in now}
    types_now = re.compile(r'\b(%s)' % '|'.join(sorted(list(RENAMED) + list(FAMILIES), key=len, reverse=True)))
    to = lambda s: types_now.sub(lambda m: {**RENAMED, **FAMILIES}[m.group(1)], s)
    count, missing = {'is gone': 0, 'has another shape': 0}, 0
    for (kind, name), (header, how) in sorted(then.items()):
        family = next((f for f in families if name == f or name.startswith((f + '_', f + '.'))), None)
        new = FAMILIES[family] + name[len(family):] if family else name
        key = (kind, new) if (kind, new) in now else (at.get(new), new)
        if key not in now:
            what = 'is gone'
        elif key[0] == kind and to(how) != to(now[key][1]):
            what = 'has another shape'
        else:
            count['is gone'] += new != name                       # its row speaks of the type and its functions
            continue
        count[what] += 1
        struct = name.split('.')[0]
        if name in words or new in words or (kind == 'field' and ('type', struct) not in now and struct in words):
            continue
        missing += 1
        print('RELEASES.md has no row for it: the %s %s (%s) %s%s' % (
            kind, name, header, what, '' if what == 'is gone' else ': %s, now %s' % (how, now[key][1])))
    print('v1.3.0 has %d public names: %d are gone and %d have another shape; %s' % (
        len(then), count['is gone'], count['has another shape'],
        'RELEASES.md has a row for each' if not missing else '%d have no row in RELEASES.md' % missing))
    return 1 if missing else 0


def main(argv):
    if argv[1:] == ['check']:
        return check()
    if argv[1:] == ['new']:
        then = {n for _, n in pins()}
        for (kind, name), (header, how) in sorted(take(ROOT).items(), key=lambda x: (x[1][0], x[0])):
            if name not in then:
                print('%-46s %-8s %-28s %s' % (header, kind, name, how))
        return 0
    if len(argv) == 3 and argv[1] == 'take':
        for (kind, name), (header, how) in sorted(take(argv[2]).items()):
            print('\t'.join((kind, name, header, how)).rstrip('\t'))
        return 0
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
