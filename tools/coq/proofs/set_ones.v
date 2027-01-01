(* One bit more: how many of the first n + 1 bits of a set are ones. *)
intros. repeat match goal with v := _ |- _ => subst v end.
match goal with |- context [L_bitset_ones ?p ?m ?b] => set (ONES := L_bitset_ones p m b) in *;
  assert (STEP : forall n, (0 <= n)%Z ->
            ((land (lsl 1 (Z.rem n 64)) (m (shift (p (shift b 0%Z)) (n ÷ 64))) = 0%Z -> ONES (n + 1)%Z = ONES n) /\
             (land (lsl 1 (Z.rem n 64)) (m (shift (p (shift b 0%Z)) (n ÷ 64))) <> 0%Z -> ONES (n + 1)%Z = ONES n + 1)%Z));
  [ intros n Hn; destruct (L_bitset_ones_def p m b (n + 1)) as [_ D]; cbv zeta in D; fold ONES in D;
    assert (E : (Z.opp 1 + (n + 1))%Z = n) by lia; rewrite ?E in D; clear E;
    destruct (D ltac:(lia)) as [D0 D1]; split; intro HZ; [rewrite (D0 HZ) | rewrite (D1 HZ)]; lia
  | assert (ZERO : ONES 0%Z = 0%Z) by (destruct (L_bitset_ones_def p m b 0) as [D _]; cbv zeta in D; exact (D ltac:(lia))) ]
end.
