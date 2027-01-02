#!/usr/bin/env python3
"""
trace.py -- which evidence each header of the library has, made from the
places where CI holds it (VERIFY-429).

A traceability page written by hand grows old. docs/traceability.md's table of
what had been done stopped on 2026-11-08, its text spoke of goals and misses
that were long closed, and nothing noticed. So the tables are made here, and
`8 · Records` compares the pages with them on every push:

- docs/traceability.md: a row for each public header, with its functions, its
  tests, its conditions covered (MC/DC), what WP proves of it, how many of its
  functions CBMC and CPAchecker check against claims of their own, and the
  program that Eva runs it in; then the coverage of each file, with the reason
  for each outcome that no test takes; the units and families of the proofs;
  and each argument for a goal that no prover finds, with the units that
  leave it;
- docs/history.md: a line for each record of docs/deviations.md, with its day,
  its title, and how many of its predictions held;
- docs/verification.md, since VERIFY-430: what is proved in all; for each proof
  unit its functions, its goals, those that are left, with why each of its own
  is true, and what else checks the header; and CBMC's and CPAchecker's runs
  of `core/`, side by side.

And it asks of every function that a program may call that a test calls it.
Coverage cannot say that: a `static inline` function that no test calls is in no
test's program, and is not counted as missed.

    python3 tools/trace/trace.py write     make the tables, and put them in the pages
    python3 tools/trace/trace.py check     compare the pages; exit 1 on a difference

A table stands between two comments of its page, `<!-- trace.py: NAME -->` and
`<!-- trace.py: end -->`; what is beside them is written by hand.

Where each figure comes from: tools/metrics/pins.txt (the functions),
CMakeLists.txt (the tests), tools/coverage/pins.txt and totals.txt, the pins of
the proof workflows as tools/doc_tables.py reads them, the arguments as
tools/record_coverage.py joins them to the names, UNITS of tools/cbmc/cbmc.py
and of tools/cpachecker/cpachecker.py, and tools/eva/programs/.
"""
import collections
import glob
import importlib.util
import os
import re
import subprocess
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
LAYERS = ('core/primitives', 'core', 'semantics', 'data', 'algo', 'util')
PAGE, HISTORY = 'docs/traceability.md', 'docs/history.md'
# What a macro makes for a type: the names of the proofs' and the harnesses'
# instances, and of the metrics', which take u32.
TYPES = (('result_int_VErr', 'result_u32_Error'), ('array_int_8', 'array_u32_8'), ('slice_int_int', 'slice_u32_u32'),
         ('slice_int', 'slice_u32'), ('int_slice', 'u32_slice'), ('vec_int', 'vec_u32'), ('deque_int', 'deque_u32'),
         ('option_int', 'option_u32'), ('stack_int', 'stack_u32'), ('queue_int', 'queue_u32'))
# A cover TU that is not one module's.
SHARED = ('callsite_cover.c', 'typed_cover.c', 'algo_typed_cover.c')
# A program of Eva's that is not named after its header's unit.
PROGRAMS = {'compare_order': ('core/primitives/compare.h',)}
# A family of 7 whose functions are not the metrics': its header.
FAMILIES = {'pq': 'data/priority_queue.h', 'vec_slice': 'data/vec/vec.h', 'stopwatch': 'util/stopwatch.h',
            'slice': 'core/slice.h', 'result': 'semantics/result/result.h', 'option': 'semantics/option/option.h',
            'borrow': 'semantics/borrow.h', 'vec': 'data/vec/vec.h', 'deque': 'data/deque/deque.h'}
# Functions of a header's own that no test names, and why none does.
UNNAMED = {'hm_home': "the hash map's own arithmetic, which each of its calls goes through",
           'hm_wrap': "the hash map's own arithmetic, which each of its calls goes through",
           'hm_normalize_hash': "the hash map's own arithmetic, which each of its calls goes through"}
