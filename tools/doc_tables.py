#!/usr/bin/env python3
"""
doc_tables.py -- the documents' figures are the pins' (VERIFY-381).

CI holds each unit's proved goals, each header's size and each function's
length to a pin, and a figure that moves fails its job. The documents give
the same figures again, and nothing compared the two: by VERIFY-380 the
table at the top of docs/verification.md was 4 goals short and counted 24
functions too many, nine rows of docs/code-size.md were behind, and
saturating.h and algo/ were missing from docs/traceability.md. This check
reads both:

- docs/verification.md: the row of each family of 7, algo/'s nine and util/'s
  among them. Its other tables, docs/traceability.md's and docs/vmacros.md's of
  the drivers are made and held by tools/trace/trace.py, from the same pins
  (VERIFY-429, VERIFY-430);
- docs/code-size.md: the rows of its two tables, as `size.py table` prints
  them, and docs/stack-use.md's, as `stack.py table` does (VERIFY-425);
- MC/DC, since VERIFY-382: algo/'s and util/'s rows in docs/verification.md,
  and each cover TU's in docs/vmacros.md;
- counts that other pages give in a sentence (FACTS, below): headers a
  freestanding build can use, tests, Eva's programs, functions measured,
  MISRA's findings and suppressions, and, since VERIFY-406, util/'s
  functions and those of them that have a contract; and since VERIFY-429 what
  Eva leaves open, E-ACSL's results, the examples in the headers' comments
  and the idioms catalogue.

The figures come from where CI holds them: the proved line in each job of
the three proof workflows, the matrix of proofs-cc.yml, tools/size/pins.txt,
tools/metrics/pins.txt, which has a row for each function,
tools/coverage/pins.txt, and the other pins files. A family marked
`measured` has no pin yet, and its rows say "measured". So a change that
moves a pin moves the page in the same push.

Not compared: a figure a page gives as history, with its date or its
record; the lines and branches covered, which no pin holds; and what the
text says beside the figures.

    python3 tools/doc_tables.py check    compare; exit 1 on a difference
    python3 tools/doc_tables.py show     the figures, as the pins give them
"""
import collections
import glob
import importlib.util
import json
import os
import re
import subprocess
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
CC_WORKFLOW = '.github/workflows/proofs-cc.yml'
LIBRARY = ('core', 'semantics', 'data', 'algo', 'util')
ALGO = ('any_all', 'filter', 'find', 'fold', 'map', 'reverse', 'search', 'sort', 'unique')

# Each unit's name in the documents' tables, and the functions it proves:
# those of its header's rows in tools/metrics/pins.txt that the pattern
# matches, where the rows hold others too (a type the header instantiates,
# or a helper with no contract). frama-c-lifetime's one function is compiled
# in no unit the metrics measure, and frama-c-compare-order's are its
# driver's, not the library's.
UNITS = {
    'frama-c-checked': ('checked.h', 'core/primitives/checked.h', ''),
    'frama-c-saturating': ('saturating.h', 'core/primitives/saturating.h', ''),
    'frama-c-bits': ('bits.h', 'core/primitives/bits.h', ''),
    'frama-c-compare': ('compare.h', 'core/primitives/compare.h', ''),
    'frama-c-compare-order': ("compare.h's order", None, 0),
    'frama-c-ptr': ('ptr.h', 'core/primitives/ptr.h', ''),
    'frama-c-lifetime': ('lifetime.h', None, 1),
    'frama-c-slice': ('slice.h', 'core/slice.h', ''),
    'frama-c-memory': ('memory.h', 'core/memory.h', ''),
    'frama-c-arena': ('arena.h', 'core/arena.h', ''),
    'frama-c-pool': ('pool.h', 'core/pool.h', ''),
    'frama-c-region': ('region.h', 'core/region.h', ''),
    'frama-c-error': ('error.h', 'semantics/error.h', ''),
    'frama-c-option': ('option', 'semantics/option/option.h', ''),
    'frama-c-result': ('result', 'semantics/result/result.h', ''),
    'frama-c-borrow': ('borrow.h', 'semantics/borrow.h', ''),
    'frama-c-diag': ('diag.h', 'semantics/diag.h', ''),
    'frama-c-vec': ('vec', 'data/vec/vec.h', ''),
    'frama-c-deque': ('deque', 'data/deque/deque.h', ''),
    'frama-c-bitset': ('bitset', 'data/bitset.h', ''),
    'frama-c-priority-queue': ('priority_queue.h', 'data/priority_queue.h', r'pq_(?!lifetime_)'),
    'frama-c-range': ('range.h', 'data/range.h', r'range_'),
    'frama-c-stringbuf': ('stringbuf.h', 'data/stringbuf.h', ''),
    'frama-c-vec-range': ('vec_range.h', 'data/vec/vec_range.h', ''),
    'frama-c-vec-fmt': ('vec_fmt.h', 'data/vec/vec_fmt.h', ''),
    'frama-c-stack': ('stack.h', 'data/stack.h', ''),
    'frama-c-array': ('array.h', 'data/array.h', ''),
    'frama-c-hashmap': ('hashmap', 'data/hashmap/hashmap.h', r'hashmap_|hm_'),
}
# Goals of a unit's or a family's own that no prover of its job proves and Coq does
# (`12 · Coq`): tools/coq/replay.sh has eleven of bits.h, exact.py eight more and
# nine of the bitset, masks.py the others; and those that only another machine
# model leaves, the Cortex-M4 or the MSP430.
BY_COQ = {'frama-c-bits': 19, 'frama-c-ptr': 8, 'frama-c-memory': 2, 'frama-c-bitset': 14, 'frama-c-hashmap': 1,
          'cc-random': 2, 'cc-crc': 1}
