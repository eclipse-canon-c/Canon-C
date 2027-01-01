(* The code's four steps on such lists, and a number as the list of its bits, whose sum counts them. *)
assert (FIRST : forall n l, length l = (2 * n)%nat -> Forall (fun d => 0 <= d < 2 ^ 1)%Z l ->
          (VAL (2 ^ 1) l - Z.land (VAL (2 ^ 1) l / 2 ^ 1) (MASK 1 n) = VAL (2 ^ 1 * 2 ^ 1) (pairs l))%Z).
{ induction n as [ | n IH]; intros l Hl H.
  - destruct l; [reflexivity | discriminate].
  - destruct l as [ | a [ | b r]]; [discriminate | simpl in Hl; lia | ].
    inversion H as [ | ? ? Ha H']; subst. inversion H' as [ | ? ? Hb H'']; subst.
    assert (Hr : length r = (2 * n)%nat) by (simpl in Hl; lia). specialize (IH r Hr H'').
    change (VAL (2 ^ 1)%Z (a :: b :: r)) with (a + 2 ^ 1 * (b + 2 ^ 1 * VAL (2 ^ 1)%Z r))%Z.
    change (MASK 1%Z (S n)) with ((2 ^ 1 - 1) + (2 ^ 1 * 2 ^ 1) * MASK 1%Z n)%Z.
    change (VAL (2 ^ 1 * 2 ^ 1)%Z (pairs (a :: b :: r))) with ((a + b) + (2 ^ 1 * 2 ^ 1) * VAL (2 ^ 1 * 2 ^ 1)%Z (pairs r))%Z.
    set (V := VAL (2 ^ 1)%Z r) in *. set (M := MASK 1%Z n) in *. rewrite <- IH.
    assert (K1 : (0 <= 1)%Z) by lia.
    replace ((2 ^ 1 - 1) + (2 ^ 1 * 2 ^ 1) * M)%Z with ((2 ^ 1 - 1) + 2 ^ 1 * (2 ^ 1 * M))%Z by ring.
    rewrite (proj2 (DIG 1%Z a (b + 2 ^ 1 * V)%Z K1 Ha)), (M1 1%Z) by assumption.
    rewrite (proj1 (DIG 1%Z b V K1 Hb)), (proj2 (DIG 1%Z b V K1 Hb)), (M0 1%Z) by assumption. ring. }
assert (NEXT : forall k n l, (0 <= k)%Z -> length l = (2 * n)%nat -> Forall (fun d => 0 <= d /\ 2 * d < 2 ^ k)%Z l ->
          (Z.land (VAL (2 ^ k) l + VAL (2 ^ k) l / 2 ^ k) (MASK k n) = VAL (2 ^ k * 2 ^ k) (pairs l))%Z).
{ intros k n l Hk. assert (Pk := PP k Hk). revert l. induction n as [ | n IH]; intros l Hl H.
  - destruct l; [ | discriminate]. change (MASK k 0%nat) with 0%Z. rewrite Z.land_0_r. reflexivity.
  - destruct l as [ | a [ | b r]]; [discriminate | simpl in Hl; lia | ].
    inversion H as [ | ? ? Ha H']; subst. inversion H' as [ | ? ? Hb H'']; subst.
    assert (Hr : length r = (2 * n)%nat) by (simpl in Hl; lia). specialize (IH r Hr H'').
    assert (C : exists c W, VAL (2 ^ k)%Z r = (c + 2 ^ k * W)%Z /\ (0 <= c /\ 2 * c < 2 ^ k)%Z).
    { destruct r as [ | c r']; [exists 0%Z, 0%Z; split; [change (VAL (2 ^ k)%Z nil) with 0%Z; ring | lia] | ].
      inversion H'' as [ | ? ? Hc ?]; subst. exists c, (VAL (2 ^ k)%Z r'). split; [reflexivity | exact Hc]. }
    destruct C as [c [W' [EV Hc]]].
    change (VAL (2 ^ k)%Z (a :: b :: r)) with (a + 2 ^ k * (b + 2 ^ k * VAL (2 ^ k)%Z r))%Z.
    change (MASK k (S n)) with ((2 ^ k - 1) + (2 ^ k * 2 ^ k) * MASK k n)%Z.
    change (VAL (2 ^ k * 2 ^ k)%Z (pairs (a :: b :: r))) with ((a + b) + (2 ^ k * 2 ^ k) * VAL (2 ^ k * 2 ^ k)%Z (pairs r))%Z.
    set (V := VAL (2 ^ k)%Z r) in *. set (M := MASK k n) in *. rewrite <- IH.
    replace ((2 ^ k - 1) + (2 ^ k * 2 ^ k) * M)%Z with ((2 ^ k - 1) + 2 ^ k * (2 ^ k * M))%Z by ring.
    rewrite (proj2 (DIG k a (b + 2 ^ k * V)%Z Hk ltac:(lia))).
    replace (a + 2 ^ k * (b + 2 ^ k * V) + (b + 2 ^ k * V))%Z with ((a + b) + 2 ^ k * (b + V + 2 ^ k * V))%Z by ring.
    assert (EQ : (V / 2 ^ k = W')%Z) by (rewrite EV; exact (proj2 (DIG k c W' Hk ltac:(lia)))).
    assert (EC : ((b + V + 2 ^ k * V) / 2 ^ k = V + V / 2 ^ k)%Z).
    { rewrite EQ. rewrite EV at 1. replace (b + (c + 2 ^ k * W') + 2 ^ k * V)%Z with ((b + c) + 2 ^ k * (V + W'))%Z by ring.
      exact (proj2 (DIG k (b + c)%Z (V + W')%Z Hk ltac:(lia))). }
    rewrite (M1 k) by assumption. rewrite (proj1 (DIG k (a + b)%Z (b + V + 2 ^ k * V)%Z Hk ltac:(lia))), (proj2 (DIG k (a + b)%Z (b + V + 2 ^ k * V)%Z Hk ltac:(lia))).
    rewrite (M0 k) by assumption. rewrite EC. ring. }
assert (BOUND2 : forall B c l, (1 < B)%Z -> Forall (fun d => 0 <= d <= c)%Z l -> (0 <= VAL B l /\ VAL B l * (B - 1) <= c * (B ^ Z.of_nat (length l) - 1))%Z).
{ intros B c l HB H. induction H as [ | a r Ha Hr IH]; [change (VAL B nil) with 0%Z; simpl; lia | ].
  change (VAL B (a :: r)) with (a + B * VAL B r)%Z. change (length (a :: r)) with (S (length r)).
  rewrite Nat2Z.inj_succ, Z.pow_succ_r by lia. nia. }
(* The bits of a number, and the sum of them. *)
pose (BITS := fun (x : Z) (s n : nat) => map (fun i => Z.b2z (Z.testbit x (Z.of_nat i))) (seq s n)).
assert (WHOLEBITS : forall x n s, (0 <= x)%Z -> VAL 2%Z (BITS x s n) = ((x / 2 ^ Z.of_nat s) mod 2 ^ Z.of_nat n)%Z).
{ intros x n. induction n as [ | n IH]; intros s Hx.
  - change (VAL 2%Z (BITS x s 0)) with 0%Z. rewrite Z.pow_0_r, Z.mod_1_r. reflexivity.
  - change (VAL 2%Z (BITS x s (S n))) with (Z.b2z (Z.testbit x (Z.of_nat s)) + 2 * VAL 2%Z (BITS x (S s) n))%Z. rewrite IH by assumption.
    rewrite !Nat2Z.inj_succ. rewrite !Z.pow_succ_r by lia. assert (P1 := PP (Z.of_nat s) ltac:(lia)). assert (P3 := PP (Z.of_nat n) ltac:(lia)).
    rewrite (Z.mul_comm 2 (2 ^ Z.of_nat s)), <- Z.div_div by lia. rewrite Z.testbit_spec' by lia.
    set (y := (x / 2 ^ Z.of_nat s)%Z). rewrite (Z.rem_mul_r y 2 (2 ^ Z.of_nat n)) by lia. ring. }
assert (ALLBITS : forall x n s, Forall (fun d => 0 <= d < 2 ^ 1)%Z (BITS x s n)).
{ intros x n. induction n as [ | n IH]; intro s; [constructor | ].
  change (BITS x s (S n)) with (Z.b2z (Z.testbit x (Z.of_nat s)) :: BITS x (S s) n). constructor; [destruct (Z.testbit x (Z.of_nat s)); simpl; lia | apply IH]. }
assert (SUMAPP : forall l r, SUM (l ++ r) = (SUM l + SUM r)%Z).
{ intros l r. induction l as [ | a l IH]; [reflexivity | ]. change (SUM ((a :: l) ++ r)) with (a + SUM (l ++ r))%Z. change (SUM (a :: l)) with (a + SUM l)%Z. rewrite IH. ring. }