# Why no test takes an outcome that is left, file by file. tools/coverage/pins.txt
# says how many are left, and which record argues it.
WHY = {
    'core/primitives/lifetime.h': "a token's count coming to the mark of a static lifetime, which takes more than 2^32 calls",
    'core/arena.h': 'an offset and the padding after it passing `usize`: an arena has 1 GB at the most',
    'semantics/borrow.h': ('a view with a length and a null pointer, which the type forbids: WP proves the branch dead '
                           '(`dead_by_invariant`)'),
    'semantics/diag.h': ('the depth of a full chain passing its bound, which WP proves dead (`dead_by_invariant_clamp`); '
                         'and `snprintf` failing at a format that cannot fail'),
    'data/stringbuf.h': 'the second pass of a formatted append failing, or giving another length, where the first did not',
    'data/priority_queue.h': 'two equal indices given to the swap: no function of the queue does',
    'data/hashmap/hashmap_impl.h': 'a walk that finds no empty slot, where one is always left: WP proves it (`never`)',
    'util/file.h': 'an allocation failing where the same arena was just seen to have the room',
    'util/str/str.h': 'the length of a text passing `usize`, where that has 64 bits',
    'util/str/str_join.h': ("the lengths' sum passing `usize`, where that has 64 bits; and a join that does not fit a "
                            'buffer made for it'),
    'util/str/str_split.h': 'a trim from the end meeting the start: the one from the start has stopped before it',
    'vmacros/coverage/stack_cover.c': 'a stack that is not empty having no top',
    'vmacros/coverage/vec_cover.c': ('a product passing `usize` that the check of the capacity above it has bounded: WP proves '
                                     'both dead'),
    'vmacros/coverage/vec_range_cover.c': ("a part of `vec_range.h`'s question whether the type can hold a value, which the "
                                           'type answers'),
    'vmacros/coverage/array_cover.c': 'the size of an array that exists passing `usize`',
}
# Why each goal that is left is true, and why no prover finds it, in a line for
# each argument of docs/deviations.md: its record, and how its title begins.
REASONS = {
    ('VERIFY-008', '\\fresh'): ('what `malloc` gives is new, and may be freed: WP does not read the words that say so, '
                                '`\\fresh` and `\\freeable`'),
    ('VERIFY-008', 'memcmp'): ('no byte that `memcmp` compares is part of a pointer to an object that is gone: the caller '
                               'sees to it, and WP does not implement `\\dangling`'),
    ('VERIFY-011', 'region_end'): 'a hook is a function: the contract asks it, and WP does not implement `\\valid_function`',
    ('VERIFY-011', 'region_invariant'): ('a `Region` set to zero has no arena and no hook: WP loses what a compound literal '
                                         'stores'),
    ('VERIFY-014', 'option-own'): "what a caller passes to an Option's combinator is a function: `\\valid_function` again",
    ('VERIFY-015', 'result-own'): "what a caller passes to a Result's combinator is a function: `\\valid_function` again",
    ('VERIFY-017', 'diag-own'): ("the bytes of an object that is there can be read and written as `char`: WP's memory model "
                                 'keeps objects and bytes apart'),
    ('VERIFY-039', 'Loop without annotations'): ("a vec's `fill`, a loop whose annotations this unit's preprocessing strips: with "
                                                 'them the family `vec` proves it'),
    ('VERIFY-039', 'Call through a pointer to one'): "the queue's comparator is a function: `\\valid_function` again",
    ('VERIFY-039', 'Fixed-width arithmetic'): ('sums, shifts and masks of 32 or 64 bits, stated of unbounded integers. Coq '
                                               'proves those of `bits.h`'),
    ('VERIFY-039', 'The SWAR population count'): 'a count of bits is 64 at the most. Coq proves it',
    ('VERIFY-039', 'Bit smearing'): 'the next power of two is a power of two, no less than the value, and the nearest. Coq proves it',
    ('VERIFY-039', 'What a hook keeps'): ('a hook changes of its `Region` what the rule allows, and no more: no clause can '
                                          'say it of code behind a pointer'),
    ('VERIFY-042', 'A call through the formatting'): 'the formatter that a caller passes is a function: `\\valid_function` again',
    ('VERIFY-042', "The callback loop's own state"): ("the formatter cannot change the loop's own variables: no clause can say "
                                                      'it of code behind a pointer'),
    ('VERIFY-369', 'An element handed on as bytes'): ("an element's bytes can be read and written, and lie apart from the "
                                                      "queue's: objects and bytes again"),
    ('VERIFY-371', "A callback's pointer"): ('a comparator, a predicate or a mapping is a function: `\\valid_function` again'),
    ('VERIFY-371', 'A pointer handed on as bytes'): ('the pointer that `algo_find` gives can be written byte by byte: objects '
                                                     'and bytes again'),
    ('VERIFY-374', "A callback's pointer"): 'the same of the typed functions',
    ('VERIFY-394', "What Frama-C's C library"): ("where `strtod` and its like stop in a text, and that a literal has an end: "
                                                 "Frama-C's C library does not say it, or WP does not read it"),
    ('VERIFY-394', 'A draw thrown away'): ('a random number that will not do is drawn again, and one that will comes: no '
                                           'bound says when'),
    ('VERIFY-440', 'What a mask leaves'): ('a mask of bits leaves a multiple of a power of two, and which; and the lowest bit of an '
                                           'address, alone, is a power of two. Coq proves it'),
    ('VERIFY-444', 'What a mask of ones'): ("no bit is set past the end of a bitset's last word; and a mask, a shift or a cast "
                                            'leaves a number within its bound. Coq proves it'),
    ('VERIFY-455', 'What a loop of a search'): ('the bits that a search has passed are clear, and it holds the rest; and a count made in pairs '
                                           'is the number of the bits. Coq proves it'),
    ('VERIFY-455', 'The bits of a set'): ("the bits of a set are those of its words, counted one by one, and none lies past its end. "
                                     'Coq proves it'),
    ('VERIFY-457', 'A set whose words'): ('a word of 0 has no bit set, and a word of ones has each: from a number to its '
                                      'bits, one at a time. Coq proves it'),
    ('VERIFY-394', 'Claims that are false'): 'none of them is: they are false on purpose, and WP must not prove them',
    ('VERIFY-406', 'Two texts of the pool'): "characters hold no address: `memcmp`'s question again",
}
NUMBERS = {w: i for i, w in enumerate('zero one two three four five six seven eight nine ten eleven twelve thirteen '
                                      'fourteen fifteen sixteen seventeen eighteen nineteen twenty'.split())}
problems = []


def read(path):
    with open(os.path.join(ROOT, path), encoding='utf-8') as f:
        return f.read()


def script(path):
    """A script of tools/, as a module."""
    sys.path.insert(0, os.path.join(ROOT, os.path.dirname(path)))
    spec = importlib.util.spec_from_file_location(os.path.basename(path)[:-3], os.path.join(ROOT, path))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def table(head, align, rows):
    return '\n'.join('| ' + ' | '.join(r) + ' |' for r in [head]) + '\n' + align + '\n' + \
        '\n'.join('| ' + ' | '.join(r) + ' |' for r in rows)


# ------------------------------------------------------------- the library --

def layer(h):
    return 'core/primitives' if h.startswith('core/primitives/') else h.split('/')[0]


def public():
    """The headers that a program includes, layer by layer, not the
    fragments that a generic module is made of; and size.py's owns()."""
    size = script('tools/size/size.py')
    return sorted(size.headers() + ['util/stopwatch.h'], key=lambda h: (LAYERS.index(layer(h)), h)), size.owns


def functions():
    """{function: its public header}, from the metrics' pins: a generic
    module's as made for u32."""
    return {p[1]: p[0] for p in (ln.split() for ln in read('tools/metrics/pins.txt').split('\n'))
            if len(p) == 4 and p[2].isdigit() and not p[0].startswith('shared:')}


def at_u32(name):
    for a, b in TYPES:
        name = re.sub(rf'(?<![a-z]){a}(?![a-z0-9])', b, name)
    return name


def includes(path):
    """The library's headers that a file includes itself."""
    found = set()
    for name in re.findall(r'^\s*#\s*include\s+"([^"]+)"', read(path), re.M):
        for d in ('', 'core/primitives/', 'core/', 'semantics/', 'data/', 'algo/', 'util/'):
            p = os.path.normpath(d + name)
            if p.split('/')[0] in ('core', 'semantics', 'data', 'algo', 'util') and os.path.exists(os.path.join(ROOT, p)):
                found.add(p)
                break
        if name.startswith('test/support/') and os.path.exists(os.path.join(ROOT, name)):
            found |= includes(name)
    return found


