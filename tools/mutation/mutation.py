#!/usr/bin/env python3
"""mutation.py -- would the tests notice? (VERIFY-403, VERIFY-419)

Coverage says that a test goes through a line. It does not say that a test
would fail if the line were wrong. This script asks that: it makes one small
wrong change at a time in a header, builds the header's own tests with it, runs
them, and writes down whether one fails. A change that no test notices is a
question to the tests, or one that makes no difference.

The changes, each by itself:

    < for <=, + for -, && for ||, << for >>, == for != and the like
    a 0 for a 1, a 1 for a 2; true for false
    a condition that always holds, or never; a ! gone; a break or continue gone
    a call or an assignment gone

The builds, five, one after another until a test fails in one: TinyCC's, which
takes a fortieth of a second a test; the same with the lifetimes' checks, and
without the contracts; GCC's with the address and undefined-behaviour
sanitizers, and that on the portable code. A build whose text the change does
not touch is passed over; where no build has it, the line is for another
compiler, processor or switch, and the change is counted as "in no build".

left.txt has every change that no test notices, header by header, with why.
A run compares what it finds with it and fails for one that is not there, and
for one there that a test notices now, or whose line is gone.

    python3 tools/mutation/mutation.py run [--jobs N] [HEADER...]
    python3 tools/mutation/mutation.py run --write [--jobs N] [HEADER...]
        writes what is left into left.txt, under the reasons that stand there
    python3 tools/mutation/mutation.py list HEADER
        prints each change that would be made, and makes none

It needs tcc and gcc. The changes are made in copies, in a folder of their own.
It is no check of every push: 23 · Mutation tests runs it by hand before a
release, and when its own files change.
"""
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
LEFT = os.path.join(ROOT, 'tools', 'mutation', 'left.txt')
FOLDERS = ('core', 'semantics', 'data', 'algo', 'util', 'test', 'integrations')
INCLUDES = ['-I' + d for d in ('.', 'core', 'core/primitives', 'semantics', 'data', 'algo', 'util', 'test')]
LIMIT = 10        # seconds, a test's run: past it a loop does not end, which is noticed

# The headers with code, and the tests, under test/ and without _test.c, that are
# there for each.
TESTS = {
    'core/primitives/bits.h': ['core/primitives/bits'],
    'core/primitives/checked.h': ['core/primitives/checked', 'core/memory'],
    'core/primitives/compare.h': ['core/primitives/compare'],
    'core/primitives/contract.h': ['core/primitives/contract'],
    'core/primitives/lifetime.h': ['core/primitives/lifetime'],
    'core/primitives/memops.h': ['core/memory', 'data/array', 'data/vec'],
    'core/primitives/ptr.h': ['core/primitives/ptr'],
    'core/primitives/saturating.h': ['core/primitives/saturating'],
    'core/arena.h': ['core/arena'],
    'core/memory.h': ['core/memory'],
    'core/ownership.h': ['core/ownership'],
    'core/pool.h': ['core/pool'],
    'core/region.h': ['core/region'],
    'core/scope.h': ['core/scope'],
    'core/slice.h': ['core/slice'],
    'semantics/borrow.h': ['semantics/borrow'],
    'semantics/diag.h': ['semantics/diag'],
    'semantics/error.h': ['semantics/error'],
    'semantics/option/option_impl.h': ['semantics/option'],
    'semantics/result/result_impl.h': ['semantics/result'],
    'data/array.h': ['data/array'],
    'data/bitset.h': ['data/bitset'],
    'data/convenience/dynstring.h': ['data/convenience/dynstring'],
    'data/convenience/dynvec.h': ['data/convenience/dynvec'],
    'data/convenience/smallvec.h': ['data/convenience/smallvec'],
    'data/deque/deque_impl.h': ['data/deque'],
    'data/hashmap/hashmap_impl.h': ['data/hashmap'],
    'data/hashmap/hashmap_fmt.h': ['data/hashmap'],
    'data/hashmap/hashmap_range.h': ['data/hashmap'],
    'data/priority_queue.h': ['data/priority_queue'],
    'data/queue.h': ['data/queue'],
    'data/range.h': ['data/range'],
    'data/stack.h': ['data/stack'],
    'data/stringbuf.h': ['data/stringbuf'],
    'data/vec/vec_impl.h': ['data/vec'],
    'data/vec/vec_fmt.h': ['data/vec_fmt'],
    'data/vec/vec_range.h': ['data/vec'],
    'algo/any_all/any_all_impl.h': ['algo/any_all'],
    'algo/filter/filter_impl.h': ['algo/filter'],
    'algo/find/find_impl.h': ['algo/find'],
    'algo/fold/fold_impl.h': ['algo/fold'],
    'algo/map/map_impl.h': ['algo/map'],
    'algo/reverse/reverse_impl.h': ['algo/reverse'],
    'algo/search/search_impl.h': ['algo/search'],
    'algo/sort/sort_impl.h': ['algo/sort'],
    'algo/unique/unique_impl.h': ['algo/unique'],
    'util/crc.h': ['util/crc'],
    'util/file.h': ['util/file'],
    'util/log/log.h': ['util/log'],
    'util/parse.h': ['util/parse'],
    'util/random.h': ['util/random'],
    'util/stopwatch.h': ['util/stopwatch'],
    'util/str/intern.h': ['util/intern'],
    'util/str/str.h': ['util/str'],
    'util/str/str_join.h': ['util/str_join'],
    'util/str/str_split.h': ['util/str_split'],
    'util/str/str_view.h': ['util/str_view'],
}
# And a test of another header's, asked where these do not notice: borrow_test
# holds a borrow past the end of what it was taken from.
ALSO = {h: ['semantics/borrow'] for h in ('data/bitset.h', 'data/stringbuf.h', 'data/vec/vec_impl.h',
                                         'data/deque/deque_impl.h', 'data/hashmap/hashmap_impl.h',
                                         'data/priority_queue.h', 'core/arena.h', 'core/pool.h')}

