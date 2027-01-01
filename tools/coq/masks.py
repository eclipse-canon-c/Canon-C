#!/usr/bin/env python3
"""tools/coq/masks.py OUTDIR [more]  (run from the repository's root)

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

With "more", fourteen goals of data/, util/ and algo/ in place of these, held since
VERIFY-444 (VERIFY-442 measured them): it says for each whether Coq takes its
script, prints what WP gave, and exits with how many it does not take. They are at
x86_64, at the Cortex-M4 or at the MSP430, where a job leaves each:

- data/bitset.h: that no bit is set past the end of a bitset's last word, after a
  bit has been set, cleared or toggled, or the rest of the word cleared; and that
  this leaves the other bits alone (ONEBIT, CUT). In WP's memory a word is no field
  of the bitset (APART), and a cell that is written holds what was written, and
  another what it held (SAME, OTHER);
- data/hashmap/, util/random.h and util/crc.h: that a mask, a shift or a cast
  leaves a number within a bound (BOUND);
- algo/'s filter, unique and reverse, at the Cortex-M4 alone: that the bytes that
  mem_copy or mem_swap wrote are those of the element (MOVED). WP gives these no
  theory of bits, so that their proof begins without what the others' derive.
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


# The same of each script that begins with the longer block: lsl, lsr, lor and lxor too.
WHOLE = os.path.join(ROOT, 'tools', 'coq', 'session', 'interactive', 'bits_bswap16_assert_rte_signed_overflow.v')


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


MEMORY = r"""(* WP's memory: two cells of one place, a cell that is written and the others. *)
assert (INJ : forall p q j k, shift p j = shift q k -> base p = base q /\ (offset p + j = offset q + k)%Z).
{ intros p q j k E. split; [apply (f_equal base) in E | apply (f_equal offset) in E]; exact E. }
assert (SAME : forall (m : addr -> Z) p v, map.Map.set m p v p = v).
{ intros m p v. unfold map.Map.set. destruct (why_decidable_eq p p); [reflexivity | congruence]. }
assert (OTHER : forall (m : addr -> Z) p v q, p <> q -> map.Map.set m p v q = m q).
{ intros m p v q N. unfold map.Map.set. destruct (why_decidable_eq p q); [congruence | reflexivity]. }
(* Coq's integers: what is shifted out of a number of few bits, and of a mask. *)
assert (OUT : forall v r, (0 <= r)%Z -> (0 <= v < 2 ^ r)%Z -> Z.shiftr v r = 0%Z).
{ intros v r Hr Hv. rewrite Z.shiftr_div_pow2 by assumption. apply Z.div_small. assumption. }
assert (POW : forall k r, (0 <= k < r)%Z -> (0 <= 2 ^ k < 2 ^ r)%Z).
{ intros k r Hk. split; [apply Z.pow_nonneg; lia | apply Z.pow_lt_mono_r; lia]. }
assert (XOR : forall a b, (0 <= a < 2 ^ 64)%Z -> (0 <= b < 2 ^ 64)%Z -> (Z.lxor a b mod 2 ^ 64 = Z.lxor a b)%Z).
{ intros a b Ha Hb. apply Z.bits_inj'. intros n Hn. destruct (Z.lt_ge_cases n 64) as [L | L].
  - rewrite Z.mod_pow2_bits_low by lia. reflexivity.
  - rewrite Z.mod_pow2_bits_high by lia. rewrite Z.lxor_spec, !HI by assumption. reflexivity. }
(* The goal, with its names unfolded. *)
intros. repeat match goal with v := _ |- _ => subst v end.
"""
NAMES = 'unfold P_bitset_pad, P_bitset_mut, P_bitset_view, L_bitset_words_for in *.\n'
NAMES_BIT = 'unfold P_bitset_bit_set, P_bitset_mut, P_bitset_view, L_bitset_words_for in *.\n'
OPENED = r"""cbv zeta in *. rewrite ?LAND, ?LOR, ?LXOR, ?LNOT, ?U64, ?U32 in *.
repeat match goal with H : _ /\ _ |- _ => destruct H end. unfold is_uint64, is_uint32 in *.
(* The bitset, its words, how many bits and how many words. No word is a field. *)
match goal with V : valid_rd _ ?b 3%Z |- _ => set (B := b) in * end.
match goal with V : valid_rd _ (shift (?f (shift B 0%Z)) 0%Z) _ |- _ => set (W := f (shift B 0%Z)) in * end.
match goal with V : ?m (shift B 2%Z) = Z.quot _ 64%Z |- _ => set (N := m (shift B 2%Z)) in *; set (C := m (shift B 1%Z)) in * end.
assert (APART : forall j k, (0 <= j < N)%Z -> (0 <= k < 3)%Z -> shift W j <> shift B k).
{ intros j k Hj Hk E. apply INJ in E. destruct E as [E1 E2].
  match goal with S : separated _ _ _ _ |- _ => unfold separated, shift in S; simpl in S; lia end. }
assert (QN := Z.quot_rem' (63 + C) 64). assert (RN := Z.rem_bound_pos (63 + C) 64 ltac:(lia) ltac:(lia)).
assert (QC := Z.quot_rem' C 64). assert (RC := Z.rem_bound_pos C 64 ltac:(lia) ltac:(lia)).
assert (EN : N = ((63 + C) ÷ 64)%Z) by (rewrite <- ?(Z.add_comm 63); assumption). rewrite <- EN in *.
set (R := Z.rem C 64) in *.
"""
ONEBIT = MEMORY + NAMES + OPENED + r"""(* One bit: its word, and its place there. *)
match goal with |- context [(?i ÷ 64)%Z] => set (I := i) in * end.
assert (QI := Z.quot_rem' I 64). assert (RI := Z.rem_bound_pos I 64 ltac:(lia) ltac:(lia)).
set (J := (I ÷ 64)%Z) in *. set (K := Z.rem I 64) in *.
rewrite LSL in * by lia. rewrite Z.mul_1_l in *.
assert (PK := POW K 64%Z ltac:(lia)).
repeat match goal with |- context [map.Map.set ?m (shift W ?j) ?v (shift B ?k)] => rewrite (OTHER m (shift W j) v (shift B k)) by (apply APART; lia) end.
fold N C. fold R.
match goal with V : R = 0%Z \/ _ |- _ => destruct V as [V | V]; [left; exact V | ] end.
destruct (Z.eq_dec R 0) as [R0 | R0]; [left; exact R0 | right].
rewrite LSR in * by lia.
match goal with |- context [map.Map.set ?m (shift W J) ?v (shift W ?k)] => destruct (Z.eq_dec J k) as [JK | JK] end.
- (* in the last word, below the capacity *)
  rewrite <- JK in *. rewrite SAME.
  assert (KR : (0 <= K < R)%Z) by lia. assert (Z2 := OUT (2 ^ K)%Z R ltac:(lia) (POW K R KR)).
  rewrite ?(Z.mod_small (2 ^ K)) by lia. rewrite ?XOR by lia.
  rewrite ?Z.shiftr_lor, ?Z.shiftr_lxor, ?Z.shiftr_land.
  repeat match goal with V : Z.shiftr _ R = 0%Z |- _ => rewrite V; clear V end.
  rewrite ?Z.land_0_r, ?Z.land_0_l. reflexivity.
- (* in another word *)
  rewrite OTHER by (intro E; apply INJ in E; lia). assumption.
"""
CUT = r"""(* The last word, and the mask of its first R bits. *)
rewrite ?(Z.mod_small R) in * by lia. assert (R0 : (0 < R)%Z) by lia.
assert (PR := POW R 64%Z ltac:(lia)). assert (P1 : (0 < 2 ^ R)%Z) by (apply Z.pow_pos_nonneg; lia).
repeat match goal with |- context [lsl ?x ?n] => rewrite (LSL x n) by lia end. rewrite ?Z.mul_1_l.
rewrite ?(Z.mod_small (2 ^ R)) by lia.
repeat match goal with
| |- context [Z.land (?x mod 2 ^ ?w)%Z _] => replace (x mod 2 ^ w)%Z with (2 ^ R - 1)%Z by (rewrite Z.mod_small by lia; lia)
| |- context [shift W (?x mod 2 ^ ?w)%Z] => replace (x mod 2 ^ w)%Z with (N - 1)%Z in * by (rewrite Z.mod_small by lia; lia)
end.
repeat match goal with
| |- context [map.Map.set ?m (shift W ?j) ?v (shift B ?k)] => rewrite (OTHER m (shift W j) v (shift B k)) by (apply APART; lia)
| H : context [map.Map.set ?m (shift W ?j) ?v (shift B ?k)] |- _ => rewrite (OTHER m (shift W j) v (shift B k)) in H by (apply APART; lia)
end.
fold N C. fold R.
"""
CUT_PAD = MEMORY + NAMES + OPENED + CUT + r"""right. rewrite LSR by lia.
match goal with |- context [map.Map.set ?m (shift W ?j) ?v (shift W ?k)] => replace k with j by lia end.
rewrite SAME, Z.shiftr_land, OUT by lia. apply Z.land_0_l.
"""
CUT_BELOW = MEMORY + NAMES_BIT + OPENED + r"""(* One bit: its word, and its place there. *)
match goal with |- context [(?i ÷ 64)%Z] => set (I := i) in * end.
assert (QI := Z.quot_rem' I 64). assert (RI := Z.rem_bound_pos I 64 ltac:(lia) ltac:(lia)).
set (J := (I ÷ 64)%Z) in *. set (K := Z.rem I 64) in *. assert (PK := POW K 64%Z ltac:(lia)).
""" + CUT + r"""destruct (Z.eq_dec (N - 1) J) as [JK | JK].
- rewrite <- JK. rewrite SAME, Z.land_assoc.
  assert (KR : (0 <= K < R)%Z) by lia. assert (PKR := POW K R KR).
  replace (Z.land (2 ^ K) (2 ^ R - 1)) with (2 ^ K)%Z; [reflexivity | ].
  replace (2 ^ R - 1)%Z with (Z.ones R) by (rewrite Z.ones_equiv; lia).
  rewrite Z.land_ones by lia. symmetry. apply Z.mod_small. lia.
- rewrite OTHER by (intro E; apply INJ in E; lia). reflexivity.
"""
BOUND = r"""(* Bounds: what a cast, a mask and a shift leave. *)
assert (U16 : forall a, to_uint16 a = (a mod 2 ^ 16)%Z).
{ intro a. apply EXT. intros k Hk. destruct (Z.lt_ge_cases k 16) as [Hlt | Hge].
  - rewrite to_uint16_extraction_inf, !BT, Z.mod_pow2_bits_low by lia. reflexivity.
  - split; intro H.
    + exfalso. exact (to_uint16_extraction_sup (to_uint16 a) k Hge (is_to_uint16 a) H).
    + apply BT in H; [ | lia]. rewrite Z.mod_pow2_bits_high in H by lia. discriminate. }
assert (LANDB : forall a b, (0 <= a)%Z -> (0 <= b)%Z -> (0 <= Z.land a b <= a /\ Z.land a b <= b)%Z).
{ assert (L : forall a b, (0 <= a)%Z -> (0 <= Z.land a b <= a)%Z).
  { intros a b Ha. assert (N : (0 <= Z.land a b)%Z) by (apply Z.land_nonneg; left; exact Ha). split; [exact N | ].
    assert (E := Z.add_nocarry_lxor (Z.land a b) (Z.ldiff a b)). assert (D : (0 <= Z.ldiff a b)%Z) by (apply Z.ldiff_nonneg; left; exact Ha).
    assert (S : (Z.land a b + Z.ldiff a b = a)%Z).
    { rewrite E by (apply Z.bits_inj'; intros n Hn; rewrite !Z.land_spec, Z.ldiff_spec, Z.bits_0; destruct (Z.testbit a n), (Z.testbit b n); reflexivity).
      apply Z.bits_inj'. intros n Hn. rewrite Z.lxor_spec, Z.land_spec, Z.ldiff_spec. destruct (Z.testbit a n), (Z.testbit b n); reflexivity. }
    lia. }
  intros a b Ha Hb. split; [apply L; exact Ha | rewrite Z.land_comm; apply L; exact Hb]. }
assert (LOWER : forall w b, (0 <= w)%Z -> (Z.land (2 ^ w - 1) b = b mod 2 ^ w)%Z).
{ intros w b Hw. rewrite Z.land_comm. replace (2 ^ w - 1)%Z with (Z.ones w) by (rewrite Z.ones_equiv; lia). apply Z.land_ones. exact Hw. }
assert (L32 := fun b => LOWER 32%Z b ltac:(lia)). assert (L16 := fun b => LOWER 16%Z b ltac:(lia)). assert (L64 := fun b => LOWER 64%Z b ltac:(lia)).
intros. repeat match goal with v := _ |- _ => subst v end.
unfold is_uint64, is_uint32, is_uint16, is_uint8 in *.
repeat match goal with H : _ /\ _ |- _ => destruct H end.
rewrite ?LAND, ?U64, ?U32, ?U16.
change 4294967295%Z with (2 ^ 32 - 1)%Z. change 65535%Z with (2 ^ 16 - 1)%Z. change 18446744073709551615%Z with (2 ^ 64 - 1)%Z.
rewrite ?L32, ?L16, ?L64.
repeat match goal with |- context [lsl ?x ?n] => rewrite (LSL x n) by lia end.
repeat match goal with |- context [lsr ?x ?n] =>
  rewrite (LSR x n), (Z.shiftr_div_pow2 x n) by lia;
  assert (0 <= x / 2 ^ n)%Z by (apply Z.div_pos; lia);
  assert (x / 2 ^ n < 2 ^ (64 - n))%Z by (apply Z.div_lt_upper_bound; lia) end.
repeat match goal with |- context [(?x mod ?m)%Z] => rewrite (Z.mod_small x m) by lia end.
repeat match goal with |- context [(?x mod ?m)%Z] =>
  lazymatch goal with G : (0 <= x mod m < m)%Z |- _ => fail | _ => assert (0 <= x mod m < m)%Z by (apply Z.mod_pos_bound; lia) end end.
repeat match goal with |- context [Z.land ?a ?b] =>
  lazymatch goal with G : (0 <= Z.land a b <= a /\ Z.land a b <= b)%Z |- _ => fail | _ => assert (0 <= Z.land a b <= a /\ Z.land a b <= b)%Z by (apply LANDB; lia) end end.
repeat match goal with |- context [(?x mod ?m)%Z] => rewrite (Z.mod_small x m) by lia end.
repeat split; lia.
"""
MOVED = r"""(* The bytes that the call has copied, said of the same places by other names. *)
assert (SS : forall p i j, shift (shift p i) j = shift p (i + j)).
{ intros p i j. unfold shift. simpl. f_equal. lia. }
assert (NB : base null = 0%Z) by reflexivity.
intros. repeat match goal with v := _ |- _ => subst v end.
unfold P_algo_copied. intros k. intros.
repeat match goal with H : _ /\ _ |- _ => destruct H end.
unfold is_uint32, is_uint64 in *.
(* a place in an array that can be written is not NULL's *)
assert (THERE : forall p j, (0 < base p)%Z -> ~ (shift p j = null) /\ ~ (null = shift p j)).
{ intros p j Hp. split; intro E; apply (f_equal base) in E; rewrite NB in E; unfold shift in E; simpl in E; lia. }
repeat match goal with V : _ \/ valid_rw _ ?p ?n |- _ => destruct V as [V | V]; [exfalso; nia | ] end.
repeat match goal with V : valid_rw _ (shift ?p 0%Z) ?n |- _ =>
  let Q := fresh "Q" in assert (Q : (0 < n)%Z) by nia; unfold valid_rw in V; destruct (V Q) as [? [? ?]]; clear V Q end.
repeat match goal with V : (0 < base (shift ?p 0%Z))%Z |- _ => change (0 < base p)%Z in V; destruct (THERE p 0%Z V) end.
repeat match goal with
| H : ~ (shift ?p ?j = null) -> _ |- _ => specialize (H (proj1 (THERE p j ltac:(assumption))))
| H : ~ (null = shift ?p ?j) -> _ |- _ => specialize (H (proj2 (THERE p j ltac:(assumption))))
| H : (0 < ?n)%Z -> forall i, _ |- _ => specialize (H ltac:(nia))
end.
rewrite ?SS in *.
match goal with H : forall i : Z, (0 <= i)%Z -> (i < _)%Z -> ?m _ = ?n _ |- ?m _ = ?n _ =>
  let E := fresh "E" in assert (E := H k ltac:(lia) ltac:(lia)); rewrite ?SS in E;
  match type of E with ?m (shift _ ?f) = ?n (shift _ ?g) =>
    match goal with |- m (shift _ ?e) = n (shift _ ?h) =>
      replace e with f by ring; replace h with g by ring; exact E end end end.
"""


def proofs(first):
    """goal -> its proof, from "Require Import" to before "Qed."."""
    out = {k: first + RESTS + ALIGN + end for k, end in ENDS.items()}
    out.update({k: first + LOWEST + end for k, end in ENDS_LOWEST.items()})
    with open(WHOLE, encoding='utf-8') as f:
        proof = f.read().split('Proof.\n', 1)[1]
    whole = proof[proof.index('assert (P2 :'):proof.index('(* value << 8')]
    for goals in (x[5] for x in MORE):
        out.update({k: text if text is MOVED else whole + text for k, text in goals.items()})
    return out


FULL = '-I core/primitives -I core -I semantics -I data -I algo -I . -DCANON_NO_REQUIRE -DNDEBUG'
M4 = ('cortex_m4',)
BOTH = ('x86_64', 'cortex_m4')
# file, functions, preprocessing, more options, the models, and the goals with their proofs
MORE = (
    ('vmacros/vdrivers/bitset_verify.h', 'bitset_set,bitset_clear,bitset_toggle,bitset_clear_padding', FULL, [], BOTH,
     {**{f'bitset_{k}_live_ensures_3_part3': ONEBIT for k in ('set', 'clear', 'toggle')},
      'bitset_clear_padding_ensures_part1': CUT_PAD, 'bitset_clear_padding_ensures_below_part1': CUT_BELOW}),
    ('vmacros/vdrivers/hashmap_verify.h', 'hm_home', '-CC ' + FULL, [], (*BOTH, 'msp430_small'), {'hm_home_ensures': BOUND}),
    ('vmacros/vdrivers/hashmap_verify.h', 'hm_home', '-CC ' + FULL, [], ('cortex_m4', 'msp430_small'),
     {'hm_home_ensures_home': 'unfold L_hm_home_of in *.\n' + BOUND}),
    ('vmacros/vdrivers/random_verify.h', 'random_u32', '-CC ' + FULL, ['-warn-special-float', 'none'], BOTH,
     {'random_u32_assert_turn': BOUND, 'random_u32_assert_back': BOUND}),
    ('vmacros/vdrivers/crc_verify.h', 'crc_msb16_', '-CC ' + FULL, [], BOTH, {'crc_msb16_assert_rte_signed_overflow': BOUND}),
    ('vmacros/vdrivers/filter_verify.h', 'algo_filter', '-CC ' + FULL, [], M4, {'algo_filter_assert_moved_part1': MOVED}),
    ('vmacros/vdrivers/unique_verify.h', 'algo_unique', '-CC ' + FULL, [], M4, {'algo_unique_assert_moved_part1': MOVED}),
    ('vmacros/vdrivers/reverse_verify.h', 'algo_reverse', '-CC ' + FULL, [], M4,
     {'algo_reverse_assert_to_left': MOVED, 'algo_reverse_assert_to_right': MOVED}),
)
MORE_MODELS = (('x86_64', []), ('cortex_m4', ['-machdep', YAML % 'cortex_m4', '-enums', 'gcc-short-enums']),
               ('msp430_small', ['-machdep', YAML % 'msp430_small']))


def given(into, names=None):
    """The ten scripts, or those of names, before WP has put its goals in, written to into."""
    with open(BITS, encoding='utf-8') as f:
        bits = f.read()
    theory, out = bits[:bits.index(GOAL)], {}
    os.makedirs(into)
    for name, proof in proofs(derived(bits)).items():
        if name not in (names or (*ENDS, *ENDS_LOWEST)):
            continue
        # Lia alone where WP's memory is: ZArith has a shift of its own
        out[name] = (theory + GOAL + f'Theorem wp_goal : True.\nProof.\nRequire Import {"" if names else "ZArith "}Lia.\n'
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


def more(out):
    """The goals of MORE: what WP asks of Coq, and whether Coq takes the script."""
    out = os.path.abspath(out)
    os.makedirs(out, exist_ok=True)
    lib = os.path.join(subprocess.run(['why3', '--print-libdir'], capture_output=True, text=True,
                                      check=True).stdout.strip(), 'coq')
    with open(WHOLE, encoding='utf-8') as f:
        known = set(f.read().splitlines())
    ask = os.path.join(out, 'maps.v')
    with open(ask, 'w', encoding='utf-8') as f:
        f.write('Require Import BuiltIn.\nRequire map.Map.\nPrint map.Map.set.\nSearch map.Map.set.\n')
    print("Why3's maps, which WP's memory is made of:")
    print(subprocess.run(['coqtop', '-batch', '-R', lib, 'Why3', '-l', 'maps.v'], cwd=out, capture_output=True, text=True).stdout)
    counts, shown, theory = {}, set(), False
    for model, machdep in MORE_MODELS:
        for n, (path, functions, cpp, options, models, goals) in enumerate(MORE):
            if model not in models:
                continue
            session, report = os.path.join(out, f'session_{model}_{n}'), os.path.join(out, f'{model}-{n}.json')
            was = given(os.path.join(session, 'interactive'), tuple(goals))
            p = subprocess.run(['frama-c', '-wp', '-wp-rte', *machdep, *options, '-wp-model', 'Typed+Cast',
                                '-wp-prover', 'alt-ergo,z3,cvc5,coq', '-wp-interactive', 'update', '-wp-session', session,
                                '-wp-fct', functions, '-wp-timeout', '60', '-wp-split', '-wp-report-json', report,
                                f'-cpp-extra-args={cpp}', path], cwd=ROOT, capture_output=True, text=True, errors='replace')
            print(f'=== {model}: {path}: {functions}; exit status {p.returncode}')
            said = re.search(r'^\[wp\] Proved goals: +(\d+) / (\d+).*(?:\n  .*)*', p.stdout, re.M)
            print(said[0] if said else '\n'.join((p.stdout + p.stderr).splitlines()[-25:]))
            print('\n'.join(x for x in p.stdout.splitlines()
                            if re.match(r'\[wp\] \[(?:Timeout|Unknown|Failed|Failure|Invalid|Stepout)\]', x)))
            found = agreement.load(report)[0] if os.path.exists(report) else {}
            for name, text in was.items():
                with open(os.path.join(session, 'interactive', f'{name}.v'), encoding='utf-8') as f:
                    now = f.read()
                proved, by = found.get(f'typed_cast_{name}', (False, {}))
                if now == text:
                    counts[model, name] = 'WP gave it no goal'
                    print(f'-- {model}: {name}: WP has put no goal into its script; '
                          f'{"proved by " + ", ".join(sorted(by)) if proved else "not proved, or not there"}')
                    continue
                at = os.path.join(out, f'{model}_{name}.v')
                with open(at, 'w', encoding='utf-8') as f:
                    f.write(now)
                taken, foreign, last = coq(at, lib)
                counts[model, name] = 'taken' if taken and not foreign and proved else 'not taken'
                print(f'-- {model}: {name}: {counts[model, name]}; WP counts it {"proved" if proved else "not proved"}'
                      + (f'; it rests on {", ".join(foreign)} besides' if foreign else ''))
                if stated(now) not in shown:
                    shown.add(stated(now))
                    print('\n'.join('   ' + x for x in stated(now).splitlines()))
                if not taken:
                    print('\n'.join('   | ' + x for x in last))
                if not theory and 'Inductive addr' in now:
                    theory = True
                    print("   WP's memory, and the predicates, as this script has them:\n"
                          + '\n'.join('   : ' + x for x in now[:now.index(GOAL)].splitlines() if x and x not in known))
    good = sum(v == 'taken' for v in counts.values())
    line = f'{good} of {len(counts)} scripts taken: ' + '; '.join(
        f'{m} {sum(v == "taken" for (x, _), v in counts.items() if x == m)} of {sum(x == m for x, _ in counts)}'
        for m, _ in MORE_MODELS) + ''.join(f'; {m} {k} {v}' for (m, k), v in counts.items() if v != 'taken')
    print(f'masks.py more: {line}')
    print(f'::notice title=more masks in Coq::{line}')
    return min(len(counts) - good, 125)


if __name__ == '__main__':
    if len(sys.argv) not in (2, 3) or sys.argv[2:] not in ([], ['more']):
        sys.exit(__doc__)
    sys.exit(more(sys.argv[1]) if sys.argv[2:] else main(sys.argv[1]))