def tests():
    """{test: its first file}, as CMakeLists.txt registers them."""
    return dict(re.findall(r'canon_c_test\(\s*NAME\s+(\w+)\s+SRC\s+([\w/.]+)', re.sub(r'#.*', '', read('CMakeLists.txt'))))


def conditions():
    """{file: (covered, outcomes)}, of the coverage's pins."""
    return {f: v[:2] for f, v in script('tools/coverage/coverage.py').read_pins()[0].items()}


# -------------------------------------------------------------- the matrix --

def harnesses(mod, held):
    """{header: the functions that a harness of mod's units checks, where
    held(unit, function)}"""
    of, out = functions(), collections.defaultdict(set)
    for unit, u in mod.UNITS.items():
        for name in re.findall(r'^void harness_(\w+)\(', read(unit), re.M):
            h = of.get(at_u32(name)) or u['header']
            if held(unit, name):
                out[re.sub(r'_impl\.h$', '.h', h)].add(name)
    return out


def claims(cpa):
    """Whether CPAchecker decides the claims of a harness, on some path."""
    def held(unit, name):
        n = 'harness_' + name
        for path in cpa.UNITS[unit]['paths']:
            k = (unit, path, n)
            if not (cpa.measured_by(unit, path) or k in cpa.UNDECIDED or k in cpa.CLAIMS_UNDECIDED or k in cpa.SET_ASIDE):
                return True
            for (u, analysis) in cpa.ANALYZED_HELD:
                if u == unit and not {(unit, path, n, analysis)} & (set(cpa.UNDECIDED_UNDER) | set(cpa.SET_ASIDE_UNDER)):
                    return True
        return False
    return held


def overflow(cpa):
    """Whether it decides that none of a harness's sums passes its type."""
    def held(unit, name):
        n = 'harness_' + name
        return any((unit, p) in cpa.OVERFLOW_HELD or not cpa.measured_by(unit, p) for p in cpa.UNITS[unit]['paths']
                   if (unit, p, n) not in cpa.UNDECIDED and (unit, p, n) not in cpa.OVERFLOW_UNDECIDED)
    return held


def proofs(dt):
    """{header: what WP proves of it}, a list of texts."""
    out, of = collections.defaultdict(list), functions()
    units, fams = dt.units(), dt.families()
    for job, (_, header, _) in dt.UNITS.items():
        h = {'frama-c-compare-order': 'core/primitives/compare.h', 'frama-c-lifetime': 'core/primitives/lifetime.h'}.get(job, header)
        p, n = units[job]
        out[h].append(('their order ' if job == 'frama-c-compare-order' else '') + f'{p} of {n}')
    for fam, (line, fct) in fams.items():
        seen = collections.Counter(of[at_u32(f)] for f in fct or () if at_u32(f) in of)
        h = FAMILIES.get(fam) or (seen.most_common(1)[0][0] if seen else None)
        if h and line:
            out[h].append(f'`{fam}` {line[0]} of {line[1]}')
    return out


def verified(cbmc):
    """Whether CBMC verifies a harness, on some path."""
    return lambda unit, name: any((unit, p, 'harness_' + name) not in cbmc.UNDECIDED for p in cbmc.UNITS[unit]['paths'])


def evidence():
    """What each public header has beside its proofs: its tests, its conditions
    covered, and how many of its functions the two checkers of bounded runs
    hold."""
    headers, owns = public()
    names, mcdc = tests(), conditions()
    tested = {t: includes(f) for t, f in names.items()}
    covers = {os.path.basename(c): includes(c) for c in mcdc if c.startswith('vmacros/coverage/')}
    dt = script('tools/doc_tables.py')
    unit_of = {j[8:].replace('-', '_'): (h,) for j, (_, h, _) in dt.UNITS.items() if h}
    out = {k: collections.defaultdict(set) if k == 'programs' else {} for k in ('tests', 'cond', 'bounded', 'cpa', 'programs')}
    for c in glob.glob(os.path.join(ROOT, 'tools/eva/programs/*.c')):
        p = os.path.basename(c)[:-2]
        for h in PROGRAMS.get(p) or unit_of.get(p) or includes(os.path.relpath(c, ROOT)):
            out['programs'][h].add(p)
    cbmc, cpa = script('tools/cbmc/cbmc.py'), script('tools/cpachecker/cpachecker.py')
    out['bounded'] = {h: len(v) for h, v in harnesses(cbmc, verified(cbmc)).items()}
    decided, sums = harnesses(cpa, claims(cpa)), harnesses(cpa, overflow(cpa))
    for h in headers:
        stem = os.path.basename(h)[:-2]
        t = sorted((x for x, inc in tested.items() if h in inc),
                   key=lambda x: (x != stem + '_test', not x.startswith(stem), 'integration' in names[x], x))
        if t:
            out['tests'][h] = f'`{t[0]}`' + (f' and {len(t) - 1} more' if len(t) > 1 else '')
        mine = [v for f, v in mcdc.items() if owns(h, f)]
        if stem + '_cover.c' in covers:
            mine += [mcdc[f'vmacros/coverage/{stem}_cover.c']] + [v for f, v in mcdc.items() if f == f'vmacros/vdrivers/{stem}_verify.h']
        cond = [f'{sum(a for a, _ in mine)} of {sum(b for _, b in mine)}'] if mine else []
        cond += [f'`{c[:-2]}`' for c in SHARED if h in covers[c] and not (c == 'typed_cover.c' and stem == 'option')]
        if cond:
            out['cond'][h] = '; '.join(cond)
        a, b = len(decided.get(h, ())), len(sums.get(h, ()))
        if a or b:
            out['cpa'][h] = str(a) + (f', sums {b}' if b > a else '') if a else f'sums {b}'
    return out


