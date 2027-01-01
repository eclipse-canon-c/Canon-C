#!/usr/bin/env python3
"""
eva.py -- Eva, Frama-C's abstract interpreter, on small programs that use
Canon-C (VERIFY-066).

WP proves each function against its contract: given its preconditions, its
body has no runtime error and ensures its postconditions. Whether a program
that calls the library meets those preconditions is the program's question,
and WP does not answer it for a program it is not run on. Eva does: from
main, it computes the values the program can take, and reports each place
where a runtime error may happen (an alarm) and each call whose precondition
may not hold. A precondition Eva finds invalid is one the call breaks on every
path Eva considered; unknown means Eva could not decide.

tools/eva/programs/ holds one program per verified unit (the units of
tools/agreement/agreement.py). Each includes its unit's file, which it is
compiled with the unit's own flags, as the unit's proof job compiles it, and
calls the unit's functions as a user would: with values the contracts allow,
and with the values the functions are written to refuse. It checks what each
call returns (CHECK) and marks its end (END, eva_program.h).

    eva.py list
        The JSON list of the programs, for the workflow's matrix.

    eva.py native [PROGRAM...]
        Compiles each program with the C compiler (CC, default gcc: -std=c11
        -Wall -Wextra -Werror, AddressSanitizer and UndefinedBehaviorSanitizer)
        and runs it. Each must compile and return 0.

    eva.py run MODEL [PROGRAM...]
        Eva on each program at the machine model MODEL (MODELS: the ten the
        machine-model proofs use), into eva_out/MODEL/: Eva's output (.log),
        the property statuses (.csv, Frama-C's Report plugin), the same
        statuses as SARIF (.sarif, Frama-C's MdR plug-in, when the Frama-C
        has it: 29 does, 25 does not; tools/eva/mdr.py reads them,
        VERIFY-082) and a summary (.json). EVA_SECONDS limits each run
        (default 1200). EVA_FRAMAC_ARGS adds options (Frama-C 25 needs
        -c11, which 29 does not). Each program's result is compared with
        its pin, its block in tools/eva/pins/MODEL.txt: its line without
        the time, then each property Eva leaves open (VERIFY-066 run 2).
        The line says "as pinned", "not as pinned" (with the difference)
        or "no pin".

    eva.py report [DIR]
        Reads the summaries under DIR (default eva_out) and writes the
        notices: one line per program and model, and the totals, with how
        many programs are as pinned.

    eva.py pin DIR [NOTE]
        Writes tools/eva/pins/MODEL.txt for each model whose summaries are
        under DIR, every program's block as this run gives it; NOTE goes into
        each file's header. A pin changes only with a record that says why.

    eva.py check
        For 8 · Records: every unit of agreement.py and OWN_UNITS has a
        program here and every program a unit; each program includes its unit's file,
        or the instance of its own that OWN_INSTANCES names; the
        models are proofs-machdeps.yml's but LEON3 and TriCore, and x86_64, and eva.yml's matrix
        lists them; each model has a pin file, with a block for every
        program and no other.

Enforced since VERIFY-066's run 3 (ENFORCE): a program that does not reach
its end, or is not as pinned, makes its run fail.
"""
import csv
import difflib
import glob
import json
import os
import re
import shlex
import subprocess
import sys
import time

ENFORCE = True    # VERIFY-066 run 3: report-only before it

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
PINS_DIR = os.path.join(HERE, 'pins')
PROGRAMS_DIR = os.path.join(HERE, 'programs')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'agreement'))
sys.dont_write_bytecode = True
import agreement  # noqa: E402  (the units, their files and their flags)

# Each program and the unit whose file and flags it uses.
PROGRAMS = {
    'checked': 'frama-c-checked',
    'bits': 'frama-c-bits',
    'compare': 'frama-c-compare',
    'compare_order': 'frama-c-compare-order',
    'ptr': 'frama-c-ptr',
    'slice': 'frama-c-slice',
    'memory': 'frama-c-memory',
    'arena': 'frama-c-arena',
    'pool': 'frama-c-pool',
    'region': 'frama-c-region',
    'lifetime': 'frama-c-lifetime',
    'error': 'frama-c-error',
    'option': 'frama-c-option',
    'result': 'frama-c-result',
    'borrow': 'frama-c-borrow',
    'diag': 'frama-c-diag',
    'vec': 'frama-c-vec',
    'deque': 'frama-c-deque',
    'bitset': 'frama-c-bitset',
    'priority_queue': 'frama-c-priority-queue',
    'range': 'frama-c-range',
    'vec_range': 'frama-c-vec-range',
    'vec_fmt': 'frama-c-vec-fmt',
    'stringbuf': 'frama-c-stringbuf',
    'stack': 'frama-c-stack',
    'array': 'frama-c-array',
    'hashmap': 'frama-c-hashmap',
    'saturating': 'frama-c-saturating',
    'algo': 'algo',
    'util': 'util',
}

