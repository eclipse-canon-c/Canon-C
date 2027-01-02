#!/usr/bin/env python3
"""tools/coq/exact.py OUTDIR  (run from the repository's root)

VERIFY-455: which bit a search finds, and how many bits are set, proved in Coq.

core/primitives/bits.h says which bit its four searches find, and that none lies
before it, or behind; and how many bits of a value are set. data/bitset.h says the
same of a set. WP's three provers find what follows from that, and leave what it
rests on, eight goals in bits.h and nine in data/bitset.h:

- what each of the six loops of the two searches keeps (bits_ctz, bits_clz);
- that bits_popcount, which adds the bits of 64 in pairs, and the pairs in pairs,
  has their number, and 64 at most;
- that no bit of a bitset's last word is set from the capacity on (bitset_count,
  bitset_find_last);
- four inductions: over the bits of a word, over what lies above the capacity, over
  the capacity, and over a set in which every bit is set (bitset_count,
  bitset_is_full);
- that a word of 0, moved down, is 0, and that each bit of a word of ones is set
  (bitset_init, bitset_clear_all, bitset_set_all, VERIFY-457).

This gives Coq a script for each, in the way of masks.py: WP writes the theory and
the goal into it, and keeps the proof that is there. A proof is made of pieces, the
files of tools/coq/proofs/: what a number is under a mask; a loop of either search; a
bitset's padding; a number as the list of its digits; one bit more of a set. Each
begins with what the scripts of bits.h derive first. bits.h is asked at x86_64 and at
the nine machine models of proofs-machdeps.yml, as replay.sh asks it, and the bitset
at x86_64 and at the Cortex-M4, where a job leaves its goals.

It prints for each model what WP gives for the functions; which provers find each
goal, whether Coq takes its script as WP left it, and what the proof rests on, which
must be names of WP's theory; and each goal as WP states it, once for each text. A
run passes if WP proves every goal of its functions and Coq takes its scripts. Exit
status: how many scripts and how many of WP's runs do not pass.
"""
import os
import re
import subprocess
import sys

sys.dont_write_bytecode = True
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'coq'))
import masks  # noqa: E402  (how a script is made, and given to Coq)

# A goal by its name, and the pieces of its proof.
KEPT = ('at16_preserved', 'at4_preserved', 'at1_preserved')
ADDED = ('bits_under_masks', 'digits', 'digits_added', 'popcount_steps')
BITS = {**{f'bits_ctz_loop_invariant_{k}': ('bits_under_masks', 'passed_low') for k in KEPT},
        **{f'bits_clz_loop_invariant_{k}': ('bits_under_masks', 'passed_high') for k in KEPT},
        'bits_popcount_ensures_exact': (*ADDED, 'popcount_sum'),
        'bits_popcount_ensures': (*ADDED, 'popcount_bound')}
BITSET = {'bitset_find_last_assert_padding': ('padding',),
          'bitset_count_assert_padding': ('padding',),
          'bitset_count_assert_word': ('set_ones', 'ones_of_word'),
          'bitset_count_assert_above': ('set_ones', 'ones_above'),
          'bitset_count_assert_most': ('set_ones', 'ones_most'),
          'bitset_is_full_assert_all': ('set_ones', 'ones_all'),
          'bitset_init_ensures_6': ('words_zero',),
          'bitset_clear_all_live_ensures_2_part3': ('words_zero',),
          'bitset_set_all_assert_ones': ('words_ones',)}
# A file, WP's model of memory, the functions that have the goals, the machine models.
RUNS = (('core/primitives/bits.h', 'Typed', 'bits_ctz,bits_clz,bits_popcount', masks.MODELS, BITS),
        ('vmacros/vdrivers/bitset_verify.h', 'Typed+Cast',
         'bitset_find_last,bitset_count,bitset_is_full,bitset_init,bitset_clear_all,bitset_set_all', masks.MODELS[:2], BITSET))
SECONDS = 20    # that each of the three provers has for a goal: a goal for Coq waits for them


def proof(pieces):
    """The pieces, after WP's theory of bits as Coq's own."""
    with open(masks.WHOLE, encoding='utf-8') as f:
        text = f.read().split('Proof.\n', 1)[1]
    out = text[text.index('assert (P2 :'):text.index('(* value << 8')]
    for name in pieces:
        with open(os.path.join(ROOT, 'tools', 'coq', 'proofs', f'{name}.v'), encoding='utf-8') as f:
            out += f.read()
    return out


