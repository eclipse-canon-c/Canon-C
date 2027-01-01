#!/usr/bin/env python3
"""tools/coq/masks.py OUTDIR  (run from the repository's root)

VERIFY-440: what a mask of bits leaves, in multiples, proved in Coq.

core/primitives/ptr.h rounds sizes with masks, `n & ~(align - 1)` and the like,
and its contracts say what comes of it: a multiple of `align`, and which one.
None of WP's three provers finds that for an `align` that is any power of two.
core/memory.h's mem_get_alignment says that the lowest bit of an address, alone,
is a power of two. These are ten goals, in five functions. Every other goal that
speaks of an alignment follows from their contracts, and the provers find it.

This gives the ten to Coq, as tools/coq/replay.sh gives it the twelve of bits.h,
where the Frama-C switch has Coq 8.18.0 and Why3's Coq library: at x86_64 and at
the nine machine models of proofs-machdeps.yml. WP writes a script's theory and
its goal, and keeps of a script that is there the proof (-wp-interactive
update). So the proofs alone are kept here, and no goal: a proof depends on no
name, no order of a sum and no width of a size that only WP's own text would
tell. Three forms that a goal may take were tried when they were written.

It prints for each model what WP gives for the five functions, which provers
find each of the ten, and whether Coq takes each script as WP left it and what
its proof rests on, which must be names of WP's theory, as in replay.sh; and at
the first model of each width the goals themselves. A model passes if WP proves
every goal of the five functions and Coq takes the ten scripts. Exit status: how
many scripts and how many of WP's runs do not pass.

The proofs: a power of two has one bit (POW), so that `n & (a - 1)` is n's rest
by a (LOW), `n & ~(a - 1)` what it leaves of n (DOWN), and a's multiples are the
same below 2^w, which a divides (MOD); `-n`'s rest is what n lacks to the next
multiple (UP). The lowest bit alone is a power of two (ONE), also where the
negation is made in w bits (NEG).
"""
import os
import re
import subprocess
import sys

sys.dont_write_bytecode = True
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'agreement'))
import agreement  # noqa: E402  (how WP's report is read)

BITS = os.path.join(ROOT, 'tools', 'coq', 'session', 'interactive', 'bits_clear_ensures.v')
GOAL = '(* Why3 goal *)\n'
# x86_64 is Frama-C's default; the others as proofs-machdeps.yml gives them.
YAML = os.path.join('tools', 'machdeps', 'machdep_%s.yaml')
MODELS = (('x86_64', []),
          ('cortex_m4', ['-machdep', YAML % 'cortex_m4', '-enums', 'gcc-short-enums']),
          *((m, ['-machdep', YAML % m])
            for m in ('rv32_ilp32', 'rv64_lp64', 'arm_linux_gnueabihf', 'rv64_linux_gnu', 'aarch64_linux_gnu',
                      'ppc32_linux_gnu')),
          ('ppc_32', ['-machdep', 'ppc_32']),
          ('msvc_x86_64', ['-machdep', 'msvc_x86_64']))
CPP = '-I core/primitives -I core -I . -DCANON_NO_REQUIRE -DNDEBUG'
FILES = (('core/primitives/ptr.h', 'is_aligned,align_up,align_down,align_padding'),
         ('core/memory.h', 'mem_get_alignment'))

# What bits.h's scripts derive first, from WP's axioms alone: that land, lnot and
# the casts are Coq's own; taken from the script above.
def derived(script):
    proof = script[script.index('Proof.'):]
    def part(a, b):
        i = proof.index(a)
        return proof[i:proof.index(b, i)]
    return (part('assert (P2 :', 'assert (LOR :') + part('assert (U64 :', 'assert (LNOT :')
            + part('assert (LNOT :', 'assert (HI :'))


