#!/usr/bin/env python3
"""tools/machdeps/check_pins.py  (run from the repository root)

VERIFY-060, phase C. The pins of 11 · Proofs: machine models are
tools/machdeps/pins/<unit>.<class>.txt: for each core/ unit, and since
VERIFY-084 the order driver of compare.h's comparators (compare-order), and
each class of models (ilp32, ilp32s, ILP32 with a signed char, since
VERIFY-368, lp64, llp64), the proved line and the goals
left unproved. Since VERIFY-197 the 16-bit class too, ip16, of
10 · Machine models' proofs at MSP430X's small model: the units below
Tier 1, which refuses a size_t below 32 bits, core/'s and six of
semantics/ and data/. Since VERIFY-212 the Cortex-M4 class too, cortex_m4,
of its proofs at Cortex-M4 of the sixteen units of semantics/ and data/,
which 11 does not prove. Since VERIFY-433 saturating.h at all of these but the
Cortex-M4's own, which 11 has among its models, and the families of
7 · Proofs: -CC at the Cortex-M4, whose pins are
vmacros/vdrivers/cc_pins/cortex_m4/<family>.txt. This checks that the files are
there and read, as gate.py, the jobs' own gate, reads them,
and that each goal they leave unproved is one the unit's x86_64 job pins
too, as tools/record_coverage.py reads the proof workflows. Each x86_64 residual is
argued in docs/deviations.md (record coverage checks that), so a model's
residual is argued where the x86_64 one is, and no model adds a residual
that nothing argues.

But one: a goal a model leaves that its unit's x86_64 job proves is
allowed only as ARGUED lists it, with the record that argues it, which
must name it in backticks; an ARGUED goal the pin no longer leaves, or
that x86_64 pins too, is a problem, so that the list stays the pins'.
Among them are part 3 of the preservation of vec_int_extend_from_range's
loop invariant 5 at Cortex-M4, which Alt-Ergo alone proves at x86_64
(VERIFY-198 to VERIFY-201, argued in VERIFY-212); pool_init's division bound
at the two classes of 32-bit models, proved at x86_64 since VERIFY-385
(argued in VERIFY-010); and three parts of what
diag_push says of the frames it keeps, at MSP430's small model, which take
Alt-Ergo half a minute and more at x86_64 (VERIFY-385, argued in VERIFY-386);
and at Cortex-M4 four steps of algo/'s proofs, each that an element just copied
is the one it was copied from, and sixteen goals of the loop that fills a vector
of structs (VERIFY-433, argued in VERIFY-437).

Every unit is joined by name, to its x86_64 job frama-c-<unit>; the
stack's at Cortex-M4 to cc-vec's pin, whose names its x86_64 job pins.
frama-c-bits named a sample of six of its
twelve until VERIFY-061's phase C, and was joined here by prefix; it names
all twelve since. Exit status: the number of problems found.
"""
import importlib.util
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import families  # noqa: E402  (the rows of 7's matrix)
import gate  # noqa: E402  (how a pin file is read)

UNITS = ['checked', 'saturating', 'bits', 'compare', 'ptr', 'slice', 'memory', 'arena',
         'pool', 'region', 'lifetime', 'compare-order']
CLASSES = ['ilp32', 'ilp32s', 'lp64', 'llp64']
# The 16-bit class (VERIFY-197): the units below Tier 1.
UNITS16 = ['checked', 'saturating', 'bits', 'compare', 'slice', 'lifetime', 'compare-order',
           'error', 'option', 'result', 'borrow', 'diag', 'hashmap']
CLASS16 = 'ip16'
# The Cortex-M4 class (VERIFY-212): the sixteen units of semantics/ and
# data/, proved at Cortex-M4 by 10 · Machine models' wp-cortex-m4.
UNITS_M4 = ['error', 'option', 'result', 'borrow', 'diag', 'vec', 'deque',
            'bitset', 'priority-queue', 'range', 'vec-range', 'vec-fmt',
            'stringbuf', 'stack', 'array', 'hashmap']
CLASS_M4 = 'cortex_m4'
# The families of 7 at the same model (VERIFY-433): cc-<family>.
FAMILIES = ['cc-' + row['family'] for row in families.rows()]
PAIRS = ([(u, c) for u in UNITS for c in CLASSES] + [(u, CLASS16) for u in UNITS16]
         + [(u, CLASS_M4) for u in UNITS_M4 + FAMILIES])