def matrix():
    """The tables, a layer each."""
    count, wp, e = collections.Counter(functions().values()), proofs(script('tools/doc_tables.py')), evidence()
    head = ('header', 'functions', 'tests', 'MC/DC', 'WP: goals proved', 'CBMC', 'CPAchecker', 'Eva')
    out = []
    for d in LAYERS:
        rows = []
        for h in (x for x in public()[0] if layer(x) == d):
            n = count.get(h) or len(re.findall(r'^static inline [^;]*?\{', read(h), re.M))
            rows.append((f'`{h[len(d) + 1:]}`', str(n) if n else '—', e['tests'].get(h, '—'), e['cond'].get(h, '—'),
                         '; '.join(wp.get(h, [])) or '—', str(e['bounded'].get(h, '—')), e['cpa'].get(h, '—'),
                         ', '.join(f'`{x}`' for x in sorted(e['programs'].get(h, ()))) or '—'))
        out.append(f'### `{d}/`\n\n' + table(head, '|:--|--:|:--|:--|:--|--:|--:|:--|', rows))
    return '\n\n'.join(out)


# ------------------------------------------------------------ the coverage --

def results():
    cov = script('tools/coverage/coverage.py')
    rows = [(n, a, b) for n, (a, b) in cov.read_totals().items()]
    m = conditions().values()
    rows.append(('conditions (MC/DC)', sum(a for a, _ in m), sum(b for _, b in m)))
    return table(('of the library\'s', 'covered', 'of', 'in per cent'), '|:--|--:|--:|--:|',
                 [(n, f'{a:,}', f'{b:,}', f'{100 * a / b:.1f}') for n, a, b in rows])


def missed():
    pins = script('tools/coverage/coverage.py').read_pins()[0]
    left = {f: v[:2] for f, v in pins.items() if v[0] < v[1]}
    for f in sorted(set(left) ^ set(WHY)):
        problems.append(f'tools/trace/trace.py: WHY: {f} ' + ('has no reason for what no test takes' if f in left else 'has nothing left'))
    return table(('file', 'covered', 'of', 'what no test takes', 'argued in'), '|:--|--:|--:|:--|:--|',
                 [(f'`{f}`', str(a), str(b), WHY.get(f, ''), pins[f][2]) for f, (a, b) in sorted(left.items())])


def whole():
    c = conditions()
    full = [f for f, (a, b) in sorted(c.items()) if a == b]
    return f'{len(full)} of the {len(c)} files have each outcome covered:\n\n' + \
        '\n'.join(wrap(', '.join(f'`{f}` ({c[f][0]})' for f in full) + '.'))


def wrap(text, width=79):
    lines, now = [], ''
    for w in text.split(' '):
        if now and len(now) + 1 + len(w) > width:
            lines.append(now)
            now = w
        else:
            now = f'{now} {w}'.strip()
    return lines + [now]


# -------------------------------------------------------------- the proofs --

def arguments():
    """[(record, title, [names])], the arguments in force."""
    rc = script('tools/record_coverage.py')
    here = os.getcwd()
    os.chdir(ROOT)
    try:
        pins, blocks = rc.pinned_names(), rc.record_blocks()
        filed = rc.resolve_filings(blocks, pins)[0]
    finally:
        os.chdir(here)
    out = []
    for k, (title, record, goals) in enumerate(blocks):
        names = sorted({rc.norm(g) for g in goals + filed.get(k, []) if rc.norm(g) in pins})
        if names and 'RETIRED' not in title:
            out.append((record, re.sub(r'^#+ (?:Category \w+: )?', '', title), names))
    return out, pins


def units():
    dt = script('tools/doc_tables.py')
    pin, func = dt.units(), dt.functions()
    args, pins = arguments()
    where = {n: r for r, _, names in args for n in names}
    rows, sums = [], [0, 0, 0]
    for job, (name, header, which) in dt.UNITS.items():
        p, n = pin[job]
        fs = which if header is None else sum(1 for f, _ in func[header] if re.match(which, f))
        mine = [g for g, u in pins.items() if {'frama-c-stack': 'cc-vec'}.get(job, job) in u]      # its job reads cc-vec's list
        own = sum(1 for g in mine if owner(g)[0] == header)
        rows.append((name if name.endswith('.h') or ' ' in name else f'{name}', str(fs) if fs else '—', str(n), f'{p} ({dt.percent(p, n)})',
                     str(n - p), str(own) if n > p else '—',
                     ', '.join(sorted({where[g] for g in mine if g in where}, key=lambda r: int(r[7:]))) or '—'))
        sums = [sums[0] + fs, sums[1] + n, sums[2] + p]
    rows.append(('**all**', str(sums[0]), str(sums[1]), f'{sums[2]} ({dt.percent(sums[2], sums[1])})', str(sums[1] - sums[2]), '', ''))
    return table(('unit', 'functions', 'goals', 'proved', 'not', 'of these its own', 'argued in'), '|:--|--:|--:|--:|--:|--:|:--|', rows)


def families():
    dt = script('tools/doc_tables.py')
    args, pins = arguments()
    where = {n: r for r, _, names in args for n in names}
    rows = []
    for fam, (line, fct) in dt.families().items():
        mine = [g for g, u in pins.items() if 'cc-' + fam in u]
        p, n = line or (0, 0)
        rows.append((f'`{fam}`', str(len(fct)) if fct else '—', str(n), f'{p} ({dt.percent(p, n)})' if n else 'measured', str(n - p),
                     ', '.join(sorted({where[g] for g in mine if g in where}, key=lambda r: int(r[7:]))) or '—'))
    return table(('family', 'functions', 'goals', 'proved', 'not', 'argued in'), '|:--|--:|--:|--:|--:|:--|', rows)


def argued():
    args, pins = arguments()
    used, rows = set(), []
    for record, title, names in args:
        k = [x for x in REASONS if x[0] == record and title.startswith(x[1])]
        if len(k) != 1:
            problems.append(f'tools/trace/trace.py: REASONS has {len(k)} lines for {record}, {title[:60]}')
            continue
        used.add(k[0])
        rows.append((REASONS[k[0]], record, str(len(names)),
                     ', '.join(sorted({re.sub(r'^(frama-c|cc)-', '', u) for g in names for u in pins[g]}))))
    for k in sorted(set(REASONS) - used):
        problems.append(f'tools/trace/trace.py: REASONS: {k[0]}, {k[1]}: no such argument is in force')
    return f'{len(pins)} goals, by name, are left in all, and each has one of these {len(args)} arguments:\n\n' + \
        table(('why it is true, and why no prover finds it', 'record', 'goals', 'in the units and families'), '|:--|:--|--:|:--|', rows)