RESTS = r"""(* What a mask of a power of two leaves, in Coq's integers. *)
assert (POW : forall a, (0 < a)%Z -> Z.land a (a - 1) = 0%Z -> exists k, (0 <= k)%Z /\ a = (2 ^ k)%Z).
{ intros a Ha H. set (k := Z.log2 a). assert (Hk : (0 <= k)%Z) by apply Z.log2_nonneg.
  destruct (Z.log2_spec a Ha) as [Hlo Hhi]. fold k in Hlo, Hhi. rewrite Z.pow_succ_r in Hhi by lia.
  exists k. split; [assumption | ]. destruct (Z.eq_dec a (2 ^ k)) as [E | E]; [assumption | exfalso].
  assert (Hb : Z.testbit (Z.land a (a - 1)) k = true).
  { rewrite Z.land_spec. apply andb_true_intro. split.
    - apply Z.bit_log2. assumption.
    - assert (L : Z.log2 (a - 1) = k).
      { apply Z.log2_unique; [assumption | ]. rewrite Z.pow_succ_r by lia. lia. }
      rewrite <- L. apply Z.bit_log2.
      assert (0 < 2 ^ k)%Z by (apply Z.pow_pos_nonneg; lia). lia. }
  rewrite H, Z.bits_0 in Hb. discriminate. }
assert (LOW : forall n a, (0 < a)%Z -> Z.land a (a - 1) = 0%Z -> Z.land n (a - 1) = (n mod a)%Z).
{ intros n a Ha H. destruct (POW a Ha H) as [k [Hk ->]].
  replace (2 ^ k - 1)%Z with (Z.ones k) by (rewrite Z.ones_equiv; lia). apply Z.land_ones. assumption. }
assert (DOWN : forall w n a, (0 <= w)%Z -> (0 <= n < 2 ^ w)%Z -> (0 < a)%Z -> Z.land a (a - 1) = 0%Z ->
          Z.land n (Z.lnot (a - 1) mod 2 ^ w) = (n - n mod a)%Z).
{ intros w n a Hw Hn Ha H.
  assert (T : Z.land n (Z.lnot (a - 1) mod 2 ^ w) = Z.land n (Z.lnot (a - 1))).
  { apply Z.bits_inj'. intros i Hi. rewrite !Z.land_spec. destruct (Z.lt_ge_cases i w) as [L | L].
    - rewrite Z.mod_pow2_bits_low by lia. reflexivity.
    - replace (Z.testbit n i) with false; [reflexivity | ].
      rewrite <- (Z.mod_small n (2 ^ w)) by lia. symmetry. apply Z.mod_pow2_bits_high. lia. }
  rewrite T. destruct (POW a Ha H) as [k [Hk ->]]. rewrite <- Z.ldiff_land.
  replace (2 ^ k - 1)%Z with (Z.ones k) by (rewrite Z.ones_equiv; lia).
  rewrite Z.ldiff_ones_r by assumption. rewrite Z.shiftl_mul_pow2, Z.shiftr_div_pow2 by assumption.
  rewrite (Z.div_mod n (2 ^ k)) at 2 by (apply Z.pow_nonzero; lia). lia. }
assert (MOD : forall w x a, (0 <= w)%Z -> (0 < a < 2 ^ w)%Z -> Z.land a (a - 1) = 0%Z ->
          ((x mod 2 ^ w) mod a = x mod a)%Z).
{ intros w x a Hw Ha H. destruct (POW a (proj1 Ha) H) as [k [Hk ->]].
  assert (k < w)%Z by (apply (Z.pow_lt_mono_r_iff 2); lia).
  assert (E : (2 ^ w = 2 ^ (w - k) * 2 ^ k)%Z) by (rewrite <- Z.pow_add_r by lia; f_equal; lia).
  symmetry. apply Znumtheory.Zmod_div_mod; try lia. exists (2 ^ (w - k))%Z. exact E. }
assert (UP : forall n a, (0 < a)%Z -> ((- n) mod a = (a - 1) - (n + a - 1) mod a)%Z).
{ intros n a Ha. assert (E := Z.div_mod n a ltac:(lia)). assert (B := Z.mod_pos_bound n a Ha).
  set (q := (n / a)%Z) in *. set (r := (n mod a)%Z) in *. destruct (Z.eq_dec r 0) as [R | R].
  - rewrite R in E. replace ((- n) mod a)%Z with 0%Z by (apply (Z.mod_unique_pos _ _ (- q)); lia).
    replace ((n + a - 1) mod a)%Z with (a - 1)%Z by (apply (Z.mod_unique_pos _ _ q); lia). lia.
  - replace ((- n) mod a)%Z with (a - r)%Z by (apply (Z.mod_unique_pos _ _ (- q - 1)); lia).
    replace ((n + a - 1) mod a)%Z with (r - 1)%Z by (apply (Z.mod_unique_pos _ _ (q + 1)); lia). lia. }
"""
ALIGN = r"""(* The goal, at the width of its usize. *)
intros. repeat match goal with v := _ |- _ => subst v end.
unfold is_uint64, is_uint32 in *. rewrite ?LAND, ?LNOT, ?U64, ?U32 in *.
repeat match goal with H : _ /\ _ |- _ => destruct H end.
match goal with
| H : Z.land ?a ?b = 0%Z |- _ => assert (HP : Z.land a (a - 1) = 0%Z) by (rewrite <- H; f_equal; lia); set (A := a) in *
| H : Z.land ?b ?a = 0%Z |- _ => assert (HP : Z.land a (a - 1) = 0%Z) by (rewrite <- H, Z.land_comm; f_equal; lia); set (A := a) in *
end.
assert (MB : forall t, (0 <= t mod A < A)%Z) by (intro t; apply Z.mod_pos_bound; lia).
assert (ML : forall t, (0 <= t)%Z -> (t mod A <= t)%Z) by (intros t Ht; apply Z.mod_le; lia).
"""
PADDING = r"""assert (FIN : forall w n x y, (0 <= w)%Z -> (0 <= n)%Z -> (A < 2 ^ w)%Z -> x = (- n)%Z -> y = (A - 1)%Z ->
          Z.land (x mod 2 ^ w) (y mod 2 ^ w) = ((- n) mod A)%Z).
{ intros ww nn xx yy Hww Hnn HA -> ->. rewrite (Z.mod_small (A - 1)) by lia.
  rewrite LOW by (lia || assumption). apply MOD; (lia || assumption). }
"""
UPWARD = r"""assert (FIN : forall w n x t, (0 <= w)%Z -> (0 <= n)%Z -> (n + A <= 2 ^ w)%Z -> x = (A - 1)%Z -> t = (n + A - 1)%Z ->
          Z.land t (Z.lnot x mod 2 ^ w) = (n + A - 1 - (n + A - 1) mod A)%Z).
{ intros ww nn xx tt Hww Hnn HA -> ->. apply DOWN; (lia || assumption). }
match goal with
| |- context [Z.land (Z.lnot ?x mod 2 ^ ?w) ?t] => rewrite (Z.land_comm (Z.lnot x mod 2 ^ w) t) in *
| _ => idtac
end.
match goal with
| n : Z |- context [Z.land ?t (Z.lnot ?x mod 2 ^ ?w)] =>
  assert (E := FIN w n x t ltac:(lia) ltac:(lia) ltac:(lia) ltac:(lia)
                  ltac:(rewrite ?Zminus_mod_idemp_l, ?Zplus_mod_idemp_l, ?Zplus_mod_idemp_r; rewrite ?Z.mod_small by lia; lia));
  rewrite E; specialize (MB (n + A - 1)%Z); specialize (ML (n + A - 1)%Z ltac:(lia))
end.
"""
ENDS = {
    'is_aligned_ensures': r"""assert (FIN : forall n m, (0 <= n)%Z -> m = (A - 1)%Z -> (Z.land n m = 0%Z <-> Z.rem n A = 0%Z)).
{ intros nn mm Hnn ->. rewrite LOW by (lia || assumption). rewrite Z.rem_mod_nonneg by lia. reflexivity. }
first [ apply FIN | rewrite Z.land_comm; apply FIN | symmetry; apply FIN ]; try lia;
  first [ lia | rewrite Z.mod_small by lia; lia ].
""",
    'align_up_ensures_nearest': UPWARD + r"""lia.
""",
    'align_up_ensures_multiple': UPWARD + r"""rewrite Z.rem_mod_nonneg by lia. rewrite Zminus_mod_idemp_r, Z.sub_diag. apply Z.mod_0_l. lia.
""",
    'align_down_ensures_exact': r"""assert (FIN : forall w n x, (0 <= w)%Z -> (0 <= n < 2 ^ w)%Z -> x = (A - 1)%Z ->
          Z.land n (Z.lnot x mod 2 ^ w) = (n - Z.rem n A)%Z).
{ intros ww nn xx Hww Hnn ->. rewrite Z.rem_mod_nonneg by lia. apply DOWN; (lia || assumption). }
match goal with |- context [Z.land ?n (Z.lnot ?x mod 2 ^ ?w)%Z] => assert (E := FIN w n x ltac:(lia) ltac:(lia) ltac:(lia)) end.
rewrite E. lia.
""",
    'align_down_ensures_multiple': r"""assert (FIN : forall w n x, (0 <= w)%Z -> (0 <= n < 2 ^ w)%Z -> x = (A - 1)%Z ->
          Z.rem (Z.land n (Z.lnot x mod 2 ^ w)) A = 0%Z).
{ intros ww nn xx Hww Hnn ->. rewrite (DOWN ww nn A) by (lia || assumption).
  specialize (MB nn). specialize (ML nn ltac:(lia)). rewrite Z.rem_mod_nonneg by lia.
  rewrite Zminus_mod_idemp_r, Z.sub_diag. apply Z.mod_0_l. lia. }
apply FIN; lia.
""",
    'align_padding_ensures_exact': PADDING + r"""match goal with
| n : Z |- context [Z.land (?x mod 2 ^ ?w) (?y mod 2 ^ ?w)] =>
  assert (E := FIN w n x y ltac:(lia) ltac:(lia) ltac:(lia) ltac:(lia) ltac:(lia)); rewrite E, UP by lia;
  match goal with |- context [Z.rem ?z A] => replace z with (n + A - 1)%Z by lia end;
  rewrite Z.rem_mod_nonneg by lia; lia
end.
""",
    'align_padding_ensures_least': PADDING + r"""match goal with
| n : Z |- context [Z.land (?x mod 2 ^ ?w) (?y mod 2 ^ ?w)] =>
  assert (E := FIN w n x y ltac:(lia) ltac:(lia) ltac:(lia) ltac:(lia) ltac:(lia))
end.
rewrite E. apply MB.
""",
    'align_padding_ensures_multiple': PADDING + r"""match goal with
| n : Z |- context [Z.land (?x mod 2 ^ ?w) (?y mod 2 ^ ?w)] =>
  assert (E := FIN w n x y ltac:(lia) ltac:(lia) ltac:(lia) ltac:(lia) ltac:(lia)); rewrite E;
  specialize (MB (- n)%Z); rewrite Z.rem_mod_nonneg by lia; rewrite Zplus_mod_idemp_r; replace (n + - n)%Z with 0%Z by lia
end.
apply Z.mod_0_l. lia.
""",
}
LOWEST = r"""(* The lowest bit of a number, alone, is a power of two. *)
assert (ONE : forall t, (0 < t)%Z -> exists k, (0 <= k)%Z /\ Z.land t (- t) = (2 ^ k)%Z).
{ intros t Ht. destruct t as [ | q | q]; [lia | | lia]. clear Ht. induction q as [q IH | q IH | ].
  - exists 0%Z. split; [lia | ]. apply Z.bits_inj'. intros n Hn. rewrite Z.land_spec.
    replace (- Z.pos q~1)%Z with (Z.lnot (Z.pos q~1 - 1)) by (unfold Z.lnot; lia).
    rewrite Z.lnot_spec by assumption. replace (Z.pos q~1 - 1)%Z with (2 * Z.pos q)%Z by lia.
    replace (Z.pos q~1) with (2 * Z.pos q + 1)%Z by lia. destruct (Z.eq_dec n 0) as [-> | N].
    + rewrite Z.testbit_odd_0, Z.testbit_even_0. reflexivity.
    + replace n with (Z.succ (n - 1)) by lia. rewrite Z.testbit_odd_succ, Z.testbit_even_succ by lia.
      rewrite Z.pow2_bits_false by lia. destruct (Z.testbit (Z.pos q) (n - 1)); reflexivity.
  - destruct IH as [k [Hk E]]. exists (Z.succ k). split; [lia | ].
    replace (Z.pos q~0) with (Z.pos q * 2 ^ 1)%Z by lia.
    replace (- (Z.pos q * 2 ^ 1))%Z with ((- Z.pos q) * 2 ^ 1)%Z by lia.
    rewrite <- !Z.shiftl_mul_pow2 by lia. rewrite <- Z.shiftl_land, E, Z.shiftl_mul_pow2 by lia.
    rewrite <- Z.pow_add_r by lia. f_equal.
  - exists 0%Z. split; [lia | reflexivity]. }
assert (NEG : forall w t m, (0 <= w)%Z -> (0 < t < 2 ^ w)%Z -> (m mod 2 ^ w = (- t) mod 2 ^ w)%Z ->
          Z.land t (m mod 2 ^ w) = Z.land t (- t)).
{ intros w t m Hw Ht ->. apply Z.bits_inj'. intros n Hn. rewrite !Z.land_spec.
  destruct (Z.lt_ge_cases n w) as [L | L].
  - rewrite Z.mod_pow2_bits_low by lia. reflexivity.
  - replace (Z.testbit t n) with false; [reflexivity | ].
    rewrite <- (Z.mod_small t (2 ^ w)) by lia. symmetry. apply Z.mod_pow2_bits_high. lia. }
(* The goal: an address that is not NULL's is not 0. *)
intros. repeat match goal with v := _ |- _ => subst v end.
unfold is_uint64, is_uint32 in *. rewrite ?LAND, ?LNOT, ?U64, ?U32 in *.
repeat match goal with H : _ /\ _ |- _ => destruct H end.
match goal with |- context [int_of_addr ?p] =>
  assert (NZ : int_of_addr p <> 0%Z);
  [ intro Z0; assert (P0 : p = null) by (rewrite <- (addr_of_int_bijection p), Z0, <- addr_of_null; apply addr_of_int_bijection); congruence
  | set (X := int_of_addr p) in * ]
end.
destruct (ONE X ltac:(lia)) as [k [Hk EK]].
assert (PK : (0 < 2 ^ k)%Z) by (apply Z.pow_pos_nonneg; lia).
assert (LL : Z.land (2 ^ k) (2 ^ k - 1) = 0%Z).
{ replace (2 ^ k - 1)%Z with (Z.ones k) by (rewrite Z.ones_equiv; lia).
  rewrite Z.land_ones by assumption. apply Z.mod_same. lia. }
match goal with |- context [Z.land X (?m mod 2 ^ ?w)] =>
  assert (EM : Z.land X (m mod 2 ^ w) = (2 ^ k)%Z);
  [ rewrite <- EK; apply NEG; [lia | lia | ]; rewrite ?Zplus_mod_idemp_r, ?Zplus_mod_idemp_l; f_equal; unfold Z.lnot; lia
  | set (M := (m mod 2 ^ w)%Z) in * ]
end.
"""
ENDS_LOWEST = {
    'mem_get_alignment_nonnull_ensures_part2': r"""first [ rewrite EM | rewrite Z.land_comm, EM ]; lia.
""",
    'mem_get_alignment_nonnull_ensures_2_part2': r"""rewrite ?EM.
try match goal with |- context [(?c + 2 ^ k)%Z] => replace (c + 2 ^ k)%Z with (2 ^ k - 1)%Z by lia end.
apply Z.bits_inj'. intros n Hn. rewrite Z.bits_0, ?Z.land_spec.
assert (B1 := f_equal (fun t => Z.testbit t n) LL). cbv beta in B1. rewrite Z.bits_0, Z.land_spec in B1.
assert (B2 := f_equal (fun t => Z.testbit t n) EM). cbv beta in B2. rewrite Z.land_spec in B2.
destruct (Z.testbit X n), (Z.testbit M n), (Z.testbit (2 ^ k - 1) n), (Z.testbit (2 ^ k) n); simpl in *; congruence.
""",
}