BY_COQ_ELSEWHERE = {'frama-c-hashmap': 1, 'cc-filter': 1, 'cc-unique': 1, 'cc-reverse': 2}
# The files that count the conditions of a module whose own header does not: a
# macro's are in the file that uses it.
COVERED_IN = {
    'fold': ('vmacros/coverage/fold_cover.c',),
    'result_cover.c': ('vmacros/coverage/result_cover.c', 'vmacros/vdrivers/result_verify.h'),
}
NOT_A_HEADER = ('frama-c-compare-order',)

problems = []
compared = 0


def read(path):
    with open(os.path.join(ROOT, path), encoding='utf-8') as f:
        return f.read()


def script(path):
    """A script of tools/, as a module."""
    spec = importlib.util.spec_from_file_location(os.path.basename(path)[:-3],
                                                  os.path.join(ROOT, path))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def same(where, what, says, pin):
    """One figure compared."""
    global compared
    compared += 1
    if says != pin:
        says, pin = (f'{x[0]}/{x[1]}' if isinstance(x, tuple) and len(x) == 2 else
                     ', '.join(map(str, x)) if isinstance(x, (list, tuple)) else x for x in (says, pin))
        problems.append(f'{where}: {what}: {says}, where the pins give {pin}')


# ---------------------------------------------------------------- the pins --

def units():
    """{job: (proved, goals)}, the proved line each proof job pins."""
    agreement = script('tools/agreement/agreement.py')
    out = {}
    for job, lines in agreement.proof_jobs().items():
        if job in agreement.OTHER_MODELS:
            continue
        text = '\n'.join(ln for ln in lines if not ln.lstrip().startswith('#'))
        found = {(int(a), int(b)) for a, b in re.findall(
            r'(?:EXPECTED_PROVED="|PIN_PROVED="|"\$\{PROVED_COUNT\}" != "|grep -q "Proved goals: )'
            r'(\d+) / (\d+)"', text)}
        if len(found) != 1:
            problems.append(f'{job}: its pinned total is not read: {sorted(found)}')
            continue
        out[job] = found.pop()
    for job in sorted(set(out) ^ set(UNITS)):
        problems.append(f'{job}: a proof job without a row in UNITS here, or a row without its job')
    return {j: v for j, v in out.items() if j in UNITS}