# ------------------------------------------------------------- the history --

def history():
    """The records, the newest first."""
    rows = []
    for part in re.split(r'^(?=## )', read('docs/deviations.md'), flags=re.M):
        m = re.match(r'## (VERIFY-\d+(?:-M)?): (.*)', part)
        if not m:
            continue
        day = re.search(r'^\| \*\*Date\*\* +\| (\d{4}-\d\d-\d\d)', part, re.M)
        hit, miss = (len(re.findall(rf'^\| [A-Z]+\d+[a-z]? \| \*\*{w}', part, re.M)) for w in ('MATCH', 'MISS'))
        title = re.sub(r'^Pre-registration — ', '', m[2]).replace('|', '\\|')
        state = ' '.join(re.findall(r'^\| \*\*Status(?: update)?\*\* +\| (.*?) \|$', part, re.M))
        words = re.findall(r'CLOSED: (\w+) of (\w+)', state)
        if not hit + miss and words and set(words[-1]) <= set(NUMBERS):
            hit, miss = NUMBERS[words[-1][0]], NUMBERS[words[-1][1]] - NUMBERS[words[-1][0]]
        said = f'{hit} of {hit + miss}' if hit + miss else 'open' if state.startswith('PREDICTED') and not re.search('clos|scored', state, re.I) else '—'
        rows.append((m[1], day[1] if day else '—', title, said))
    return table(('record', 'day', 'what', 'predictions held'), '|:--|:--|:--|--:|', rows[::-1])


# --------------------------------------------------------------- the tests --

def untested():
    """The functions that a program may call and no test names."""
    of, words = functions(), set()
    files = [os.path.relpath(f, ROOT) for e in ('c', 'h', 'cpp') for f in glob.glob(os.path.join(ROOT, 'test/**/*.' + e), recursive=True)]
    for f in files:
        words |= set(re.findall(r'[A-Za-z_]\w+', read(f)))
    out = []
    for f, h in sorted(of.items()):
        if f in words or f.endswith('_') or f in UNNAMED:
            continue
        other = re.sub(r'_u32(_8|_u32|_Error)?(?=_|$)', r'_\\w+', re.escape(f))      # the macro's, at another type
        other = re.sub(r'^(option|result)_(?:hashmap_val_t|isize|usize|charp|f64|i64|u64|\w+?)(_Error)?_(?=\w+$)', r'\1_\\w+_', other)
        if any(re.fullmatch(other, w) for w in words):
            continue
        out.append((f, h))
    # a name that a test's macro puts together
    for h in sorted({h for _, h in out}):
        own = [f for f in files if os.path.basename(f) == os.path.basename(h)[:-2] + '_test.c']
        for f in own:
            r = subprocess.run(['gcc', '-std=c99', '-E', '-I.', *(f'-I{d}' for d in LAYERS), f],
                               cwd=ROOT, capture_output=True, encoding='utf-8')
            here, mine = set(), False
            for ln in r.stdout.split('\n'):
                m = re.match(r'# \d+ "([^"]+)"', ln)
                if m:
                    mine = m[1] == f
                elif mine:
                    here |= set(re.findall(r'[A-Za-z_]\w+', ln))
            out = [(a, b) for a, b in out if b != h or a not in here]
    return out


# ---------------------------------------------------- docs/verification.md --

VERIFIED = 'docs/verification.md'
LAYER_OF = {'core': '4', 'semantics': '5', 'data': '6'}
# Each class of machine models, as tools/machdeps/pins names it, and how many
# models it has.
CLASSES = (('ilp32', 5), ('ilp32s', 2), ('lp64', 3), ('llp64', 1))


def owner(name):
    """(header, function) of a goal: the function of the library that is
    named in it."""
    of, parts = functions(), name.split('_')[1:]
    for k in range(len(parts), 0, -1):
        f = at_u32('_'.join(parts[:k]))
        for g in (f, f + '_'):
            if g in of:
                return of[g], g
        # Option and Result at a type that the metrics do not have.
        m = re.match(r'(option|result)_\w*?_((?:and|combine|eq|err|expect|filter|get|is|map|none|ok|or|replace|some|take|unwrap)(?:_\w+)?)$', f)
        g = m and f"{m[1]}_u32_{'Error_' if m[1] == 'result' else ''}{m[2]}"
        if g in of:
            return of[g], g
    return None, None


def typed(f):
    """A function's name with T for the type that its pin has."""
    return re.sub(r'_u32_Error(?=_)', '_T_E', re.sub(r'(?<![a-z0-9])(vec|deque|option|stack|queue|slice|array)_u32(_8)?(?=_)',
                                                     lambda m: m[1] + '_T' + ('_N' if m[2] else ''), f))