# The units that no job of 13 · Prover agreement runs, so that agreement.py
# does not hold them: a file the program includes, a model Eva does not
# read, and the flags. algo/'s contracts are proved in 7 · Proofs: -CC, whose
# driver says what its callbacks are; the program brings its own (VERIFY-372).
# util/'s are proved there too, a family a header; one program uses them
# (VERIFY-391).
OWN_UNITS = {
    'algo': ('algo/any_all/any_all.h', None, agreement.CORE),
    'util': ('util/str/str_split.h', None, agreement.DATA),
}

# A program that does not include its unit's file, a driver that leaves a function
# without a body, for any that keeps its contract: the hash map's two of the key
# (VERIFY-414), of which the program makes its own; and the priority queue's
# comparator (VERIFY-427), in whose place the program has compare.h's. A program
# must run them.
OWN_INSTANCES = {'hashmap': 'hashmap_instance.h', 'priority_queue': 'data/priority_queue.h'}

# The machine models: x86_64, Frama-C's default, at which the proof jobs
# prove every unit, and the nine at which proofs-machdeps.yml proves core/ (it also does so at
# LEON3 and TriCore, class ilp32s, since VERIFY-368; Eva does not run there).
MODELS = {
    'x86_64': ['-machdep', 'x86_64'],
    'cortex_m4': ['-machdep', 'tools/machdeps/machdep_cortex_m4.yaml', '-enums', 'gcc-short-enums'],
    'rv32_ilp32': ['-machdep', 'tools/machdeps/machdep_rv32_ilp32.yaml'],
    'rv64_lp64': ['-machdep', 'tools/machdeps/machdep_rv64_lp64.yaml'],
    'arm_linux_gnueabihf': ['-machdep', 'tools/machdeps/machdep_arm_linux_gnueabihf.yaml'],
    'rv64_linux_gnu': ['-machdep', 'tools/machdeps/machdep_rv64_linux_gnu.yaml'],
    'aarch64_linux_gnu': ['-machdep', 'tools/machdeps/machdep_aarch64_linux_gnu.yaml'],
    'ppc32_linux_gnu': ['-machdep', 'tools/machdeps/machdep_ppc32_linux_gnu.yaml'],
    'ppc_32': ['-machdep', 'ppc_32'],
    'msvc_x86_64': ['-machdep', 'msvc_x86_64'],
}

# Eva's options for every program. -eva-precision sets how many states Eva
# keeps apart and how far it unrolls loops; -eva-split-return full keeps the
# states a function returns apart by its return value, so that a program's
# test of a result separates what the function did on each path.
COMMON = ['-eva', '-eva-precision', '3', '-eva-split-return', 'full']

# ptr_align_padding computes an address modulo the alignment, which Eva
# cannot follow: it does not know where an object lies in memory. A program
# that includes ptr.h is analysed with the function's contract, which WP
# proves (\result < align), in place of its body.
USE_SPEC = {'core/primitives/ptr.h': ['-eva-use-spec', 'ptr_align_padding']}

# compare.c sorts a NaN, which the float comparators order last, and
# compare_order.c compares NaNs and infinities: Eva is told that they are
# values here, not errors (-warn-special-float none).
OPTIONS = {'compare': ['-warn-special-float', 'none'],
           'compare_order': ['-warn-special-float', 'none'],
           # parse_f64 gives a number too large for an f64 as infinity, and so parse_f32.
           'util': ['-warn-special-float', 'none']}