SANITIZERS = ['gcc', '-std=c99', '-w', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all']
BUILDS = [
    ('tcc', ['tcc', '-w']),
    ('tcc, lifetimes', ['tcc', '-w', '-DCANON_LIFETIME_DEBUG']),
    ('tcc, no contracts', ['tcc', '-w', '-DCANON_NO_REQUIRE', '-DNDEBUG']),
    ('gcc, sanitizers', SANITIZERS),
    ('gcc, sanitizers, portable code', SANITIZERS + ['-DCANON_CHECKED_FORCE_FALLBACK', '-DCANON_BITS_FORCE_FALLBACK',
                                                     '-DCANON_SATURATING_FORCE_FALLBACK']),
]

# ── The changes ────────────────────────────────────────────────────────────

TOKEN = re.compile(r'''(?P<comment>/\*.*?\*/|//[^\n]*)
    |(?P<string>"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')
    |(?P<number>\b\d[\w.]*)
    |(?P<word>[A-Za-z_]\w*)
    |(?P<sign><<=|>>=|->|\+\+|--|&&|\|\||<<|>>|<=|>=|==|!=|\+=|-=|\*=|/=|%=|&=|\|=|\^=|\#\#|[-+*/%<>=!&|^~?:;,.(){}\[\]\#\\])
    |(?P<line>\n)|(?P<space>[ \t\r\f]+)|(?P<other>.)''', re.S | re.X)
SWAP = {'<': '<=', '<=': '<', '>': '>=', '>=': '>', '==': '!=', '!=': '==', '&&': '||', '||': '&&', '+': '-', '-': '+',
        '+=': '-=', '-=': '+=', '*': '/', '/': '*', '%': '/', '<<': '>>', '>>': '<<', '&': '|', '|': '&', '^': '|',
        '++': '--', '--': '++'}
LESS = {'0': '1', '1': '0', '2': '1'}
# words that a statement of its own does not begin with: a declaration's, a jump's
NOT_FIRST = set('''return if for while do switch case default break continue goto typedef static struct const extern else
    inline union enum volatile register sizeof static_require _Static_assert __asm__ asm unsigned signed void char int
    short long float double bool __extension__ __attribute__ HASHMAP_LINKAGE'''.split())
CONTRACT = re.compile(r'(require|ensure)(_msg)?$|static_require|CANON_REQUIRE')
TYPE_LIKE = re.compile(r'(usize|isize|u8|u16|u32|u64|i8|i16|i32|i64|f32|f64|bool|type|T|FILE|\w+_t|[A-Z]\w*)$')


def tokens(text):
    """[(kind, text, place, line, where)]: where is 'define' in a macro's body,
    'other' in another directive, None in plain code."""
    out, line, where, start, joined = [], 1, None, True, False
    for m in TOKEN.finditer(text):
        kind, t = m.lastgroup, m.group(0)
        if kind == 'line':
            if not joined:
                where = None
            joined, start = False, True
        elif kind == 'sign' and t == '\\':
            joined = True
        elif kind not in ('space', 'comment'):
            if start and t == '#':
                where = '?'
            elif where == '?':
                where = 'define' if t == 'define' else 'other'
            start = joined = False
        if kind not in ('space', 'comment', 'line') and t != '\\':
            out.append((kind, t, m.start(), line, where))
        line += t.count('\n')
    return out


def closing(toks, i):
    """The index of the bracket that closes the one at i."""
    depth = 0
    for j in range(i, len(toks)):
        if toks[j][0] == 'sign' and toks[j][1] in '([{':
            depth += 1
        elif toks[j][0] == 'sign' and toks[j][1] in ')]}':
            depth -= 1
            if depth == 0:
                return j
    return None


def small(toks):
    """(line, what, from, to, new text) of the changes to one sign, number or
    condition. What a static_require or a sizeof has in it is left alone."""
    out, skip = [], set()
    for i, (kind, t, _, _, _) in enumerate(toks):
        if kind == 'word' and t in ('static_require', '_Static_assert', 'sizeof') and i + 1 < len(toks) and toks[i + 1][1] == '(':
            skip.update(range(i, (closing(toks, i + 1) or i) + 1))
    for i, (kind, t, at, line, where) in enumerate(toks):
        if where in ('other', '?') or i in skip:
            continue
        before = toks[i - 1] if i else None
        after = toks[i + 1] if i + 1 < len(toks) else None
        end = at + len(t)
        if kind == 'word' and t == 'if' and after and after[1] == '(' and not (before and before[1] == '#'):
            j = closing(toks, i + 1)
            if j:
                a, b = after[2] + 1, toks[j][2]
                out += [(line, 'if never', a, b, '0'), (line, 'if always', a, b, '1')]
        elif kind == 'word' and t in ('true', 'false') and before and before[1] in ('return', '=', ',', '?', ':', '('):
            new = 'false' if t == 'true' else 'true'
            out.append((line, f'{t} -> {new}', at, end, new))
        elif kind == 'sign' and t in SWAP:
            binary = before and (before[0] in ('number', 'word', 'string') and before[1] not in (
                'return', 'case', 'sizeof', 'const', 'static', 'inline', 'struct', 'unsigned', 'void', 'char', 'int', 'else')
                or before[1] in (')', ']'))
            if t in ('*', '&') and (not binary or before[1] == ')' or (before[0] == 'word' and TYPE_LIKE.match(before[1]))):
                continue                   # a pointer's star, or an address
            if t in ('+', '-', '<', '>') and not binary:
                continue
            out.append((line, f'{t} -> {SWAP[t]}', at, end, SWAP[t]))
        elif kind == 'sign' and t == '!':
            out.append((line, '! gone', at, end, ' '))
        elif kind == 'number' and re.match(r'(0|1|2)[uU]?$', t):
            new = LESS[t[0]] + t[1:]
            out.append((line, f'{t} -> {new}', at, end, new))
        elif kind == 'word' and t in ('break', 'continue'):
            out.append((line, f'{t} gone', at, end, ''))
    return out


def declares(st):
    """Whether the statement's tokens declare a variable, or only name one that is
    not used: (void)x."""
    if st[0][1] == '(':
        return len(st) > 2 and st[1][1] == 'void' and st[2][1] == ')' and not any(x[1] == '(' for x in st[3:])
    if len(st) < 2 or st[0][0] != 'word':
        return False
    if st[1][0] == 'word':
        return True
    if st[1][1] == '*' and len(st) > 2:
        return st[2][1] == '*' or (st[2][0] == 'word' and (len(st) == 3 or st[3][1] in ('=', '[', ',')))
    return st[1][1] == '(' and len(st) > 4 and st[2][0] == 'word' and st[3][1] == ')' and st[4][0] == 'word'


def whole(toks):
    """(line, what, from, to, new text) of the calls and assignments that stand
    alone, each left out; the contracts' calls are contract_tests.py's."""
    out, depth, braces, starts, heads = [], 0, 0, False, []
    for i, (kind, t, at, line, where) in enumerate(toks):
        if where in ('other', '?'):
            starts = False
            continue
        if (starts and depth == 0 and braces > 0 and t not in '}{;)#'
                and not (kind == 'word' and (t in NOT_FIRST or CONTRACT.match(t)))):
            inner, end = 0, None
            for j in range(i, len(toks)):
                sign = toks[j][1] if toks[j][0] == 'sign' else ''
                if sign in ('(', '['):
                    inner += 1
                elif sign in (')', ']'):
                    inner -= 1
                if sign in ('{', '}') or inner < 0:
                    break
                if sign == ';' and inner == 0:
                    end = j
                    break
            if end is not None and end > i and not declares(toks[i:end]):
                out.append((line, 'gone', at, toks[end][2], '(void)0' if where == 'define' else ''))
        starts = False
        if kind == 'sign':
            if t == '(':
                heads.append(i > 0 and toks[i - 1][1] in ('if', 'for', 'while', 'switch'))
                depth += 1
            elif t == ')':
                head = heads.pop() if heads else False
                depth = max(0, depth - 1)
                starts = head and depth == 0
            elif t == '{':
                braces += 1
                starts = depth == 0
            elif t == '}':
                braces = max(0, braces - 1)
                starts = depth == 0
            elif t == ';':
                starts = depth == 0
        elif kind == 'word' and t in ('else', 'do'):
            starts = True
    return out


def changes(text):
    toks = tokens(text)
    return sorted(small(toks) + whole(toks), key=lambda c: (c[2], c[3], c[1]))


def named(text, change):
    """How left.txt names a change: what it is, and the line, or for a statement
    left out the statement."""
    line, what, a, b, _ = change
    if what == 'gone':
        said = text[a:b]
    else:
        said = text[text.rfind('\n', 0, a) + 1:text.find('\n', a)]
    said = re.sub(r'/\*.*?(\*/|$)|//.*$', ' ', said.replace('\\\n', ' ').rstrip('\\ '), flags=re.S)
    return what, ' '.join(said.split())


# ── The builds ─────────────────────────────────────────────────────────────

def build_and_run(folder, test, command):
    """'same' where the test passes, 'noticed' where it fails or does not end,
    'no program' where it does not compile."""
    exe = os.path.join(folder, 'built')
    if os.path.exists(exe):
        os.remove(exe)
    try:
        if subprocess.run(command + INCLUDES + [f'test/{test}_test.c', '-o', exe, '-lm', '-lpthread'],
                          cwd=folder, capture_output=True, timeout=120).returncode:
            return 'no program'
        return 'noticed' if subprocess.run([exe], cwd=folder, capture_output=True, timeout=LIMIT).returncode else 'same'
    except subprocess.TimeoutExpired:
        return 'noticed'


def preprocessed(folder, test, command):
    options = [x for x in command[1:] if x.startswith(('-D', '-std'))]
    return subprocess.run(command[:1] + ['-E', '-P'] + options + INCLUDES + [f'test/{test}_test.c'],
                          cwd=folder, capture_output=True).stdout


def asked(folder, tries, texts):
    """What becomes of the change that stands in folder: 'noticed', 'left', or
    'in no build'. TinyCC's build is tried at once; for the others the text is
    compared first."""
    test, _, command = tries[0]
    if build_and_run(folder, test, command) == 'noticed':
        return 'noticed'
    seen = False
    for k, (test, _, command) in enumerate(tries):
        if preprocessed(folder, test, command) == texts[k]:
            continue
        got = 'same' if k == 0 else build_and_run(folder, test, command)
        if k == 0 and build_and_run(folder, test, command) == 'no program':
            got = 'no program'
        if got == 'noticed':
            return 'noticed'
        seen = seen or got == 'same'
    return 'left' if seen else 'in no build'


def header(h, folders):
    """[(change, what becomes of it)] for each change of a header, and the builds
    that its tests do not pass in as it is."""
    with open(os.path.join(ROOT, h), encoding='utf-8') as f:
        text = f.read()
    todo = changes(text)
    tries = [(t, name, command) for name, command in BUILDS for t in TESTS[h] + ALSO.get(h, [])]
    bad = [(t, name) for t, name, command in tries if build_and_run(folders[0], t, command) != 'same']
    tries = [x for x in tries if (x[0], x[1]) not in bad]
    texts = [preprocessed(folders[0], t, command) for t, _, command in tries]

    def work(w):
        out = []
        path = os.path.join(folders[w], h)
        for change in todo[w::len(folders)]:
            _, _, a, b, new = change
            with open(path, 'w', encoding='utf-8') as f:
                f.write(text[:a] + new + text[b:])
            out.append((change, asked(folders[w], tries, texts)))
        with open(path, 'w', encoding='utf-8') as f:
            f.write(text)
        return out

    if not todo:
        return text, [], bad
    with concurrent.futures.ThreadPoolExecutor(len(folders)) as pool:
        got = [x for part in pool.map(work, range(len(folders))) for x in part]
    return text, sorted(got), bad


# ── What is left, and why ──────────────────────────────────────────────────

def read_left():
    """{header: ([its lines of reasons], {(what, line): how many})}, in order."""
    out, here = {}, None
    if os.path.exists(LEFT):
        with open(LEFT, encoding='utf-8') as f:
            for n, line in enumerate(f, 1):
                line = line.rstrip('\n')
                if line.startswith('== '):
                    here = line[3:].strip()
                    out[here] = ([], {})
                elif here and line.startswith('#'):
                    out[here][0].append(line)
                elif here and line.strip():
                    parts = line.split('\t')
                    if len(parts) != 3 or not parts[0].isdigit():
                        sys.exit(f'left.txt:{n}: not "HOW MANY<tab>CHANGE<tab>LINE"')
                    out[here][1][(parts[1], parts[2])] = int(parts[0])
    return out


def write_left(left):
    with open(LEFT, encoding='utf-8') as f:
        text = f.read()
    top = text[:text.index('\n== ')] if '\n== ' in text else text.rstrip('\n')
    with open(LEFT, 'w', encoding='utf-8') as f:
        f.write(top.rstrip('\n') + '\n')
        for h in TESTS:
            if h in left and left[h][1]:
                f.write(f'\n== {h}\n' + ''.join(x + '\n' for x in left[h][0]))
                f.write(''.join(f'{n}\t{what}\t{line}\n' for (what, line), n in left[h][1].items()))


def run(args):
    write = '--write' in args
    jobs = int(args[args.index('--jobs') + 1]) if '--jobs' in args else os.cpu_count() or 1
    heads = [a for i, a in enumerate(args) if not a.startswith('--') and (i == 0 or args[i - 1] != '--jobs')]
    for h in heads:
        if h not in TESTS:
            sys.exit(f'{h}: not a header of TESTS')
    left = read_left()
    base = tempfile.mkdtemp(prefix='mutation.')
    folders = [os.path.join(base, str(i)) for i in range(jobs)]
    for d in folders:
        for x in FOLDERS:
            shutil.copytree(os.path.join(ROOT, x), os.path.join(d, x))
    wrong, total, start = [], {}, time.time()
    for h in heads or list(TESTS):
        at = time.time()
        text, got, bad = header(h, folders)
        count = {k: sum(1 for _, x in got if x == k) for k in ('noticed', 'left', 'in no build')}
        for k, n in count.items():
            total[k] = total.get(k, 0) + n
        now = {}
        for change, what in got:
            if what == 'left':
                now[named(text, change)] = now.get(named(text, change), 0) + 1
        said = left.get(h, ([], {}))
        for key in list(now) + [k for k in said[1] if k not in now]:
            a, b = said[1].get(key, 0), now.get(key, 0)
            if a != b:
                wrong.append(f'{h}: {key[0]}: {key[1]}: ' + (
                    f'{b} that no test notices, left.txt has {a}' if b > a else
                    f'left.txt has {a}, a test notices all but {b}, or the line is gone'))
        if write:
            left[h] = (said[0], now)
        print(f'{h}: {len(got)} changes, {count["noticed"]} noticed, {count["left"]} left, '
              f'{count["in no build"]} in no build; {time.time() - at:.0f} s'
              + ''.join(f'; {t} does not pass as it is: {name}' for t, name in bad), flush=True)
        for t, name in bad:
            if name == BUILDS[0][0]:
                wrong.append(f'{h}: {t}_test does not pass as it is ({name})')
    shutil.rmtree(base)
    if write:
        write_left(left)
        print('left.txt written')
    else:
        for x in wrong:
            print('::error title=mutation tests::' + x)
    line = (f'{len(heads) or len(TESTS)} headers, {sum(total.values())} changes: {total.get("noticed", 0)} noticed, '
            f'{total.get("left", 0)} left, {total.get("in no build", 0)} in no build; '
            + ('as left.txt has them' if not wrong else f'{len(wrong)} difference(s) from left.txt')
            + f'; {(time.time() - start) / 60:.0f} minutes')
    print('::notice title=mutation tests::' + line)
    return 1 if wrong and not write else 0


def main(args):
    if args[:1] == ['run']:
        return run(args[1:])
    if args[:1] == ['list'] and len(args) == 2:
        with open(os.path.join(ROOT, args[1]), encoding='utf-8') as f:
            text = f.read()
        for change in changes(text):
            what, line = named(text, change)
            print(f'{change[0]}: {what}: {line}')
        return 0
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