def card():
    dt = script('tools/doc_tables.py')
    pin, fams = dt.units(), dt.families()
    count = {j: w if h is None else sum(1 for f, x in functions().items() if x == h and re.match(w, f)) for j, (_, h, w) in dt.UNITS.items()}
    summed = list(pin)
    a, b = (sum(pin[j][k] for j in summed) for k in (0, 1))
    c, d = (sum(f[0][k] for f in fams.values() if f[0]) for k in (0, 1))
    heads = len([j for j in summed if j not in dt.NOT_A_HEADER])
    alone = collections.Counter(l.split()[0] for f in glob.glob(os.path.join(ROOT, 'tools/agreement/pins/*.txt'))
                                for l in read(os.path.relpath(f, ROOT)).split('\n') if l and not l.startswith('#'))
    cbmc, cpa = script('tools/cbmc/cbmc.py'), script('tools/cpachecker/cpachecker.py')
    held = sum(len(v) for v in harnesses(cbmc, verified(cbmc)).values())
    a2, b2 = (sum(len(v) for v in harnesses(cpa, f(cpa)).values()) for f in (claims, overflow))
    names, mine = functions(), set()
    for _, fct in fams.values():
        mine |= {at_u32(f) for f in fct or () if at_u32(f) in names}
    said = {g for j in summed for g in (f for f, h in names.items() if h == dt.UNITS[j][1] and re.match(dt.UNITS[j][2], f))}
    return table(('what', 'how much'), '|:--|:--|', [
        ('headers proved in units of their own', f'**{heads}**, of `core/`, `semantics/` and `data/`, '
         f'with {sum(count[j] for j in summed)} functions; `lifetime.h` in one configuration of four'),
        ('goals of these units', f'{b}: **{a} proved ({dt.percent(a, b)})**, {b - a} left, each with its name and its argument'),
        ('goals of the families', f'{d} in {len(fams)} families of `7`: {c} proved ({dt.percent(c, d)}), {d - c} left. They prove '
         f"{len(mine - said)} functions more: `algo/`'s, `util/`'s and those that `data/`'s macros make"),
        ('of the units\' goals, those that one prover alone proves', f'{alone["one"]}, and {alone["two"]} that two of the three do (`13`)'),
        ('proved in Coq', f"{sum(dt.BY_COQ.values())} goals that the provers leave (`12`), counted as left above: {dt.BY_COQ['frama-c-bits']} of "
         f"`bits.h`, {dt.BY_COQ['frama-c-ptr']} of `ptr.h`, {dt.BY_COQ['frama-c-memory']} of `memory.h`, {dt.BY_COQ['frama-c-bitset']} of `bitset.h`, "
         f"{dt.BY_COQ['frama-c-hashmap']} of the hash map, {dt.BY_COQ['cc-random']} of `random.h` and {dt.BY_COQ['cc-crc']} of `crc.h`, the units' "
         f"again in each unit that includes them; and {sum(dt.BY_COQ_ELSEWHERE.values())} that only the Cortex-M4 or the MSP430 leaves"),
        ('functions that CBMC checks', f'{held}, by {len(cbmc.UNITS)} files of harnesses (`18`)'),
        ('and CPAchecker', f'the claims of {a2} of them, and no signed overflow in {b2} (`19`)'),
    ])


def unit(job):
    """One proof unit: its functions, what is proved of it, what is left and
    why, and what else checks it."""
    dt = script('tools/doc_tables.py')
    ag = script('tools/agreement/agreement.py')
    name, header, which = dt.UNITS[job]
    p, n = dt.units()[job]
    args, pins = arguments()
    where = {g: (r, t) for r, t, names in args for g in names}
    source, model, flags = ag.UNITS[job]
    extra = [x for x in ag.EXTRA.get(job, ()) if x.startswith('-')]
    rows = []
    if header:
        fs = sorted(f for f, h in functions().items() if h == header and re.match(which, f))
        rows.append((f'{len(fs)} functions' if len(fs) > 1 else 'one function', ', '.join(f'`{typed(f)}`' for f in fs)))
    d = (header or 'core/').split('/')[0]
    rows.append(('proved', f'**{p} of {n} goals** ({dt.percent(p, n)}), by `{job}` in `{LAYER_OF[d]}`, from `{source}` with the memory model {model}'
                 + (', `-CC`' if flags.startswith('-CC') else '') + ''.join(f', `{x}`' for x in extra)))
    mine = [g for g, u in pins.items() if {'frama-c-stack': 'cc-vec'}.get(job, job) in u]
    by = collections.Counter(owner(g)[0] for g in mine)
    own = [g for g in mine if owner(g)[0] == header]
    if n - p != len(mine):
        problems.append(f'{job}: {n - p} goals are left, and {len(mine)} names are pinned')
    if n == p:
        rows.append(('left', 'none'))
    else:
        rest = [f'{k} of `{os.path.basename(h or "?")}`\'s' for h, k in by.most_common() if h != header]
        rows.append(('left', f'{n - p}: ' + ', '.join(([f'**{len(own)} of its own**, below'] if own else ['none of its own']) + rest)))
    rows.append(('at other machine models', models(job, mine)))
    e = evidence()
    if header:
        rows.append(('conditions covered', e['cond'].get(header, '—')))
        m = e['bounded'].get(header)
        cpa = e['cpa'].get(header)
        rows.append(('checked by CBMC', f'{m} functions' if m and m > 1 else 'its function' if m else '—'))
        if cpa:
            rows.append(('and by CPAchecker', cpa if cpa.startswith('sums') else 'claims of ' + cpa.replace('sums', 'sums of')))
        rows.append(("in Eva's programs", ', '.join(f'`{x}`' for x in sorted(e['programs'].get(header, ()))) or '—'))
    smoke = sum(int(l.split()[1]) for l in read(f'tools/smoke/pins/{job}.txt').split('\n') if l and not l.startswith('#'))
    rows.append(('smoke tests that fail', str(smoke) if smoke else 'none'))
    out = table(('', ''), '|:--|:--|', rows)
    if own:
        left = collections.defaultdict(collections.Counter)
        for g in own:
            left[where.get(g)][owner(g)[1]] += 1
        lines = []
        for k, fs in sorted(left.items(), key=lambda x: -sum(x[1].values())):
            reason = [v for (r, t), v in REASONS.items() if k and r == k[0] and k[1].startswith(t)]
            lines.append((str(sum(fs.values())), ', '.join(f'`{typed(f)}`' + (f' {c}' if c > 1 else '') for f, c in sorted(fs.items())),
                          reason[0] if reason else '?', k[0] if k else '?'))
        out += '\n\nIts own that are left:\n\n' + table(('goals', 'in', 'why they are true, and why no prover finds it', 'argued in'),
                                                      '|--:|:--|:--|:--|', lines)
    return out


def models(job, mine):
    """What a unit leaves at the models that are not x86-64."""
    def same(g):
        return re.sub(r'^typed_(cast_)?', '', script('tools/record_coverage.py').norm(g))
    stem, here, said = job[8:], {same(g) for g in mine}, []

    def left(c):
        path = f'tools/machdeps/pins/{stem}.{c}.txt'
        if not os.path.exists(os.path.join(ROOT, path)):
            return None
        asked = re.search(r'^measured (VERIFY-\d+)$', read(path), re.M)
        if asked:                       # the record has it measured: it is not held yet
            being.add(asked[1])
            return None
        slow.update(same(l.split()[1]) for l in read(path).split('\n') if l.startswith('slow '))
        return {same(l.split()[0]) for l in read(path).split('\n') if l and not l.startswith(('#', 'proved', 'slow'))}
    slow, being = set(), set()
    at = {c: left(c) for c, _ in CLASSES}
    if all(v is not None for v in at.values()):
        said.append((sum(k for _, k in CLASSES), 'others in `11`', set().union(*at.values()) - here))
    for c, what in (('cortex_m4', 'Cortex-M4 in `10`'), ('ip16', "MSP430X's, of 16 bits, in `10`")):
        v = left(c)
        if v is not None:
            said.append((1, what, v - here))
    if not said:
        return f'measured since {", ".join(sorted(being))}, and not held yet' if being else 'not proved there'
    text = ' and at '.join((f'{k} ' if k > 1 else '') + w for k, w, _ in said)
    more = sorted(set().union(*(m for _, _, m in said)))
    return f'at {text}: ' + ('no goal is left that x86-64 proves' if not more else
                            f'{len(more)} left that x86-64 proves, {", ".join(f"`{g}`" for g in more)}') + \
        ''.join(f'; `{g}` in one run and not in the next' for g in sorted(slow))