# The property kinds of contracts and annotations in Frama-C's Report: every
# other kind is an alarm, a runtime error Eva could not exclude.
CONTRACT_KINDS = ('precondition', 'postcondition', 'assigns clause', 'from clause',
                  'loop invariant', 'loop assigns', 'loop variant', 'assertion', 'check',
                  'behavior', 'complete behaviors', 'disjoint behaviors', 'terminates',
                  'exits', 'breaks', 'continues', 'returns', 'requires', 'ensures',
                  'reachability', 'code annotation', 'axiom', 'lemma', 'instance',
                  'decreases', 'allocates', 'frees', 'extended')
# The statuses Eva leaves open: 'Unknown', 'Invalid', 'Invalid or
# unreachable', and their '(under hypotheses)' forms.
OPEN = ('Unknown', 'Invalid')

# How much of Frama-C's output a run that does not finish prints.
TAIL = 80

# MdR writes the statuses of the same run as SARIF, in the step that writes
# Report's table (VERIFY-082). -mdr-no-print-libc: none of Frama-C's libc's
# own properties.
MDR = ['-mdr-gen', 'sarif', '-mdr-no-print-libc', '-mdr-out']
_HAS_MDR = []


def has_mdr():
    """Whether this Frama-C has MdR: its help option exits 0, an unknown
    option 1."""
    if not _HAS_MDR:
        p = subprocess.run(['frama-c', '-mdr-h'], capture_output=True, text=True)
        _HAS_MDR.append(p.returncode == 0)
    return _HAS_MDR[0]


def unit_of(program):
    unit = PROGRAMS[program]
    return OWN_UNITS.get(unit) or agreement.UNITS[unit]


def cpp_of(program, native=False):
    cpp = unit_of(program)[2]
    if native:
        cpp = ' '.join(w for w in shlex.split(cpp) if w != '-CC')
    return cpp + ' -I tools/eva/programs'


def source(program):
    return os.path.join('tools', 'eva', 'programs', program + '.c')


def includes(program):
    """The repository files the program includes, with Frama-C's macros."""
    cmd = (['gcc', '-x', 'c', '-std=c11', '-M', '-MG', '-D__FRAMAC__', '-D__FC_MACHDEP_X86_64']
           + shlex.split(cpp_of(program, native=True)) + [source(program)])
    out = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT).stdout
    files = set()
    for w in out.replace('\\\n', ' ').split()[1:]:
        p = os.path.normpath(w)
        if not os.path.isabs(p) and os.path.exists(os.path.join(ROOT, p)):
            files.add(p)
    return files


def eva_command(program, model, csv_path, sarif_path=None):
    """Frama-C's command for PROGRAM at MODEL: Eva, then Report's table to
    CSV_PATH and, given SARIF_PATH and a Frama-C with MdR, MdR's SARIF."""
    extra = []
    inc = includes(program)
    for f, opts in USE_SPEC.items():
        if f in inc:
            extra += opts
    extra += OPTIONS.get(program, [])
    extra += shlex.split(os.environ.get('EVA_FRAMAC_ARGS', ''))
    mdr = MDR + [sarif_path] if sarif_path and has_mdr() else []
    return (['frama-c'] + COMMON + MODELS[model] + extra
            + [f'-cpp-extra-args={cpp_of(program)}', source(program),
               '-then', '-report-csv', csv_path] + mdr)


def stopped_by(text):
    """Frama-C's own word for what stopped it: its last internal error (VERIFY-393)."""
    found = re.findall(r'^.*?(Unexpected error \(.*\))\.?\s*$', text, re.M)
    return found[-1] if found else None


def parse_log(text):
    """Eva's summary, and the lines the programs' markers print."""
    s = {}
    m = re.search(r'(\d+) functions? analyzed \(out of (\d+)\)', text)
    s['functions'] = [int(m.group(1)), int(m.group(2))] if m else None
    m = re.search(r'(\d+|No) alarms? generated by the analysis', text)
    s['alarms'] = (0 if m.group(1) == 'No' else int(m.group(1))) if m else None
    for kind in ('Assertions', 'Preconditions'):
        m = re.search(kind + r'\s+(\d+) valid\s+(\d+) unknown\s+(\d+) invalid', text)
        s[kind.lower()] = [int(x) for x in m.groups()] if m else None
    m = re.search(r'by the Eva analyzer:\s+(\d+) errors?\s+(\d+) warnings?', text)
    s['eva_messages'] = [int(x) for x in m.groups()] if m else None
    m = re.search(r'by the Frama-C kernel:\s+(\d+) errors?\s+(\d+) warnings?', text)
    s['kernel_messages'] = [int(x) for x in m.groups()] if m else None
    ends = re.findall(r'Frama_C_show_each_reached_end:\s*(.+)', text)
    values = set()
    for e in ends:
        e = e.strip()
        m = re.fullmatch(r'\{([^}]*)\}', e)
        if m:
            values |= {int(x) for x in m.group(1).replace(' ', '').split(';') if x}
        else:
            values.add(e)          # an interval: Eva printed a range
    s['reached_end'] = bool(ends)
    s['fails_at_end'] = sorted(values, key=str)
    s['unconfirmed_checks'] = sorted({int(x) for x in
                                      re.findall(r'Frama_C_show_each_check_failed:\s*\{(\d+)\}', text)})
    s['aborted'] = bool(re.search(r'User Error|Frama-C aborted|Plug-in \w+ aborted', text))
    return s


