#!/usr/bin/env python3
"""tools/coq/exact.py OUTDIR  (run from the repository's root)

VERIFY-446, measured: which bit the searches of bits.h and of the bitset find, and
how many are set.

bits.h says of its four searches, and of its count, how large a result can be, and
no more, and data/bitset.h's functions say no more for that.
tools/probes/change/bitset-exact.diff has contracts that say which bit it is, and
that none lies before it, or behind; and that a count is the number of bits that
are set. The three provers find all of it but these, which are for Coq: the steps
of the two searches, each of which halves the width where the bit is looked for;
that no bit of a bitset's last word is set from the capacity on; that bits.h's
count, which adds the bits of 64 in pairs, and the pairs in pairs, is their number,
and 64 at most; and three inductions of the bitset's: over a word, over what lies above the
capacity, and over a set in which every bit is set.

This makes the change in a copy, asks WP which goals the provers leave at x86_64
and at the Cortex-M4, and gives Coq a proof for each by its name (PROOFS), of the
pieces in tools/coq/proofs/: what a number is under a mask; a step of either
search; the goal of a step, and of the last one; the bitset's padding; a number as
the list of its digits; a bit more of a set. Each begins with what the scripts of
bits.h derive first. It prints what WP gave, and whether
Coq takes the script, and exits with 0: nothing depends on it until the contracts
are in the headers.
"""
import os
import re
import shutil
import subprocess
import sys

sys.dont_write_bytecode = True
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'coq'))
import masks  # noqa: E402  (how a script is made, and given to Coq)

DIFF = os.path.join('tools', 'probes', 'change', 'bitset-exact.diff')
COPIED = ('core', 'semantics', 'data', 'algo', 'util', 'vmacros', 'tools/machdeps')
MODELS = (('x86_64', []),
          ('cortex_m4', ['-machdep', os.path.join('tools', 'machdeps', 'machdep_cortex_m4.yaml'), '-enums', 'gcc-short-enums']))
RUNS = (('core/primitives/bits.h', 'bits_ctz,bits_clz,bits_ffs,bits_fls,bits_popcount'),
        ('vmacros/vdrivers/bitset_verify.h', 'bitset_find_first,bitset_find_next,bitset_find_last,'
         'bitset_find_first_option,bitset_find_next_option,bitset_find_last_option,'
         'bitset_count,bitset_is_full'))
# A goal by its name, and the pieces of its proof.
PROOFS = ((r'bits_ctz_\w*at(32|16|8|4|2)(_part\d+)?$', ('bits_under_masks', 'lowest_step', 'lowest_goal')),
          (r'bits_clz_\w*at(32|16|8|4|2)(_part\d+)?$', ('bits_under_masks', 'highest_step', 'highest_goal')),
          (r'bits_ctz_\w*at1(_part\d+)?$', ('bits_under_masks', 'lowest_last')),
          (r'bits_clz_\w*at1(_part\d+)?$', ('bits_under_masks', 'highest_step', 'highest_last')),
          (r'bitset_(find_last|count)_\w*padding$', ('padding',)),
          (r'bits_popcount_\w*exact$', ('bits_under_masks', 'digits', 'digits_added', 'popcount_steps', 'popcount_exact')),
          (r'bits_popcount_ensures(_part\d+)?$', ('bits_under_masks', 'digits', 'digits_added', 'popcount_steps', 'popcount_bound')),
          (r'bitset_count_\w*word$', ('set_ones', 'ones_in_word')),
          (r'bitset_count_\w*above$', ('set_ones', 'ones_above')),
          (r'bitset_is_full_\w*all$', ('set_ones', 'ones_all')))


def derived():
    """What each proof begins with: WP's theory of bits, as Coq's own."""
    with open(masks.WHOLE, encoding='utf-8') as f:
        proof = f.read().split('Proof.\n', 1)[1]
    return proof[proof.index('assert (P2 :'):proof.index('(* value << 8')]


def piece(name):
    with open(os.path.join(ROOT, 'tools', 'coq', 'proofs', f'{name}.v'), encoding='utf-8') as f:
        return f.read()