def families():
    """{family: (proved, goals), or None where it is measured; and its
    functions, where the family names them}, from proofs-cc.yml's matrix."""
    out = {}
    for row in re.findall(r'^ *- \{ (family: .*?) \}$', read(CC_WORKFLOW), re.M):
        name = re.match(r'family: (\w+)', row).group(1)
        fct = re.search(r'fct: "([^"]*)"', row)
        line = re.search(r'proved: "(\d+) / (\d+)"', row)
        measured = 'measured: true' in row
        if bool(line) == measured:
            problems.append(f'{CC_WORKFLOW}: {name} is measured and pinned, or neither')
        out[name] = (None if measured or not line else (int(line.group(1)), int(line.group(2))),
                     fct.group(1).split(',') if fct else None)
    return out


def functions():
    """{header: its functions}, from the metrics' pins."""
    out = collections.defaultdict(list)
    for ln in read('tools/metrics/pins.txt').split('\n'):
        p = ln.split()
        if len(p) == 4 and p[2].isdigit():
            out[p[0]].append((p[1], int(p[3])))
    return out


# --------------------------------------------------------------- the pages --

def tables(path, section, head):
    """The rows of each table under the heading SECTION, down to the next
    heading of its level or above, whose first column is headed HEAD: lists
    of cells, without their bold and code."""
    text = read(path)
    m = re.search('^' + re.escape(section), text, re.M)
    if not m:
        problems.append(f'{path}: no heading {section!r}')
        return []
    level = len(section) - len(section.lstrip('#'))
    text = text[m.end():]
    n = re.search(r'^#{1,%d} ' % level, text, re.M)
    out, inside = [], None
    for ln in (text[:n.start()] if n else text).split('\n') + ['']:
        if not ln.startswith('|'):
            inside = None
            continue
        cells = [c.strip().strip('*').strip().replace('`', '') for c in ln.strip().strip('|').split('|')]
        if inside is None:
            inside = cells[0] == head
        elif inside and not re.match(r'^[-: ]+$', cells[0]):
            out.append(cells)
    if not out:
        problems.append(f'{path}: no table headed {head!r} under {section!r}')
    return out


def pair(cell):
    """The first A/B or A / B of a cell, as numbers."""
    m = re.search(r'(\d+) ?/ ?(\d+)', cell)
    return (int(m.group(1)), int(m.group(2))) if m else None


def percent(a, b):
    return f'{100.0 * a / b:.2f}%'


def one_row(where, table, name):
    """The one row of TABLE whose first cell is NAME, or NAME and a bracket."""
    got = [r for r in table if r and (r[0] == name or r[0].startswith(name + ' ('))]
    if len(got) != 1:
        problems.append(f'{where}: {len(got)} rows for {name}, not one')
        return None
    return got[0]


def family_rows(where, table, fam, names):
    """A table of families: name, functions, proved / goals, the rest free."""
    for name in names:
        r = one_row(where, table, name)
        if r is None:
            continue
        pin, fct = fam[name]
        if fct is not None:
            same(where, f"{name}'s functions", r[1], str(len(fct)))
        if pin is None:
            same(where, f"{name}'s goals", 'measured' if 'measured' in r[2] else r[2], 'measured')
        else:
            same(where, f"{name}'s goals", pair(r[2]), pin)


# util/'s headers, and the families that prove each (VERIFY-390).
UTIL = {'str/str_view.h': ['str_view'], 'str/str.h': ['str'], 'str/str_split.h': ['str_split'],
        'str/str_join.h': ['str_join', 'cstr_join'], 'str/intern.h': ['intern'], 'crc.h': ['crc'],
        'parse.h': ['parse'], 'random.h': ['random'], 'stopwatch.h': ['stopwatch']}


def verification(fam):
    page = 'docs/verification.md'
    family_rows(page, tables(page, '### `algo/`', 'Module'), fam, ALGO)
    family_rows(page, tables(page, "### The contracts in macros' bodies", 'Family'), fam,
                [f for f in fam if f not in ALGO and f not in sum(UTIL.values(), [])])
    # A header of util/ that two families prove has their sum, or is measured.
    whole = {h: (None if any(fam[f][0] is None for f in fs)
                 else tuple(sum(fam[f][0][k] for f in fs) for k in (0, 1)),
                 sum((fam[f][1] for f in fs), [])) for h, fs in UTIL.items()}
    family_rows(page, tables(page, '### `util/`', 'Header'), whole, UTIL)