def holds(cpa, u):
    """Whether CPAchecker holds anything of a unit of CBMC's, or measures at most."""
    return u in cpa.UNITS and (any(not cpa.measured_by(u, p) or (u, p) in cpa.OVERFLOW_HELD for p in cpa.UNITS[u]['paths'])
                               or any(x == u for x, _ in cpa.ANALYZED_HELD))


def side():
    """CBMC's and CPAchecker's runs of core/'s harnesses, unit by unit and path
    by path; the letters are the page's."""
    cbmc, cpa = script('tools/cbmc/cbmc.py'), script('tools/cpachecker/cpachecker.py')
    rows, all_, more, why = [], [0] * 5, [0] * 3, collections.Counter()
    for u, c in cbmc.UNITS.items():
        if not c['header'].startswith('core/') or not holds(cpa, u):
            continue
        first = True
        for path in cpa.UNITS[u]['paths']:
            like = path if path in c['paths'] else path.replace('_plain', '')
            away = cbmc.ABSENT.get((u, like), {})
            hs = [h for h in cpa.entries(u)[0] if h[8:] not in away]
            k = {(u, path, h) for h in hs}
            # CBMC
            if path in c['paths']:
                un = len(k & set(cbmc.UNDECIDED))
                z3 = len(k & set(cbmc.SOLVERS))
                aside = len(k & set(cbmc.SET_ASIDE))
                one = f'{len(hs) - un} verified' + (f', {z3} with Z3' if z3 else '') + (f'; {un} not run (g)' if un else '') + \
                    (f'; {aside} property set aside (g)' if aside else '')
                all_[0] += len(hs)
                all_[1] += len(hs) - un
                all_[2] += un
            else:
                one = "not a path of CBMC's (a)"
                more[0] += len(hs)
            # the claims
            held = [a for (x, a) in cpa.ANALYZED_HELD if x == u]
            if held:
                q = {(u, path, h, held[0]) for h in hs}
                no, false = len(q & set(cpa.UNDECIDED_UNDER)), len(q & set(cpa.SET_ASIDE_UNDER))
                own = sum(1 for h in hs if cpa.cbmc_only(u, h))
                true = len(hs) - no - false - own
                two = f'{held[0]} analysis (e): '
            elif cpa.measured_by(u, path):
                two = 'measured, no verdict (a)'
                true = None
            else:
                no, false, own = len(k & (set(cpa.UNDECIDED) | set(cpa.CLAIMS_UNDECIDED))), len(k & set(cpa.SET_ASIDE)), 0
                true, two = len(hs) - no - false, ''
            if true is not None:
                two += f'{true} TRUE' + (', the counter at 1 (f)' if (u, path) == ('tools/cbmc/lifetime.c', 'plain') else '') + \
                    (f'; {no} not run (b)' if no else '') + (f'; {false} set aside (c)' if false else '') + (f'; {own} not run (d)' if own else '')
            if path in c['paths']:
                why['a'] += len(hs) if true is None else 0
                if true is not None:
                    why['b'] += no - len(k & set(cbmc.UNDECIDED))
                    why['c'] += false
                    why['d'] += own
            # the sums
            if cpa.measured_by(u, path) and (u, path) not in cpa.OVERFLOW_HELD:
                three, sums = 'measured, no verdict (a)', None
            else:
                own = sum(1 for h in hs if cpa.cbmc_only(u, h))
                no = len(k & (set(cpa.UNDECIDED) | set(cpa.OVERFLOW_UNDECIDED)))
                sums = len(hs) - no - own
                three = f'{sums} TRUE' + (f'; {no} not run (b)' if no else '') + (f'; {own} not run (d)' if own else '')
            to = all_ if path in c['paths'] else more
            to[-2] += true or 0
            to[-1] += sums or 0
            rows.append((f"`{os.path.basename(c['header'])}`" if first else '', f'`{path}`', str(len(hs)), one, two, three))
            first = False
    n = sum(1 for r in rows if 'not a path' not in r[3])
    rows.append((f"**CBMC's {n} paths of these**", '', f'**{all_[0]}**', f'**{all_[1]} verified; {all_[2]} not run**',
                 f'**{all_[3]} TRUE**', f'**{all_[4]} TRUE**'))
    rows.append((f"**CPAchecker's {len(rows) - 1 - n} more**", '', f'**{more[0]}**', '', f'**{more[1]} TRUE**', f'**{more[2]} TRUE**'))
    text = (f'So CPAchecker holds {all_[3]} of the {all_[1]} runs that CBMC verifies of these headers. There two tools built apart vouch for a claim. '
            f'The other {sum(why.values())} rest on CBMC alone: {why["a"]} on the paths where CPAchecker stops at GCC\'s atomics (a), {why["b"]} '
            f'that it does not decide within its limits (b), {why["c"]} that it reports FALSE where CBMC verifies them (c), and {why["d"]} whose '
            f'claims are written in CBMC\'s own words (d). Its other analysis holds {all_[4]} of the {all_[1]} free of signed overflow.')
    return table(('header', 'path', 'runs', 'CBMC', 'CPAchecker: claims', 'CPAchecker: signed overflow'), '|:--|:--|--:|:--|:--|:--|', rows) + \
        '\n\n' + '\n'.join(wrap(text))