def wp(tree, model, machdep, path, functions, report, more):
    """WP on functions of a file in the copy: what it said, and its goals."""
    cmd = ['frama-c', '-wp', '-wp-rte', *machdep, '-wp-model', 'Typed+Cast', *more, '-wp-fct', functions, '-wp-split',
           '-wp-report-json', report, f'-cpp-extra-args={masks.FULL}', path]
    p = subprocess.run(cmd, cwd=tree, capture_output=True, text=True, errors='replace')
    said = re.search(r'^\[wp\] Proved goals: +(\d+) / (\d+).*(?:\n  .*)*', p.stdout, re.M)
    print(f'=== {model}: {path}: {" ".join(more[:2])}; exit status {p.returncode}')
    print(said[0] if said else '\n'.join((p.stdout + p.stderr).splitlines()[-25:]))
    return masks.agreement.load(report)[0] if os.path.exists(report) else {}


def main(out):
    out = os.path.abspath(out)
    tree = os.path.join(out, 'tree')
    for d in COPIED:
        shutil.copytree(os.path.join(ROOT, d), os.path.join(tree, d))
    with open(os.path.join(ROOT, DIFF), encoding='utf-8') as f:
        p = subprocess.run(['patch', '-p1', '--batch'], cwd=tree, stdin=f, capture_output=True, text=True)
    print(p.stdout + p.stderr)
    if p.returncode:
        return p.returncode
    lib = os.path.join(subprocess.run(['why3', '--print-libdir'], capture_output=True, text=True,
                                      check=True).stdout.strip(), 'coq')
    with open(masks.BITS, encoding='utf-8') as f:
        bits = f.read()
    first, theory, counts, shown = derived(), bits[:bits.index(masks.GOAL)], {}, set()
    for model, machdep in MODELS:
        for n, (path, functions) in enumerate(RUNS):
            found = wp(tree, model, machdep, path, functions, os.path.join(out, f'{model}-{n}-provers.json'),
                       ['-wp-prover', 'alt-ergo,z3,cvc5', '-wp-timeout', '60'])
            left = [re.sub(r'^typed_(cast_)?', '', g) for g, (ok, _) in found.items() if not ok]
            session, was = os.path.join(out, f'session_{model}_{n}'), {}
            os.makedirs(os.path.join(session, 'interactive'))
            for g in left:
                how = [pieces for name, pieces in PROOFS if re.match(name, g)]
                if not how:
                    counts[model, g] = 'no proof here'
                    print(f'-- {model}: {g}: the provers leave it, and no proof here is for it')
                    continue
                was[g] = (theory + masks.GOAL + 'Theorem wp_goal : True.\nProof.\nRequire Import Lia.\n' + first
                          + ''.join(map(piece, how[0])) + 'Qed.\n\n')
                with open(os.path.join(session, 'interactive', f'{g}.v'), 'w', encoding='utf-8') as f:
                    f.write(was[g])
            if not was:
                continue
            found = wp(tree, model, machdep, path, functions, os.path.join(out, f'{model}-{n}-coq.json'),
                       ['-wp-prover', 'alt-ergo,z3,cvc5,coq', '-wp-timeout', '10', '-wp-interactive', 'update',
                        '-wp-session', session])
            for g, text in was.items():
                with open(os.path.join(session, 'interactive', f'{g}.v'), encoding='utf-8') as f:
                    now = f.read()
                if now == text:
                    counts[model, g] = 'WP gave it no goal'
                    print(f'-- {model}: {g}: WP has put no goal into its script')
                    continue
                at = os.path.join(out, f'{model}_{g}.v')
                with open(at, 'w', encoding='utf-8') as f:
                    f.write(now)
                taken, foreign, last = masks.coq(at, lib)
                proved = any(ok for k, (ok, _) in found.items() if re.sub(r'^typed_(cast_)?', '', k) == g)
                counts[model, g] = 'taken' if taken and not foreign and proved else 'not taken'
                print(f'-- {model}: {g}: {counts[model, g]}; WP counts it {"proved" if proved else "not proved"}'
                      + (f'; it rests on {", ".join(foreign)} besides' if foreign else ''))
                if masks.stated(now) not in shown:
                    shown.add(masks.stated(now))
                    print('\n'.join('   ' + x for x in masks.stated(now).splitlines()))
                if not taken:
                    print('\n'.join('   | ' + x for x in last))
    good = sum(v == 'taken' for v in counts.values())
    line = f'{good} of the {len(counts)} goals that the provers leave taken by Coq: ' + '; '.join(
        f'{m} {sum(v == "taken" for (x, _), v in counts.items() if x == m)} of {sum(x == m for x, _ in counts)}'
        for m, _ in MODELS) + ''.join(f'; {m} {k} {v}' for (m, k), v in counts.items() if v != 'taken')
    print(f'exact.py: {line}')
    print(f'::notice title=which bit a search finds and how many are set (measured)::{line}')
    return 0


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    sys.exit(main(sys.argv[1]))