def printed_tables(page, script):
    """A page whose tables its own script prints from the pins."""
    printed = subprocess.run([sys.executable, os.path.join(ROOT, script), 'table'],
                             capture_output=True, encoding='utf-8', cwd=ROOT)
    want = [ln for ln in printed.stdout.split('\n') if ln.startswith('|')]
    if printed.returncode or not want:
        problems.append(f'{script} table prints no table')
        return
    have = {ln for ln in read(page).split('\n') if ln.startswith('|')}
    for ln in want:
        name = '|'.join(ln.split('|')[:2]) + '|'
        got = [x for x in have if x.startswith(name)]
        same(page, 'a row', ln if ln in have else got[0] if len(got) == 1 else f'{len(got)} rows{name}', ln)
    for ln in sorted(have):
        if '|'.join(ln.split('|')[:2]) not in {'|'.join(x.split('|')[:2]) for x in want}:
            problems.append(f'{page}: a row that {script} table does not print: {ln}')


def mcdc():
    """The coverage's pins against the pages that repeat them."""
    pins = {f: v[:2] for f, v in script('tools/coverage/coverage.py').read_pins()[0].items()}

    def of(name, path):
        files = COVERED_IN.get(name, (path,))
        if any(f not in pins for f in files):
            problems.append(f'{name}: tools/coverage/pins.txt has no {" or ".join(files)}')
            return None
        return tuple(sum(pins[f][k] for f in files) for k in (0, 1))

    page = 'docs/verification.md'
    for r in tables(page, '### `algo/`', 'Module'):
        same(page, f"algo/{r[0]}'s MC/DC", pair(r[-1]), of(r[0], f'algo/{r[0]}/{r[0]}_impl.h'))
    for r in tables(page, '### `util/`', 'Header'):
        if r[3] != '—':
            same(page, f"util/{r[0]}'s MC/DC", pair(r[3]), of(r[0], f'util/{r[0]}'))

    page = 'docs/vmacros.md'
    for row in re.findall(r'^\|.*$', read(page), re.M):
        m = re.search(r'`(?:vmacros/coverage/)?(\w+_cover\.c)`[^|`]*?(\d+)/(\d+)', row)
        if m:
            same(page, f"{m[1]}'s MC/DC", (int(m[2]), int(m[3])), of(m[1], f'vmacros/coverage/{m[1]}'))


def eva_open():
    """What Eva leaves open at x86_64, from its pins: the alarms, the assertions,
    the calls the programs make and those the library makes, and by program the
    lines of the checks that it does not confirm. And E-ACSL's results."""
    rows = [ln for ln in read('tools/eva/pins/x86_64.txt').split('\n') if not ln.startswith('#')]
    heads = [ln for ln in rows if re.match(r'\w+ @ x86_64: ', ln)]

    def total(pattern):
        return sum(int(m[1]) for m in (re.search(pattern, ln) for ln in heads) if m)
    lines = {ln.split(' @ ')[0]: {int(n) for n in m[1].split(',')}
             for ln in heads for m in [re.search(r'not confirmed at lines ([\d,]+)', ln)] if m}
    runs = collections.Counter(' '.join(ln.split()[1:]) for ln in read('tools/eva/eacsl_pins.txt').split('\n')
                               if ln and not ln.startswith(('#', 'program ')))
    return (total(r'; alarms (\d+);'), sum('user assertion' in ln for ln in rows if ln not in heads),
            total(r'program calls: 0 invalid, (\d+) unknown'), total(r'library calls: 0 invalid, (\d+) unknown'),
            lines, runs)


def checks_said(lines):
    """The checks that tools/eva/README.md's table explains, program by program."""
    page = 'tools/eva/README.md'
    part = read(page).split('### Checks Eva cannot confirm', 1)[1].split('\n## ', 1)[0]
    said = collections.defaultdict(set)
    for name, ns in re.findall(r'`(\w+)\.c` ((?:\d+(?:, )?)+)', part):
        said[name] |= {int(n) for n in re.findall(r'\d+', ns)}
    for name in sorted(set(said) | set(lines)):
        same(page, f'the checks of {name}.c', sorted(said.get(name, ())), sorted(lines.get(name, ())))