def parse_csv(path):
    """The properties Eva left open: alarms and preconditions at calls."""
    rows = []
    if not os.path.exists(path):
        return None
    with open(path, newline='', errors='replace') as f:
        for r in csv.DictReader(f, delimiter='\t'):
            rows.append(r)
    open_rows = []
    for r in rows:
        status = (r.get('status') or '').strip()
        kind = (r.get('property kind') or '').strip()
        fn = (r.get('function') or '').strip()
        if not status.startswith(OPEN) or fn.startswith('Frama_C_'):
            continue
        where = os.path.join(r.get('directory') or '', r.get('file') or '')
        item = {'file': os.path.normpath(where), 'line': int(r.get('line') or 0),
                'function': fn, 'kind': kind, 'status': status,
                'property': ' '.join((r.get('property') or '').split())}
        if kind.startswith('precondition of'):
            item['class'] = 'call'
        elif kind.split(' ')[0] in ('precondition', 'postcondition', 'assigns', 'from', 'loop',
                                    'assertion', 'check', 'behavior', 'complete', 'disjoint'):
            item['class'] = 'contract'
        elif kind in CONTRACT_KINDS:
            item['class'] = 'contract'
        else:
            item['class'] = 'alarm'
        open_rows.append(item)
    return open_rows


def summarize(program, model, log_text, rows, seconds, code):
    s = parse_log(log_text)
    s.update({'program': program, 'model': model, 'seconds': round(seconds, 1), 'exit': code,
              'error': stopped_by(log_text) if code != 0 else None})
    if rows is None:
        s['csv'] = False
        rows = []
    else:
        s['csv'] = True
    in_program = lambda r: r['file'].startswith('tools/eva/programs')
    s['alarm_list'] = [r for r in rows if r['class'] == 'alarm']
    s['program_calls'] = [r for r in rows if r['class'] == 'call' and in_program(r)]
    s['library_calls'] = [r for r in rows if r['class'] == 'call' and not in_program(r)]
    s['library_contracts'] = len([r for r in rows if r['class'] == 'contract'])
    return s


def line(s):
    """One line for a program at a model."""
    if s.get('aborted') or s.get('functions') is None:
        return (f"{s['program']} @ {s['model']}: Eva did not finish (exit {s['exit']}, {s['seconds']} s)"
                + (f": {s['error']}" if s.get('error') else ''))
    inv = [r for r in s['program_calls'] if r['status'].startswith('Invalid')]
    unk = [r for r in s['program_calls'] if r['status'].startswith('Unknown')]
    linv = [r for r in s['library_calls'] if r['status'].startswith('Invalid')]
    lunk = [r for r in s['library_calls'] if r['status'].startswith('Unknown')]
    end = ('end reached, fails ' + ('{' + '; '.join(str(v) for v in s['fails_at_end']) + '}')
           if s['reached_end'] else 'END NOT REACHED')
    parts = [end,
             f"alarms {s['alarms']}",
             f"program calls: {len(inv)} invalid, {len(unk)} unknown",
             f"library calls: {len(linv)} invalid, {len(lunk)} unknown"]
    if s['unconfirmed_checks']:
        parts.append('checks not confirmed at lines ' + ','.join(str(x) for x in s['unconfirmed_checks']))
    if s.get('preconditions'):
        # Eva's own count of every precondition it evaluated, at every call:
        # valid / unknown / invalid.
        parts.append('preconditions ' + '/'.join(str(x) for x in s['preconditions']))
    parts.append(f"functions {s['functions'][0]}/{s['functions'][1]}")
    parts.append(f"{s['seconds']} s")
    return f"{s['program']} @ {s['model']}: " + '; '.join(parts)