# The x86_64 pins a unit is joined to, where they are not frama-c-<unit>'s.
X86_JOB = {('stack', CLASS_M4): 'cc-vec'}
# (unit, class, goal as pinned): the record that argues it, a goal the
# model leaves and the unit's x86_64 job proves.
ARGUED = {
    ('vec-range', CLASS_M4,
     'typed_cast_vec_int_extend_from_range_loop_invariant_5_preserved_part3'): 'VERIFY-212',
    ('vec-range', CLASS_M4,
     'typed_cast_vec_int_extend_from_range_loop_invariant_5_preserved_part4'): 'VERIFY-421',
    ('hashmap', CLASS_M4, 'typed_cast_hm_home_ensures_home'): 'VERIFY-421',
    ('hashmap', CLASS16, 'typed_cast_hm_home_ensures_home'): 'VERIFY-421',
    ('pool', 'ilp32', 'typed_cast_pool_init_ensures_part4'): 'VERIFY-010',
    ('pool', 'ilp32s', 'typed_cast_pool_init_ensures_part4'): 'VERIFY-010',
    ('diag', CLASS16,
     'typed_cast_diag_push_valid_diag_ensures_push_frames_preserved_part11'): 'VERIFY-386',
    ('diag', CLASS16,
     'typed_cast_diag_push_valid_diag_ensures_push_frames_preserved_part12'): 'VERIFY-386',
    ('diag', CLASS16,
     'typed_cast_diag_push_valid_diag_ensures_push_shift_semantics_part05'): 'VERIFY-386',
    ('cc-filter', CLASS_M4, 'typed_cast_algo_filter_assert_moved_part1'): 'VERIFY-437',
    ('cc-reverse', CLASS_M4, 'typed_cast_algo_reverse_assert_to_left'): 'VERIFY-437',
    ('cc-reverse', CLASS_M4, 'typed_cast_algo_reverse_assert_to_right'): 'VERIFY-437',
    ('cc-unique', CLASS_M4, 'typed_cast_algo_unique_assert_moved_part1'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_assert_rte_mem_access_4_part1'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_assert_rte_mem_access_4_part2'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_assigns_part3'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_assigns_part4'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_live_assigns_part3'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_live_assigns_part4'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_live_ensures_2_part3'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_live_ensures_2_part4'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_live_ensures_part3'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_live_ensures_part4'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_loop_assigns_part2'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_loop_assigns_part3'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_loop_assigns_part4'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_loop_assigns_part5'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_loop_invariant_2_preserved_part1'): 'VERIFY-437',
    ('cc-vec_struct', CLASS_M4, 'typed_cast_vec_Rec_fill_loop_invariant_2_preserved_part2'): 'VERIFY-437',
}
RECORDS = os.path.join(HERE, '..', '..', 'docs', 'deviations.md')


def pin_file(unit, cls):
    if unit.startswith('cc-'):
        return os.path.join(HERE, '..', '..', 'vmacros', 'vdrivers', 'cc_pins', cls, f'{unit[3:]}.txt')
    return os.path.join(HERE, 'pins', f'{unit}.{cls}.txt')


def record_text(rid):
    """The text of record RID in docs/deviations.md, from its heading to the
    next record's; '' if it has none."""
    with open(RECORDS, encoding='utf-8') as fh:
        text = fh.read()
    m = re.search(r'(?m)^## ' + re.escape(rid) + r':.*?(?=^## VERIFY-|\Z)', text, re.S)
    return m.group(0) if m else ''


def record_coverage():
    path = os.path.join(HERE, '..', 'record_coverage.py')
    spec = importlib.util.spec_from_file_location('record_coverage', path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main():
    rc = record_coverage()
    pins = rc.pinned_names()
    problems = 0
    argued_seen = 0
    for unit, cls in PAIRS:
        job = X86_JOB.get((unit, cls), unit if unit.startswith('cc-') else f'frama-c-{unit}')
        path = pin_file(unit, cls)
        if not os.path.exists(path):
            print(f'MISSING: {path}')
            problems += 1
            continue
        try:
            proved, total, names, slow, measured = gate.read_pin(path)
        except ValueError as err:
            print(f'UNREADABLE: {path}: {err}')
            problems += 1
            continue
        mine = {k for k, units in pins.items() if job in units}
        stray = [n for n in names if rc.norm(n) not in mine]
        argued = 0
        for n in stray:
            rid = ARGUED.get((unit, cls, n))
            if rid is None:
                print(f'NOT PINNED AT x86_64: {unit}.{cls}: {n} ({job} does not pin it)')
                problems += 1
            elif f'`{n}`' not in record_text(rid):
                print(f'NOT ARGUED: {unit}.{cls}: {n} ({rid} does not name it)')
                problems += 1
            else:
                print(f'ARGUED: {unit}.{cls}: {n} ({job} proves it; {rid} argues it)')
                argued += 1
        argued_seen += argued
        for (u, c, n), rid in ARGUED.items():
            if (u, c) == (unit, cls) and n not in stray:
                print(f'STALE ARGUMENT: {unit}.{cls}: {n} ({rid}): '
                      + ('pinned by ' + job if n in names else 'not left by the pin'))
                problems += 1
        print(f'{unit}.{cls}: proved {proved} / {total}, {len(names)} unproved, '
              f'{len(names) - len(stray)} of them pinned by {job}'
              + (f', {argued} argued' if argued else '') + (f', {len(slow)} slow' if slow else '')
              + (f', measured by {measured}, not held' if measured else ''))
    print(f'check_pins.py: {len(PAIRS)} files, {argued_seen} goal(s) argued, '
          f'{problems} problem(s)')
    return problems


if __name__ == '__main__':
    sys.exit(min(main(), 125))
