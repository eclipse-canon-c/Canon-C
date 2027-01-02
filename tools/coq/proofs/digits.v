(* A number as the list of its digits, the lowest first, and a list with its digits added two by two. *)
Require Import Coq.Lists.List.
pose (VAL := fun (B : Z) (l : list Z) => fold_right (fun d a => (d + B * a)%Z) 0%Z l).
pose (SUM := fun (l : list Z) => fold_right Z.add 0%Z l).
pose (pairs := fix pairs (l : list Z) : list Z := match l with cons a (cons b r) => cons (a + b)%Z (pairs r) | _ => nil end).
assert (TWO : forall P : list Z -> Prop, P nil -> (forall a b r, P r -> P (cons a (cons b r))) ->
          forall n l, length l = (2 * n)%nat -> P l).
{ intros P Q0 Q2. induction n as [ | n IH]; intros l Hl.
  - destruct l; [exact Q0 | discriminate].
  - destruct l as [ | a [ | b r]]; [discriminate | simpl in Hl; lia | ]. apply Q2, IH. simpl in Hl. lia. }
assert (MANY : forall n l, length l = (2 * n)%nat -> length (pairs l) = n).
{ induction n as [ | n IH]; intros l Hl.
  - destruct l; [reflexivity | discriminate].
  - destruct l as [ | a [ | b r]]; [discriminate | simpl in Hl; lia | ]. simpl. f_equal. apply IH. simpl in Hl. lia. }