def details(s):
    """The open properties, one per line, for the log."""
    out = []
    for key, title in (('alarm_list', 'alarm'), ('program_calls', 'call'), ('library_calls', 'library call')):
        for r in s.get(key, []):
            out.append(f"  {title}: {r['status']}: {r['file']}:{r['line']} {r['function']}: "
                       f"{r['kind']}: {r['property'][:300]}")
    return out


def untimed(text):
    """A program's line without its time, as its pin keeps it."""
    text = re.sub(r'; [\d.]+ s$', '', text)
    return re.sub(r', [\d.]+ s\)$', ')', text)


def pin_block(s):
    """A program's result at a model as its pin keeps it: its line, without
    the time, then each property Eva leaves open (VERIFY-066 run 2)."""
    return [untimed(line(s))] + details(s)


def pin_path(model):
    return os.path.join(PINS_DIR, model + '.txt')


def read_pins(model):
    """The pinned blocks at MODEL, by program; None without a pin file."""
    path = pin_path(model)
    if not os.path.exists(path):
        return None
    pins, cur = {}, None
    with open(path) as f:
        for raw in f:
            text = raw.rstrip('\n')
            if not text or text.startswith('#'):
                continue
            m = re.match(r'^(\w+) @ \w+: ', text)
            if m:
                cur = m.group(1)
                pins[cur] = [text]
            elif cur is not None and text.startswith('  '):
                pins[cur].append(text)
            else:
                raise SystemExit(f'{os.path.relpath(path, ROOT)}: cannot read: {text}')
    return pins


# A program that a model measures and does not hold yet has this line for its
# block, "PROGRAM @ MODEL: measured VERIFY-NNN" (VERIFY-391).
MEASURED = re.compile(r'\w+ @ \w+: measured (VERIFY-\d+)')


def bare(text):
    """An open property's line without its parentheses: Frama-C 25, which
    measures a pin before a push, and CI's 29 need not put the same ones around
    the parts of a formula (VERIFY-422)."""
    return re.sub('[()]', '', text) if text.startswith('  ') else text


def compare_pin(s, pins):
    """'as pinned', 'not as pinned', 'no pin' or 'measured, not held', and the
    difference."""
    if pins is None or s['program'] not in pins:
        return 'no pin', []
    want, got = pins[s['program']], pin_block(s)
    m = MEASURED.fullmatch(want[0])
    if m:
        return f'measured, not held ({m.group(1)})', []
    if [bare(x) for x in want] == [bare(x) for x in got]:
        return 'as pinned', []
    return 'not as pinned', list(difflib.unified_diff(want, got, 'pinned', 'this run',
                                                       lineterm='', n=0))


def write_pin(model, blocks, note):
    """tools/eva/pins/MODEL.txt, from each program's block."""
    os.makedirs(PINS_DIR, exist_ok=True)
    with open(pin_path(model), 'w') as f:
        f.write(f'# What 14 · Eva gives at {model}: for each program, its line without the\n'
                '# time, then each property Eva leaves open, as tools/eva/eva.py prints\n'
                '# them. eva.py run compares each program with its block (VERIFY-066\n'
                '# run 2); tools/eva/README.md, "Pins", says why each open property holds.\n')
        for n in note.split('\n') if note else []:
            f.write(f'# {n}\n')
        for block in blocks:
            f.write('\n' + '\n'.join(block) + '\n')


def last_call(cmd, limit):
    """The last call Eva entered, from a run with -eva-show-progress."""
    i = cmd.index('-then') if '-then' in cmd else len(cmd)
    again = cmd[:1] + ['-eva-show-progress'] + cmd[1:i]
    try:
        p = subprocess.run(again, cwd=ROOT, env=dict(os.environ, PWD=ROOT, OCAMLRUNPARAM='b'),
                           capture_output=True, text=True, errors='replace', timeout=limit)
        out = p.stdout + p.stderr
    except subprocess.TimeoutExpired:
        return None
    calls = re.findall(r'computing for function (.+?)\.\s*\n\s*Called from ([^\n]+?)\.\s*\n', out)
    if not calls:
        return None
    callee, site = calls[-1]
    return f'{callee}, called from {site}'


