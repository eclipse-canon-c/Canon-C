(* A bit of a number, and whether a number has a bit under a mask. *)
assert (SET : forall x k, (0 <= k)%Z -> (~ land x (lsl 1 k) = 0%Z <-> Z.testbit x k = true)).
{ intros x k Hk. rewrite bit_test_extraction by exact Hk. apply BT. exact Hk. }
assert (CLEAR : forall x k, (0 <= k)%Z -> (~ ~ land x (lsl 1 k) = 0%Z <-> Z.testbit x k = false)).
{ intros x k Hk. rewrite SET by exact Hk. destruct (Z.testbit x k); intuition congruence. }
assert (ANY : forall v m, (0 <= m)%Z -> Z.land v m <> 0%Z ->
          exists k, (0 <= k)%Z /\ Z.testbit v k = true /\ Z.testbit m k = true).
{ intros v m Hm H. assert (N : (0 <= Z.land v m)%Z) by (apply Z.land_nonneg; right; exact Hm).
  exists (Z.log2 (Z.land v m)). split; [apply Z.log2_nonneg | ].
  apply Bool.andb_true_iff. rewrite <- Z.land_spec. apply Z.bit_log2. lia. }
assert (SOME : forall v m k, Z.testbit v k = true -> Z.testbit m k = true -> Z.land v m <> 0%Z).
{ intros v m k H1 H2 E. assert (B := f_equal (fun t => Z.testbit t k) E). cbv beta in B.
  rewrite Z.land_spec, H1, H2, Z.bits_0 in B. discriminate. }
assert (NONE : forall v m k, Z.land v m = 0%Z -> Z.testbit m k = true -> Z.testbit v k = false).
{ intros v m k E H. destruct (Z.testbit v k) eqn:B; [ | reflexivity]. exfalso. exact (SOME v m k B H E). }
(* The masks of the w lowest bits and of the w highest of 64. *)
assert (LOWEST : forall w k, (0 <= w)%Z -> (0 <= k)%Z -> Z.testbit (2 ^ w - 1) k = (k <? w)%Z).
{ intros w k Hw Hk. replace (2 ^ w - 1)%Z with (Z.ones w) by (rewrite Z.ones_equiv; lia).
  destruct (Z.ltb_spec k w) as [L | L]; [apply Z.ones_spec_low | apply Z.ones_spec_high]; lia. }
assert (HIGHEST : forall w k, (0 <= w <= 64)%Z -> (0 <= k)%Z ->
          Z.testbit ((2 ^ w - 1) * 2 ^ (64 - w)) k = ((64 - w <=? k) && (k <? 64))%Z%bool).
{ intros w k Hw Hk. rewrite Z.mul_pow2_bits by lia. destruct (Z.leb_spec (64 - w) k) as [L | L].
  - rewrite LOWEST by lia. rewrite Bool.andb_true_l. destruct (Z.ltb_spec (k - (64 - w)) w), (Z.ltb_spec k 64); lia || reflexivity.
  - rewrite Z.testbit_neg_r by lia. reflexivity. }