assert (LESS : forall c n l, length l = (2 * n)%nat -> Forall (fun d => 0 <= d <= c)%Z l -> Forall (fun d => 0 <= d <= 2 * c)%Z (pairs l)).
{ intros c n l Hl. revert n l Hl. apply (TWO (fun l => Forall (fun d => 0 <= d <= c)%Z l -> Forall (fun d => 0 <= d <= 2 * c)%Z (pairs l))).
  - intros _. constructor.
  - intros a b r IH H. inversion H as [ | ? ? Ha H']; subst. inversion H' as [ | ? ? Hb H'']; subst.
    change (pairs (a :: b :: r)) with ((a + b)%Z :: pairs r). constructor; [lia | apply IH; exact H'']. }
assert (SAMESUM : forall n l, length l = (2 * n)%nat -> SUM (pairs l) = SUM l).
{ apply (TWO (fun l => SUM (pairs l) = SUM l)); [reflexivity | ]. intros a b r IH.
  change (pairs (a :: b :: r)) with ((a + b)%Z :: pairs r). change (SUM ((a + b)%Z :: pairs r)) with (a + b + SUM (pairs r))%Z.
  change (SUM (a :: b :: r)) with (a + (b + SUM r))%Z. rewrite IH. lia. }
(* What a mask leaves of a number, its lowest k bits apart. *)
assert (PP : forall k, (0 <= k)%Z -> (0 < 2 ^ k)%Z) by (intros k Hk; apply Z.pow_pos_nonneg; lia).
assert (M0 : forall k v m, (0 <= k)%Z -> Z.land v (2 ^ k * m) = (2 ^ k * Z.land (v / 2 ^ k) m)%Z).
{ intros k v m Hk. apply Z.bits_inj'. intros n Hn. rewrite Z.land_spec, !(Z.mul_comm (2 ^ k)), !Z.mul_pow2_bits by assumption.
  rewrite Z.land_spec. destruct (Z.lt_ge_cases n k) as [L | L].
  - rewrite !(Z.testbit_neg_r _ (n - k)) by lia. rewrite Bool.andb_false_r. reflexivity.
  - rewrite Z.div_pow2_bits by lia. replace (n - k + k)%Z with n by lia. reflexivity. }
assert (M1 : forall k v m, (0 <= k)%Z -> Z.land v ((2 ^ k - 1) + 2 ^ k * m) = (v mod 2 ^ k + 2 ^ k * Z.land (v / 2 ^ k) m)%Z).
{ intros k v m Hk. assert (Pk := PP k Hk). assert (Bk := Z.mod_pos_bound v (2 ^ k) Pk).
  assert (DB : forall d a n, (0 <= d < 2 ^ k)%Z -> (0 <= n)%Z -> Z.testbit (d + 2 ^ k * a) n = if (n <? k)%Z then Z.testbit d n else Z.testbit a (n - k)).
  { intros d a n Hd Hn. replace (d + 2 ^ k * a)%Z with (d + a * 2 ^ k)%Z by ring. destruct (Z.ltb_spec n k) as [L | L].
    - rewrite <- (Z.mod_pow2_bits_low (d + a * 2 ^ k) k n) by lia. rewrite Z.mod_add by lia. rewrite Z.mod_small by lia. reflexivity.
    - replace n with (n - k + k)%Z at 1 by lia. rewrite <- Z.div_pow2_bits by lia. rewrite Z.div_add by lia. rewrite Z.div_small by lia. reflexivity. }
  apply Z.bits_inj'. intros n Hn. rewrite Z.land_spec, !DB by lia. destruct (Z.ltb_spec n k) as [L | L].
  - rewrite Z.mod_pow2_bits_low by lia. replace (2 ^ k - 1)%Z with (Z.ones k) by (rewrite Z.ones_equiv; lia).
    rewrite Z.ones_spec_low by lia. apply Bool.andb_true_r.
  - rewrite Z.land_spec, Z.div_pow2_bits by lia. replace (n - k + k)%Z with n by lia. reflexivity. }
assert (DIG : forall k d a, (0 <= k)%Z -> (0 <= d < 2 ^ k)%Z -> ((d + 2 ^ k * a) mod 2 ^ k = d /\ (d + 2 ^ k * a) / 2 ^ k = a)%Z).
{ intros k d a Hk Hd. assert (Pk := PP k Hk). replace (d + 2 ^ k * a)%Z with (d + a * 2 ^ k)%Z by ring. split.
  - rewrite Z.mod_add by lia. apply Z.mod_small. exact Hd.
  - rewrite Z.div_add by lia. rewrite Z.div_small by lia. reflexivity. }
(* A mask of every other digit, and the three steps that add the digits two by two. *)
pose (MASK := fun (k : Z) (n : nat) => VAL (2 ^ k * 2 ^ k)%Z (repeat (2 ^ k - 1)%Z n)).
assert (EVEN : forall k n l, (0 <= k)%Z -> length l = (2 * n)%nat -> Forall (fun d => 0 <= d < 2 ^ k)%Z l ->
          (Z.land (VAL (2 ^ k) l) (MASK k n) + Z.land (VAL (2 ^ k) l / 2 ^ k) (MASK k n) = VAL (2 ^ k * 2 ^ k) (pairs l))%Z).
{ intros k n l Hk. assert (Pk := PP k Hk). revert l. induction n as [ | n IH]; intros l Hl H.
  - destruct l; [ | discriminate]. change (MASK k 0%nat) with 0%Z. change (VAL (2 ^ k)%Z nil) with 0%Z.
    change (VAL (2 ^ k * 2 ^ k)%Z (pairs nil)) with 0%Z. rewrite !Z.land_0_r. reflexivity.
  - destruct l as [ | a [ | b r]]; [discriminate | simpl in Hl; lia | ].
    inversion H as [ | ? ? Ha H']; subst. inversion H' as [ | ? ? Hb H'']; subst.
    assert (Hr : length r = (2 * n)%nat) by (simpl in Hl; lia). specialize (IH r Hr H'').
    change (VAL (2 ^ k)%Z (a :: b :: r)) with (a + 2 ^ k * (b + 2 ^ k * VAL (2 ^ k)%Z r))%Z.
    change (MASK k (S n)) with ((2 ^ k - 1) + (2 ^ k * 2 ^ k) * MASK k n)%Z.
    change (VAL (2 ^ k * 2 ^ k)%Z (pairs (a :: b :: r))) with ((a + b) + (2 ^ k * 2 ^ k) * VAL (2 ^ k * 2 ^ k)%Z (pairs r))%Z.
    set (V := VAL (2 ^ k)%Z r) in *. set (M := MASK k n) in *. rewrite <- IH.
    replace ((2 ^ k - 1) + (2 ^ k * 2 ^ k) * M)%Z with ((2 ^ k - 1) + 2 ^ k * (2 ^ k * M))%Z by ring.
    rewrite (proj2 (DIG k a (b + 2 ^ k * V)%Z Hk Ha)). rewrite !(M1 k) by assumption.
    rewrite (proj1 (DIG k a (b + 2 ^ k * V)%Z Hk Ha)), (proj2 (DIG k a (b + 2 ^ k * V)%Z Hk Ha)).
    rewrite (proj1 (DIG k b V Hk Hb)), (proj2 (DIG k b V Hk Hb)). rewrite !(M0 k) by assumption.
    rewrite (proj2 (DIG k b V Hk Hb)). ring. }