def run(model, programs):
    out_dir = os.path.join('eva_out', model)
    os.makedirs(out_dir, exist_ok=True)
    limit = float(os.environ.get('EVA_SECONDS') or 1200)
    pins = read_pins(model)
    results = []
    for program in programs:
        stem = os.path.join(out_dir, program)
        csv_path = os.path.abspath(stem + '.csv')
        sarif_path = os.path.abspath(stem + '.sarif')
        for old in (csv_path, sarif_path):
            if os.path.exists(old):
                os.remove(old)
        cmd = eva_command(program, model, csv_path, sarif_path)
        print('Running:', ' '.join(shlex.quote(c) for c in cmd), flush=True)
        start = time.time()
        try:
            # Frama-C reads the directory from PWD, which cwd= does not set.
            # OCAMLRUNPARAM=b: an internal error prints OCaml's backtrace.
            p = subprocess.run(cmd, cwd=ROOT, env=dict(os.environ, PWD=ROOT, OCAMLRUNPARAM='b'),
                               capture_output=True,
                               text=True, errors='replace', timeout=limit)
            text, code = p.stdout + p.stderr, p.returncode
        except subprocess.TimeoutExpired as e:
            text = (e.stdout or '') if isinstance(e.stdout, str) else ''
            text += f'\n[eva.py] stopped after {limit:.0f} s\n'
            code = None
        seconds = time.time() - start
        with open(stem + '.log', 'w') as f:
            f.write(text)
        s = summarize(program, model, text, parse_csv(csv_path), seconds, code)
        s['pin'], difference = compare_pin(s, pins)
        with open(stem + '.json', 'w') as f:
            json.dump(s, f, indent=1)
        print(f"{line(s)}; {s['pin']}", flush=True)
        if s.get('aborted') or s.get('functions') is None:
            # A run that did not finish: the end of Frama-C's own output,
            # which says why (VERIFY-066 run 1: exit 125 on three programs).
            print(f'  -- the last {TAIL} lines of Frama-C\'s output:')
            for l in text.rstrip().split('\n')[-TAIL:]:
                print('  | ' + l)
            # And where: the same run again with Eva's progress messages,
            # whose last "computing for function" names the call being
            # analysed when it stopped (VERIFY-066 run 1b).
            where = last_call(cmd, limit)
            print('  -- the call Eva was analysing when it stopped: ' + (where or 'not found'))
        for d in details(s):
            print(d)
        for d in difference:
            print('  pin | ' + d)
        results.append(s)
    write_notices([f"{line(s)}; {s['pin']}" for s in results], f'eva {model}')
    held = [s for s in results if not s['pin'].startswith('measured')]
    bad = [s for s in held if s.get('aborted') or s.get('functions') is None
           or not s['reached_end'] or s['exit'] != 0]
    off = [s['program'] for s in held if s['pin'] != 'as pinned']
    print(f'pins: {len(held) - len(off)} of {len(held)} programs as pinned at {model}'
          + (f'; not: {", ".join(off)}' if off else '')
          + (f'; {len(results) - len(held)} measured' if len(held) != len(results) else ''))
    return 1 if (ENFORCE and (bad or off)) else 0


def write_notices(lines, title):
    """Ten notices to a file: GitHub keeps ten notices of a step."""
    for old in glob.glob('notices_*.txt'):
        os.remove(old)
    for i in range(0, len(lines), 10):
        with open(f'notices_{i // 10 + 1}.txt', 'w') as f:
            for l in lines[i:i + 10]:
                f.write(f'::notice title={title}::{l}\n')