def beyond():
    """What 18 and 19 run beside core/."""
    cbmc, cpa = script('tools/cbmc/cbmc.py'), script('tools/cpachecker/cpachecker.py')
    rows = []
    for u, c in cbmc.UNITS.items():
        if c['header'].startswith('core/') and holds(cpa, u):
            continue
        names = cpa.entries(u)[0]
        runs = sum(len([h for h in names if h[8:] not in cbmc.ABSENT.get((u, p), {})]) for p in c['paths'])
        left = sum(1 for k in cbmc.UNDECIDED if k[0] == u)
        a = b = 0
        if u in cpa.UNITS:
            a, b = (sum(1 for h in names if f(cpa)(u, h[8:])) for f in (claims, overflow))
        rows.append((f'`{u[11:]}`', '`algo/`' if c['header'].startswith('algo/') else f"`{c['header']}`", str(len(names)), str(len(c['paths'])),
                     f'{runs - left}' + (f'; {left} not run' if left else ''), str(a) if a else '—', str(b) if b else '—'))
    return table(('harnesses', 'of', 'functions', 'paths', 'CBMC: verified', 'CPAchecker: claims', 'CPAchecker: signed overflow'),
                 '|:--|:--|--:|--:|--:|--:|--:|', rows)


def allowed():
    """The goals that a machine model leaves and x86-64 proves, each argued."""
    names = {'cortex_m4': 'Cortex-M4 (`10`)', 'ip16': "MSP430X's 16-bit model (`10`)", 'ilp32': 'ILP32 (`11`)',
             'ilp32s': 'ILP32, `char` signed (`11`)', 'lp64': 'LP64 (`11`)', 'llp64': 'LLP64 (`11`)'}
    check = script('tools/machdeps/check_pins.py')
    def where(u, c):        # the unit, and the model and its workflow; cc-NAME is a family of 7
        return (f'`{u[3:]}`', names[c].replace('`10`', '`7`')) if u.startswith('cc-') else (f'`{u}`', names[c])
    def mark(u, c, g):
        slow = f'slow {g}' in read(os.path.relpath(check.pin_file(u, c), ROOT)).split('\n')
        return ', in one run and not in the next' if slow else ''
    rows = collections.defaultdict(list)
    for (u, c, g), r in sorted(check.ARGUED.items()):
        rows[(*where(u, c), r)].append(f"`{re.sub(r'^typed_(cast_)?', '', g)}`{mark(u, c, g)}")
    return table(('unit or family', 'at', 'goals', 'argued in'), '|:--|:--|:--|:--|',
                 [(u, at, '; '.join(gs), r) for (u, at, r), gs in rows.items()])


def drivers():
    """Each driver of vmacros/vdrivers: what reads it, and what that proves."""
    dt, ag = script('tools/doc_tables.py'), script('tools/agreement/agreement.py')
    pin, fams, by = dt.units(), dt.families(), collections.defaultdict(list)
    for j, (source, _, _) in ag.UNITS.items():
        by[os.path.basename(source)].append((f'`{j}`', pin[j]))
    for fam, driver in re.findall(r'^ *- \{ family: (\w+), driver: ([\w.]+),', read('.github/workflows/proofs-cc.yml'), re.M):
        by[driver].append((f'`7`, family `{fam}`', fams[fam][0]))
    return table(('driver', 'read by', 'goals proved'), '|:--|:--|:--|',
                 [(f'`{os.path.basename(f)}`', '<br>'.join(n for n, _ in by[os.path.basename(f)]),
                   '<br>'.join(f'{x[0]} of {x[1]}' if x else 'measured' for _, x in by[os.path.basename(f)]))
                  for f in sorted(glob.glob(os.path.join(ROOT, 'vmacros/vdrivers/*.h'))) if os.path.basename(f) in by])


# --------------------------------------------------------------- the pages --

MAKE = {PAGE: {'matrix': matrix, 'results': results, 'missed': missed, 'whole': whole, 'units': units, 'families': families,
               'arguments': argued}, HISTORY: {'history': history},
        VERIFIED: {'card': card, 'side': side, 'beyond': beyond, 'models': allowed,
                   **{f'unit {j}': (lambda j=j: unit(j)) for j in script('tools/doc_tables.py').UNITS}},
        'docs/vmacros.md': {'drivers': drivers}}
MARK = re.compile(r'(<!-- trace\.py: (?!end )(\w+(?: [\w-]+)?) -->\n)(.*?)(<!-- trace\.py: end -->)', re.S)


def pages(put):
    """Each page's tables made again: put into it, or compared with it."""
    said = []
    for page, make in MAKE.items():
        text = read(page)
        names = [m[2] for m in MARK.finditer(text)]
        if sorted(names) != sorted(make):
            problems.append(f'{page}: its tables are {", ".join(names) or "none"}, and should be {", ".join(make)}')
            continue
        new = MARK.sub(lambda m: m[1] + '\n' + make[m[2]]() + '\n\n' + m[4], text)
        said.append(f'{page}: {len(names)} table(s)')
        if put:
            with open(os.path.join(ROOT, page), 'w', encoding='utf-8') as f:
                f.write(new)
        elif new != text:
            for m, w in zip(MARK.finditer(text), MARK.finditer(new)):
                a, b = m[3].split('\n'), w[3].split('\n')
                gone, come = [x for x in a if x not in b], [x for x in b if x not in a]
                if a != b:
                    problems.append(f'{page}: {m[2]}: {len(gone)} line(s) that are not so now, {len(come)} that it lacks; '
                                    f'first: {(come or gone or ["the order"])[0][:200]}')
    return said


def check():
    said = pages(False)
    gaps = untested()
    for f, h in gaps:
        problems.append(f'{h}: no test calls {f}')
    for p in problems:
        print(f'::error title=traceability::{p}')
    n = len(functions())
    print(f"traceability: {'; '.join(said)}; {n} functions, {n - len(gaps)} called by a test, or by one that is; "
          f'{len(problems)} problem(s)')
    if problems:
        print('python3 tools/trace/trace.py write makes the tables again')
    return 1 if problems else 0


def main(argv):
    if argv[1:] == ['write']:
        for s in pages(True):
            print(s)
        for p in problems:
            print(p)
        return 1 if problems else 0
    if argv[1:] == ['check']:
        return check()
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