def proofs(first):
    """goal -> its proof, from "Require Import" to before "Qed."."""
    out = {k: first + RESTS + ALIGN + end for k, end in ENDS.items()}
    out.update({k: first + LOWEST + end for k, end in ENDS_LOWEST.items()})
    return out


def given(into):
    """The ten scripts, before WP has put its goals in, written to into."""
    with open(BITS, encoding='utf-8') as f:
        bits = f.read()
    theory, out = bits[:bits.index(GOAL)], {}
    os.makedirs(into)
    for name, proof in proofs(derived(bits)).items():
        out[name] = (theory + GOAL + 'Theorem wp_goal : True.\nProof.\nRequire Import ZArith Lia.\n'
                     '(* WP\'s integer and bit theory, related to Coq\'s, from the axioms above alone,\n'
                     '   as in the scripts of bits.h. *)\n' + proof + 'Qed.\n\n')
        with open(os.path.join(into, f'{name}.v'), 'w', encoding='utf-8') as f:
            f.write(out[name])
    return out


def stated(script):
    """The goal that WP put into a script, as it stands there."""
    i = script.index(GOAL) + len(GOAL)
    return script[i:script.index('\nProof.', i)]


def coq(path, lib):
    """Coq on a script as Why3 runs it: (taken, the names its proof rests on that
    the script does not declare, the last lines it printed)."""
    with open(path, encoding='utf-8') as f:
        text = f.read()
    with open(path, 'a', encoding='utf-8') as f:
        f.write('\nPrint Assumptions wp_goal.\n')
    p = subprocess.run(['coqtop', '-batch', '-R', lib, 'Why3', '-l', os.path.basename(path)],
                       cwd=os.path.dirname(path), capture_output=True, text=True, errors='replace')
    said = p.stdout + p.stderr
    taken = p.returncode == 0 and not re.search(r'^Error', said, re.M)
    rests = set(re.findall(r'^(\S+)', said.split('Axioms:', 1)[1], re.M)) if 'Axioms:' in said else set()
    declared = set(re.findall(r"^(?:Parameter|Axiom) ([\w']+)", text, re.M))
    last = [x for x in said.splitlines() if x.strip() and 'deprecated' not in x][-25:]
    return taken, sorted(rests - declared), last


