(* No more ones than bits. *)
match goal with |- (ONES ?c <= ?c)%Z => set (C := c) in * end.
assert (MOST : forall n, (0 <= n)%Z -> (ONES n <= n)%Z).
{ apply natlike_ind; [rewrite ZERO; lia | ]. intros n Hn IH. destruct (STEP n Hn) as [S0 S1]. replace (Z.succ n) with (n + 1)%Z by lia.
  match type of S0 with ?u = _ -> _ => destruct (Z.eq_dec u 0) as [Z0 | Z1] end; [rewrite (S0 Z0) | rewrite (S1 Z1)]; lia. }
apply MOST. match goal with U : is_uint64 C |- _ => exact (proj1 U) | U : is_uint32 C |- _ => exact (proj1 U) end.