def compcert():
    """analysis.yml's pins of CompCert's tests: target -> [(built, run)], in
    the order of its jobs; of a target that links nothing, run is ''."""
    out, target = collections.defaultdict(list), None
    for line in read('.github/workflows/analysis.yml').split('\n'):
        target = (re.search(r'\btarget: ([\w-]+)$', line) or [None, target])[1]
        m = re.match(r'\s+pin: "(\d+) / \d+ (?:compiled|built)(?:, (\d+) ran)?', line)
        if m:
            out[target].append((m[1], m[2] or ''))
    return out


def facts(func, fam):
    """What other pages say in a sentence: (page, pattern, its groups)."""
    free = [ln.split() for ln in read('tools/freestanding/pins.txt').split('\n')
            if re.match(r'^(?:core|semantics|data|algo|util)/', ln)]
    can = str(sum(1 for p in free if p[1] == 'freestanding'))
    headers = str(sum(len(glob.glob(os.path.join(ROOT, d, '**', '*.h'), recursive=True))
                      for d in LIBRARY))
    tests = str(len(re.findall(r'^ *canon_c_test\(', read('CMakeLists.txt'), re.M)))
    programs = str(len(script('tools/eva/eva.py').PROGRAMS))
    lengths = [s for fs in func.values() for _, s in fs]
    bands = [str(sum(1 for s in lengths if lo < s <= hi))
             for lo, hi in ((0, 10), (10, 20), (20, 40), (40, 60), (60, 10 ** 6))]
    misra = [ln.split() for ln in read('tools/misra/pins.txt').split('\n')
             if ln and not ln.startswith('#')]
    quiet = collections.Counter()
    for d in LIBRARY + ('integrations',):
        for h in glob.glob(os.path.join(ROOT, d, '**', '*.h'), recursive=True):
            quiet.update(re.findall(r'cppcheck-suppress misra-c2012-([0-9.]+)',
                                    read(os.path.relpath(h, ROOT))))
    n = str(len(free))
    cbmc = script('tools/cbmc/cbmc.py')
    trace = script('tools/trace/trace.py')
    bounded = str(sum(len(v) for v in trace.harnesses(cbmc, trace.verified(cbmc)).values()))
    runs = tuple(re.search(r'\*\*(\d+)[^*]*\*\* \| \*\*(\d+) verified[^*]*\*\* \| \*\*(\d+) TRUE\*\* \| \*\*(\d+) TRUE', trace.side()).groups()[1:])
    smoke = [[ln.split() for ln in read(os.path.relpath(f, ROOT)).split('\n') if ln and not ln.startswith('#')]
             for f in glob.glob(os.path.join(ROOT, 'tools/smoke/pins/*.txt'))]
    dark = (str(sum(int(x[1]) for u in smoke for x in u)), str(sum(1 for u in smoke if u)))
    rules = str(sum(len(ln.split()) - 2 for ln in read('tools/metacsl/pins.txt').split('\n') if ln.startswith('frama-c-')))
    open_goals = str(sum(b - a for a, b in units().values()))
    alarms, asserts, ours, theirs, lines, acsl = eva_open()
    left = {k: k.split(': ', 1)[1].split() for k in acsl if k.startswith('runs, without: ')}   # E-ACSL's, by program
    some, without = str(sum(acsl[k] for k in left)), str(len({n for ns in left.values() for n in ns}))
    checks = str(sum(map(len, lines.values())))
    ex = script('tools/header_examples/examples.py')
    blocks = [len(ex.blocks(h)) for h in ex.headers()]
    examples = (str(sum(blocks)), str(sum(1 for b in blocks if b)))
    shapes = json.loads(read('tools/idioms/catalogue.json'))
    words = ('no one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen '
             'sixteen seventeen eighteen nineteen twenty').split()
    of_tests = r'\d+ of (?:the )?(\d+)(?= at | pass\b| tests\b| \(| \||, |;|\.)'
    # util/'s functions: each has a harness, which cbmc.py's own check holds,
    # and those with a contract stand in a family of the -CC proofs.
    util = sum(len(cbmc.harnesses(u)[0]) for u, spec in cbmc.UNITS.items()
               if spec['header'].startswith('util/'))
    said = sum(len(fam[f][1]) for fs in UTIL.values() for f in fs)
    whole, proved, other = str(util), str(said), str(util - said)
    pins = compcert()
    apple, intel, arm = pins['aarch64-macos'][0], pins['x86_64-macos'][0], pins['aarch64-linux'][1]
    bare = tuple(sorted({n for t, ps in pins.items() if 'eabi' in t for _, n in ps}))
    stop = str(int(apple[0]) - int(apple[1]))
    there, elsewhere = sum(BY_COQ.values()), sum(BY_COQ_ELSEWHERE.values())
    coq, of_bits = str(there + elsewhere), str(BY_COQ['frama-c-bits'])
    of_masks = str(BY_COQ['frama-c-ptr'] + BY_COQ['frama-c-memory'])
    of_more = str(there + elsewhere - BY_COQ['frama-c-bits'] - BY_COQ['frama-c-ptr'] - BY_COQ['frama-c-memory'])
    out = [
        ('README.md', r'CVC5 and, for (\d+) goals, Coq\)', (coq,)),
        ('README.md', r'Coq for (\d+) goals that the provers leave', (coq,)),
        ('docs/status.md', r'and Coq for (\d+) goals that they leave', (coq,)),
        ('docs/architectures.md', r'Coq also proves (\d+) goals of masks, shifts and counts that the provers leave, and (\d+) more at',
         (str(int(of_bits) + int(of_masks)), of_more)),
        ('tools/coq/README.md', r'as WP states it: (\d+) goals, in four jobs', (coq,)),
        ('tools/coq/README.md', r'\| 11 of `bits\.h`(?s:.*)\| (\d+): (\d+) of `bits\.h`, (\d+) of the bitset',
         (str(BY_COQ['frama-c-bits'] - 11 + BY_COQ['frama-c-bitset'] - 5), str(BY_COQ['frama-c-bits'] - 11), str(BY_COQ['frama-c-bitset'] - 5))),
        ('.github/workflows/README.md', r'counts and inductions, (\d+) goals, proved in Coq', (coq,)),
        ('docs/frama-c.md', r"Coq's kernel for (\d+) goals that they leave", (coq,)),
        ('docs/frama-c.md', r"and Coq's (\d+) scripts", (coq,)),
        ('docs/verification.md', r'\*\*(\d+) goals are proved in Coq\*\*: (\d+) of `bits\.h` \(VERIFY-061, VERIFY-455\), (\d+) of .*?, and (\d+) of', (coq, of_bits, of_masks, of_more)),
        ('docs/verification.md', r'CVC5 \(and, for (\d+) goals, Coq\)', (coq,)),
        ('docs/traceability.md', r'and (\d+) goals that no prover finds are proved in Coq', (str(there),)),
        ('docs/traceability.md', r'counted here as not proved: (\d+) of `bits\.h`, (\d+) of `ptr\.h`, (\d+) of `memory\.h`, (\d+) of `bitset\.h`',
         tuple(str(BY_COQ['frama-c-' + u]) for u in ('bits', 'ptr', 'memory', 'bitset'))),
        ('README.md', r'those of `util/`, but for (\d+) of its (\d+), which', (other, whole)),
        ('RELEASES.md', r"those that (\d+) of `util/`'s (\d+) functions have", (proved, whole)),
        ('RELEASES.md', r'CBMC checks all (\d+) \(', (whole,)),
        ('docs/status.md', r"of `util/`'s (\d+) functions, (\d+) have a contract", (whole, proved)),
        ('docs/status.md', r"Proofs of `util/`'s other (\d+) functions", (other,)),
        ('docs/status.md', r'CBMC, on (\d+) functions, each against', (bounded,)),
        ('docs/status.md', r'of the (\d+) runs that CBMC verifies on thirteen headers of `core/`, (\d+) held true again and (\d+) free', runs),
        ('README.md', r'a bounded model checker, on (\d+) functions', (bounded,)),
        ('README.md', r'holds (\d+) of the (\d+) runs that CBMC verifies on thirteen headers of core/, and (\d+) free', (runs[1], runs[0], runs[2])),
        ('docs/power-of-ten.md', r'(\d+) functions of `util/` have a contract', (proved,)),
        ('docs/power-of-ten.md', r'Its other (\d+), `data/convenience/`', (other,)),
        ('docs/verification.md', r"Of `util/`'s (\d+) functions, (\d+) have a contract", (whole, proved)),
        ('docs/verification.md', r'The other (\d+) have none: those that allocate', (other,)),
        ('.github/workflows/README.md', r'every function of `util/`, (\d+), on two paths', (whole,)),
        ('tools/eva/README.md', r"Open at x86_64: (\d+) alarms; (\w+) of Canon-C's own assertions; (\d+) calls the programs "
         r'make, and (\d+) the library makes, whose precondition Eva cannot decide; (\d+) checks',
         (str(alarms), words[asserts], str(ours), str(theirs), checks)),
        ('tools/eva/README.md', r'of the (\d+) are calls inside one', (str(theirs),)),
        ('tools/eva/README.md', r'Eva cannot confirm the (\d+) because', (checks,)),
        ('tools/eva/README.md', r'Today, of the (\d+) programs, (\d+) run whole, (\d+) run without the contracts of (\d+) '
         r'functions, and (\d+) are measured',
         (programs, str(acsl['runs']), some, without, str(sum(n for k, n in acsl.items() if k.startswith('measured'))))),
        ('docs/frama-c.md', r'Of the (\d+) programs, (\d+) run to their end with every contract, and (\d+) without those of (\d+) functions',
         (programs, str(acsl['runs']), some, without)),
        ('docs/using-eva.md', r'open, at x86_64, (\d+) alarms, (\d+) calls whose precondition Eva does not decide and (\d+) checks',
         (str(alarms), str(ours + theirs), checks)),
        ('docs/status.md', r'the (\d+) blocks of code in their comments', examples[:1]),
        ('.github/workflows/README.md', r"every block of code in the headers' comments, (\d+) in (\d+) headers", examples),
        ('tools/idioms/README.md', r'as committed it covers (\d+) jobs and (\d+) files, with (\d+) ACSL, (\d+) C and (\d+) family',
         tuple(str(len(shapes[k])) for k in ('verified_units', 'verified_closure', 'A', 'B', 'C'))),
        ('docs/power-of-ten.md', r'refuses the (\d+) headers that need the hosted C library', (str(len(free) - int(can)),)),
        ('README.md', r'(\d+) of the (\d+) compile: all of', (can, n)),
        ('docs/status.md', r'(\d+) of (\d+) compile, with no heap', (can, n)),
        ('docs/architectures.md', r'(\d+) of the (\d+) public headers', (can, n)),
        ('docs/power-of-ten.md', r'`CANON_FREESTANDING`: (\d+) of (\d+) do', (can, n)),
        ('docs/verification.md', r'can use, (\d+) of (\d+)', (can, n)),
        ('docs/verification.md', r'The pins are (\d+) failures in (\d+) units', dark),
        ('docs/verification.md', r'push, all but (\d+)\. Each of the (\d+) is in a function', (rules, rules)),
        ('docs/frama-c.md', r'\*\*(\d+) goals unproved\*\* in the 28 units', (open_goals,)),
        ('docs/status.md', r"Frama-C's Eva, (\d+) programs", (programs,)),
        ('docs/architectures.md', r'Eva runs the (\d+) programs', (programs,)),
        ('docs/power-of-ten.md', r"The library's (\d+) headers define", (headers,)),
        ('docs/power-of-ten.md', r'for the (\d+) functions of the (\d+) headers',
         (str(len(lengths)), str(len([h for h in func if '/' in h])))),
        ('docs/power-of-ten.md', r'(\d+) have up to 10 statements, (\d+) from 11 to 20, (\d+) '
         r'from 21 to 40, (\d+) from 41 to 60, and (\d+) more than 60', tuple(bands)),
        ('docs/traceability.md', r'ctest registers (\d+) tests', (tests,)),
        ('docs/status.md', r'flags all (\d+) tests compile and run', (tests,)),
        ('tools/codeql/README.md', r'as the (\d+) tests compile it', (tests,)),
        *((page, of_tests, (tests,)) for page in (
            'README.md', 'docs/status.md', 'docs/architectures.md', 'tools/arc/README.md',
            'tools/renesas/README.md', 'tools/tricore/README.md')),
        ('docs/status.md', r'run, (\d+) of \d+ at Intel .*?; at Apple silicon, (\d+) of \d+ under CompCert 3\.18, pinned: (\d+) tests stop',
         (intel[1], apple[1], stop)),
        ('docs/architectures.md', r'at `aarch64-macos` under 3\.18, (\d+), held since VERIFY-149: (\d+) stop', (apple[1], stop)),
        ('docs/verification.md', r'at `aarch64-macos` under 3\.18, (\d+) of \d+, held since VERIFY-149, (\d+) tests stopping', (apple[1], stop)),
        ('docs/status.md', r'AArch64 also on an Arm processor .*?: there (\d+) of', (arm[1],)),
        ('docs/architectures.md', r'At AArch64 also natively since VERIFY-150, on an Arm processor: (\d+) of', (arm[1],)),
        ('docs/verification.md', r'at AArch64 on an Arm processor, (\d+) of', (arm[1],)),
        ('docs/status.md', r"CompCert's Armv7-R code \(since VERIFY-203\) \| run, (\d+) of", bare),
        ('docs/verification.md', r'pass the tests there, on six cores, (\d+) of', bare),
        ('docs/status.md', r"RISC-V 32, picolibc's headers \| build, (\d+) of", (pins['rv32-linux'][0][0],)),
        ('docs/verification.md', r'and (\d+) of \d+ compile at a sixth, RISC-V 32', (pins['rv32-linux'][0][0],)),
        ('docs/misra-campaign.md', r'\*\*Current count: (\d+)\*\*, and (\d+) as a 32-bit platform',
         (str(sum(int(p[2]) for p in misra if len(p) == 4 or p[4] == 'unix64')),
          str(sum(int(p[2]) for p in misra if len(p) == 4 or p[4] == 'unix32')))),
        ('docs/misra-campaign.md', r'plus \*\*(\d+) inline per-site suppressions\*\*',
         (str(sum(quiet.values())),)),
    ]
    out += [('docs/misra-campaign.md', r'\| ' + re.escape(rule) + r' \| (\d+) \|', (str(k),))
            for rule, k in quiet.items()]
    return out


