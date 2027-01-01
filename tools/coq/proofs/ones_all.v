(* As many ones as bits, and then every bit is one. *)
unfold P_bitset_bit_set in *.
match goal with |- _ <-> ?c = ONES ?c => set (C := c) in * end.
assert (MOST : forall n, (0 <= n)%Z -> (ONES n <= n)%Z).
{ apply natlike_ind; [rewrite ZERO; lia | ]. intros n Hn IH. destruct (STEP n Hn) as [S0 S1]. replace (Z.succ n) with (n + 1)%Z by lia.
  match type of S0 with ?u = _ -> _ => destruct (Z.eq_dec u 0) as [Z0 | Z1] end; [rewrite (S0 Z0) | rewrite (S1 Z1)]; lia. }
assert (EACH : forall n, (0 <= n)%Z -> ONES n = n <->
          forall i, (0 <= i)%Z -> (i < n)%Z -> ONES (i + 1)%Z = (ONES i + 1)%Z).
{ apply (natlike_ind (fun n => ONES n = n <-> forall i, (0 <= i)%Z -> (i < n)%Z -> ONES (i + 1)%Z = (ONES i + 1)%Z)).
  - split; [intros _ i; lia | intros _; exact ZERO].
  - intros n Hn IH. assert (M := MOST n Hn). destruct (STEP n Hn) as [S0 S1]. replace (Z.succ n) with (n + 1)%Z by lia.
    assert (T : (ONES (n + 1) = ONES n \/ ONES (n + 1) = ONES n + 1)%Z) by
      (match type of S0 with ?u = _ -> _ => destruct (Z.eq_dec u 0) as [Z0 | Z1] end; [left; exact (S0 Z0) | right; exact (S1 Z1)]).
    split.
    + intros E i Hi Li. assert (En : ONES n = n) by lia. destruct (Z.eq_dec i n) as [-> | Ne]; [lia | apply IH; lia || assumption].
    + intros A. assert (En : ONES n = n) by (apply IH; intros i Hi Li; apply A; lia). rewrite (A n) by lia. lia. }
assert (Cn : (0 <= C)%Z) by (match goal with U : is_uint64 C |- _ => exact (proj1 U) | U : is_uint32 C |- _ => exact (proj1 U) end).
split.
- intros A. symmetry. apply EACH; [exact Cn | ]. intros i Hi Li. apply (STEP i Hi). apply A; assumption.
- intros E i Hi Li. symmetry in E. assert (A := proj1 (EACH C Cn) E i Hi Li). destruct (STEP i Hi) as [S0 _]. intro Z0. rewrite (S0 Z0) in A. lia.