def native(programs):
    cc = os.environ.get('CC', 'gcc')
    flags = ['-std=c11', '-Wall', '-Wextra', '-Werror', '-g',
             '-fsanitize=address,undefined', '-fno-sanitize-recover=all']
    os.makedirs('eva_native', exist_ok=True)
    failed = []
    lines = []
    for program in programs:
        exe = os.path.abspath(os.path.join('eva_native', program))
        cmd = [cc] + flags + shlex.split(cpp_of(program, native=True)) + [source(program), '-o', exe]
        print('Running:', ' '.join(cmd), flush=True)
        c = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
        if c.returncode != 0:
            print(c.stdout + c.stderr)
            failed.append(program)
            lines.append(f'{program}: does not compile with {cc}')
            continue
        r = subprocess.run([exe], cwd=ROOT, capture_output=True, text=True)
        print(r.stdout[-2000:] + r.stderr[-4000:])
        if r.returncode != 0:
            failed.append(program)
        lines.append(f'{program}: returns {r.returncode} ({cc}, ASan and UBSan)')
    summary = (f'{len(programs) - len(failed)} of {len(programs)} programs compile with {cc} '
               f'and return 0 under ASan and UBSan' + (f'; not: {", ".join(failed)}' if failed else ''))
    print(summary)
    with open('notices_1.txt', 'w') as f:
        f.write(f'::notice title=native {cc}::{summary}\n')
    return 1 if (ENFORCE and failed) else 0


def report(where):
    found = sorted(glob.glob(os.path.join(where, '**', '*.json'), recursive=True))
    results = []
    for p in found:
        with open(p) as f:
            s = json.load(f)
        if isinstance(s, dict) and 'program' in s:
            results.append(s)
    by_model = {}
    for s in results:
        by_model.setdefault(s['model'], []).append(s)
    lines = []
    for model in MODELS:
        ss = by_model.get(model, [])
        if not ss:
            lines.append(f'{model}: no results')
            continue
        reached = sum(1 for s in ss if s.get('reached_end'))
        zero = sum(1 for s in ss if s.get('reached_end') and s.get('fails_at_end') == [0])
        alarms = sum(s.get('alarms') or 0 for s in ss)
        inv = sum(1 for s in ss for r in s.get('program_calls', []) if r['status'].startswith('Invalid'))
        unk = sum(1 for s in ss for r in s.get('program_calls', []) if r['status'].startswith('Unknown'))
        linv = sum(1 for s in ss for r in s.get('library_calls', []) if r['status'].startswith('Invalid'))
        lunk = sum(1 for s in ss for r in s.get('library_calls', []) if r['status'].startswith('Unknown'))
        unfinished = [s['program'] for s in ss if s.get('aborted') or s.get('functions') is None]
        pinned = sum(1 for s in ss if s.get('pin') == 'as pinned')
        lines.append(f'{model}: {len(ss)} programs; {reached} reach their end, {zero} with every '
                     f'check confirmed; alarms {alarms}; program calls {inv} invalid, {unk} unknown; '
                     f'library calls {linv} invalid, {lunk} unknown; {pinned} as pinned'
                     + (f'; Eva did not finish: {", ".join(unfinished)}' if unfinished else ''))
    # The functions the programs reach, over every model: Eva's own count.
    print('\n'.join(lines))
    with open('notices_1.txt', 'w') as f:
        for l in lines:
            f.write(f'::notice title=eva total::{l}\n')
    with open('eva_summary.tsv', 'w') as f:
        f.write('program\tmodel\treached_end\tfails_at_end\talarms\tprogram_invalid\tprogram_unknown'
                '\tlibrary_invalid\tlibrary_unknown\tfunctions\tseconds\n')
        for s in sorted(results, key=lambda s: (s['program'], s['model'])):
            pc = s.get('program_calls', [])
            lc = s.get('library_calls', [])
            f.write('\t'.join(str(x) for x in (
                s['program'], s['model'], s.get('reached_end'), s.get('fails_at_end'), s.get('alarms'),
                sum(1 for r in pc if r['status'].startswith('Invalid')),
                sum(1 for r in pc if r['status'].startswith('Unknown')),
                sum(1 for r in lc if r['status'].startswith('Invalid')),
                sum(1 for r in lc if r['status'].startswith('Unknown')),
                s.get('functions'), s.get('seconds'))) + '\n')
    return 0