def main(out):
    out = os.path.abspath(out)
    os.makedirs(out, exist_ok=True)
    lib = os.path.join(subprocess.run(['why3', '--print-libdir'], capture_output=True, text=True,
                                      check=True).stdout.strip(), 'coq')
    print(subprocess.run(['coqc', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
    asked = refused = runs = 0
    shown = {}      # goal -> what WP stated it as, each text once
    for model, machdep in MODELS:
        session = os.path.join(out, f'session_{model}')
        was, found = given(os.path.join(session, 'interactive')), {}
        for path, functions in FILES:
            report = os.path.join(out, f'{model}-{os.path.basename(path)}.json')
            cmd = ['frama-c', '-wp', '-wp-rte', *machdep, '-wp-model', 'Typed+Cast',
                   '-wp-prover', 'alt-ergo,z3,cvc5,coq', '-wp-interactive', 'update',
                   '-wp-session', session, '-wp-fct', functions, '-wp-timeout', '60', '-wp-split',
                   '-wp-report-json', report, f'-cpp-extra-args={CPP}', path]
            p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, errors='replace')
            print(f'=== {model}: {path}: {functions}; exit status {p.returncode}')
            said = re.search(r'^\[wp\] Proved goals: +(\d+) / (\d+).*(?:\n  .*)*', p.stdout, re.M)
            print(said[0] if said else '\n'.join((p.stdout + p.stderr).splitlines()[-25:]))
            if p.returncode or not said or said[1] != said[2]:
                runs += 1
                print('   FAIL: WP does not prove every goal here:')
                print('\n'.join(x for x in p.stdout.splitlines()
                                if re.match(r'\[wp\] \[(?:Timeout|Unknown|Failed|Failure|Invalid|Stepout)\]', x)
                                or 'oq' in x and 'Error' in x))
            if os.path.exists(report):
                found.update(agreement.load(report)[0])
        os.makedirs(os.path.join(out, 'coq', model))
        for name, text in was.items():
            asked += 1
            with open(os.path.join(session, 'interactive', f'{name}.v'), encoding='utf-8') as f:
                now = f.read()
            if now == text:
                refused += 1
                print(f'-- {model}: {name}: FAIL: WP has put no goal into its script')
                continue
            at = os.path.join(out, 'coq', model, f'{name}.v')
            with open(at, 'w', encoding='utf-8') as f:
                f.write(now)
            taken, foreign, last = coq(at, lib)
            proved, by = found.get(f'typed_cast_{name}', (False, {}))
            bad = [] if proved else ['WP does not count it proved']
            bad += [] if taken else ['Coq does not take its script']
            bad += [f'its proof rests on names that the script does not declare: {", ".join(foreign)}'] if foreign else []
            print(f'-- {model}: {name}: ' + (f'FAIL: {"; ".join(bad)}' if bad else
                                            f'proved by {", ".join(sorted(k.split(":")[0] for k in by)) or "WP"}; Coq takes its script'))
            if bad:
                refused += 1
                print('\n'.join('   | ' + x for x in last))
            if stated(now) not in shown.setdefault(name, []):
                shown[name].append(stated(now))
                print('\n'.join('   ' + x for x in stated(now).splitlines()))
    line = (f'the masks of ptr.h and memory.h, {len(shown)} goals at {len(MODELS)} models, in Coq: '
            f'{asked - refused} scripts taken, {refused} not; {runs} of WP\'s {len(FILES) * len(MODELS)} runs with a goal left')
    print(f'masks.py: {line}')
    print(f'::notice title=the masks in Coq::{line}')
    return min(refused + runs, 125)


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    sys.exit(main(sys.argv[1]))