def given(into, goals):
    """The scripts before WP has put its goals in, written to into: goal -> text."""
    with open(masks.BITS, encoding='utf-8') as f:
        theory = f.read().split(masks.GOAL, 1)[0]
    os.makedirs(into)
    out = {}
    for name, pieces in goals.items():
        out[name] = (theory + masks.GOAL + 'Theorem wp_goal : True.\nProof.\nRequire Import Lia.\n'
                     + proof(pieces) + 'Qed.\n\n')
        with open(os.path.join(into, f'{name}.v'), 'w', encoding='utf-8') as f:
            f.write(out[name])
    return out


def wp(model, machdep, path, memory, functions, session, report):
    """WP on the functions, with Coq: whether it proves every goal, and its goals."""
    p = subprocess.run(['frama-c', '-wp', '-wp-rte', *machdep, '-wp-model', memory,
                        '-wp-prover', 'alt-ergo,z3,cvc5,coq', '-wp-interactive', 'update', '-wp-session', session,
                        '-wp-fct', functions, '-wp-timeout', str(SECONDS), '-wp-split', '-wp-report-json', report,
                        f'-cpp-extra-args={masks.FULL}', path],
                       cwd=ROOT, capture_output=True, text=True, errors='replace')
    print(f'=== {model}: {path}: {functions}; exit status {p.returncode}')
    said = re.search(r'^\[wp\] Proved goals: +(\d+) / (\d+).*(?:\n  .*)*', p.stdout, re.M)
    print(said[0] if said else '\n'.join((p.stdout + p.stderr).splitlines()[-25:]))
    whole = p.returncode == 0 and said and said[1] == said[2]
    if not whole:
        print('   FAIL: WP does not prove every goal here:')
        print('\n'.join(x for x in p.stdout.splitlines()
                        if re.match(r'\[wp\] \[(?:Timeout|Unknown|Failed|Failure|Invalid|Stepout)\]', x)
                        or 'oq' in x and 'Error' in x))
    return whole, masks.agreement.load(report)[0] if os.path.exists(report) else {}


def main(out):
    out = os.path.abspath(out)
    os.makedirs(out, exist_ok=True)
    lib = os.path.join(subprocess.run(['why3', '--print-libdir'], capture_output=True, text=True,
                                      check=True).stdout.strip(), 'coq')
    print(subprocess.run(['coqc', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
    asked = refused = runs = left = 0
    shown = set()
    for n, (path, memory, functions, models, goals) in enumerate(RUNS):
        for model, machdep in models:
            at = os.path.join(out, f'{model}-{n}')
            was = given(os.path.join(at, 'session', 'interactive'), goals)
            whole, found = wp(model, machdep, path, memory, functions, os.path.join(at, 'session'),
                              os.path.join(at, 'report.json'))
            runs, left = runs + 1, left + (not whole)
            for name, text in was.items():
                asked += 1
                with open(os.path.join(at, 'session', 'interactive', f'{name}.v'), encoding='utf-8') as f:
                    now = f.read()
                if now == text:
                    refused += 1
                    print(f'-- {model}: {name}: FAIL: WP has put no goal into its script')
                    continue
                with open(os.path.join(at, f'{name}.v'), 'w', encoding='utf-8') as f:
                    f.write(now)
                taken, foreign, last = masks.coq(os.path.join(at, f'{name}.v'), lib)
                proved, by = found.get(f'{memory.lower().replace("+", "_")}_{name}', (False, {}))
                bad = [] if proved else ['WP does not count it proved']
                bad += [] if taken else ['Coq does not take its script']
                bad += [f'its proof rests on names that the script does not declare: {", ".join(foreign)}'] if foreign else []
                print(f'-- {model}: {name}: ' + (f'FAIL: {"; ".join(bad)}' if bad else
                                                f'proved by {", ".join(sorted(k.split(":")[0] for k in by)) or "WP"}; Coq takes its script'))
                if masks.stated(now) not in shown:
                    shown.add(masks.stated(now))
                    print('\n'.join('   ' + x for x in masks.stated(now).splitlines()))
                if bad:
                    refused += 1
                    print('\n'.join('   | ' + x for x in last))
    line = (f'which bit a search finds and how many are set, in Coq: {asked - refused} of {asked} scripts taken, '
            f'of {" and ".join(str(len(x[4])) for x in RUNS)} goals; {left} of WP\'s {runs} runs with a goal left')
    print(f'exact.py: {line}')
    print(f'::notice title=the searches and the counts in Coq::{line}')
    return min(refused + left, 125)


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    sys.exit(main(sys.argv[1]))