def check():
    problems = []
    units = set(agreement.UNITS) | set(OWN_UNITS)
    have = set(PROGRAMS.values())
    for u in sorted(units - have):
        problems.append(f'unit {u} has no program')
    for u in sorted(have - units):
        problems.append(f'program unit {u} is not a unit of agreement.py')
    files = {os.path.splitext(os.path.basename(p))[0] for p in glob.glob(os.path.join(PROGRAMS_DIR, '*.c'))}
    for p in sorted(files - set(PROGRAMS)):
        problems.append(f'tools/eva/programs/{p}.c is not in PROGRAMS')
    for p in sorted(set(PROGRAMS) - files):
        problems.append(f'program {p} has no tools/eva/programs/{p}.c')
    for p in sorted(set(PROGRAMS) & files):
        path = OWN_INSTANCES.get(p) or unit_of(p)[0]
        with open(os.path.join(ROOT, source(p))) as f:
            text = f.read()
        if f'#include "{path}"' not in text:
            problems.append(f'{source(p)} does not include its unit\'s file {path}')
    wf = os.path.join(ROOT, '.github', 'workflows', 'proofs-machdeps.yml')
    with open(wf) as f:
        text = f.read()
    theirs = {}
    for m in re.finditer(r'-\s*\{\s*name:\s*(\w+),\s*class:\s*(\w+),\s*args:\s*"([^"]*)"\s*\}', text):
        if m.group(2) != 'ilp32s':  # LEON3 and TriCore: the proofs' alone
            theirs[m.group(1)] = m.group(3).split()
    mine = {k: v for k, v in MODELS.items() if k != 'x86_64'}
    if theirs != mine:
        problems.append(f'the models differ from proofs-machdeps.yml\'s: {sorted(theirs)} / {sorted(mine)}')
    with open(os.path.join(ROOT, '.github', 'workflows', 'eva.yml')) as f:
        text = f.read()
    m = re.search(r'model:\s*\[([^\]]*)\]', text)
    listed = [x.strip() for x in m.group(1).split(',')] if m else []
    if listed != list(MODELS):
        problems.append(f'eva.yml\'s matrix is not MODELS: {listed} / {list(MODELS)}')
    for model in MODELS:
        pins = read_pins(model)
        where = os.path.relpath(pin_path(model), ROOT)
        if pins is None:
            problems.append(f'{where} is missing')
            continue
        for p in sorted(set(PROGRAMS) - set(pins)):
            problems.append(f'{where} has no block for {p}')
        for p in sorted(set(pins) - set(PROGRAMS)):
            problems.append(f'{where} has a block for {p}, which is not a program')
        for p, block in sorted(pins.items()):
            if not block[0].startswith(f'{p} @ {model}: '):
                problems.append(f'{where}: the block of {p} is not for {model}')
    for path in sorted(glob.glob(os.path.join(PINS_DIR, '*'))):
        if os.path.splitext(os.path.basename(path))[0] not in MODELS:
            problems.append(f'{os.path.relpath(path, ROOT)} is not a model\'s pin file')
    for p in problems:
        print('::error title=eva check::' + p)
    print(f'eva check: {len(PROGRAMS)} programs, {len(MODELS)} models, {len(problems)} problem(s)')
    return 1 if problems else 0


def pin(where, note):
    """Writes each model's pin file from the summaries under WHERE."""
    by_model = {}
    for path in sorted(glob.glob(os.path.join(where, '**', '*.json'), recursive=True)):
        with open(path) as f:
            s = json.load(f)
        if isinstance(s, dict) and 'program' in s:
            by_model.setdefault(s['model'], {})[s['program']] = s
    if not by_model:
        print(f'eva.py pin: no summaries under {where}')
        return 1
    for model, ss in sorted(by_model.items()):
        missing = [p for p in PROGRAMS if p not in ss]
        if model not in MODELS or missing:
            print(f'eva.py pin: {model}: ' + (f'no summary for {", ".join(missing)}'
                                               if missing else 'not a model'))
            return 1
    for model, ss in sorted(by_model.items()):
        write_pin(model, [pin_block(ss[p]) for p in PROGRAMS], note)
        print(f'eva.py pin: wrote {os.path.relpath(pin_path(model), ROOT)}')
    return 0


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    cmd, args = argv[1], argv[2:]
    if cmd == 'list':
        print(json.dumps(list(PROGRAMS)))
        return 0
    if cmd == 'native':
        return native(args or list(PROGRAMS))
    if cmd == 'run':
        if not args or args[0] not in MODELS:
            print('eva.py run MODEL [PROGRAM...]; models:', ' '.join(MODELS))
            return 2
        return run(args[0], args[1:] or list(PROGRAMS))
    if cmd == 'report':
        return report(args[0] if args else 'eva_out')
    if cmd == 'pin' and len(args) in (1, 2):
        return pin(args[0], args[1] if len(args) == 2 else '')
    if cmd == 'check':
        return check()
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv))