def sentences(func, fam):
    for page, pattern, pin in facts(func, fam):
        found = re.findall(pattern, ' '.join(read(page).split()))
        if not found:
            problems.append(f'{page}: no sentence matches {pattern!r}')
        for got in found:
            got = got if isinstance(got, tuple) else (got,)
            same(page, '"' + pattern.replace(r'(\d+)', 'N').replace('\\', '') + '"', got, pin)


def main(argv):
    if len(argv) != 2 or argv[1] not in ('check', 'show'):
        print(__doc__)
        return 2
    os.chdir(ROOT)
    unit, fam, func = units(), families(), functions()
    count = {}
    for job, (_, header, which) in UNITS.items():
        count[job] = which if header is None else sum(1 for f, _ in func[header] if re.match(which, f))
    if argv[1] == 'show':
        for job, (p, n) in unit.items():
            print(f'{UNITS[job][0]:<20} {count[job]:>3} functions  {p} / {n}  ({percent(p, n)}, {n - p} left)')
        for name, (pin, fct) in fam.items():
            print(f'-CC {name:<16} {len(fct) if fct else "":>3}{" functions" if fct else " " * 10}  '
                  + (f'{pin[0]} / {pin[1]}  ({percent(*pin)}, {pin[1] - pin[0]} left)' if pin else 'measured'))
    else:
        verification(fam)
        printed_tables('docs/code-size.md', 'tools/size/size.py')
        printed_tables('docs/stack-use.md', 'tools/stack/stack.py')
        mcdc()
        checks_said(eva_open()[4])
        sentences(func, fam)
    for p in problems:
        print(f'::error title=documents check::{p}')
    print(f'documents check: {compared} figures of {len(unit)} units, {len(fam)} families and the other '
          f'pins against the pages: {len(problems)} difference(s)')
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
