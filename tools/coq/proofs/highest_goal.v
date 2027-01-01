(* The goal: one step, from what the step before it left, or from the value. *)
intros. repeat match goal with v := _ |- _ => subst v end. unfold is_uint32 in *. rewrite ?LAND in *.
assert (DH : forall x v d w, P_bits_high_from x v d w -> (0 <= d /\ d + w <= 64)%Z) by (unfold P_bits_high_from; intros; lia).
match goal with
| |- P_bits_high_from ?x (to_uint64 (lsl ?v ?w)) ?e ?w =>
  first [ match goal with H : P_bits_high_from x v ?d ?u |- _ =>
            assert (D := DH x v d u H); replace e with (d + w)%Z by (rewrite ?U32, ?Z.mod_small; lia);
            apply HT; [lia | exact H | ] end
        | replace e with (0 + w)%Z by reflexivity; apply HT; [lia | apply H0; assumption | ] ];
  first [ assumption | rewrite Z.land_comm; assumption ]
| |- P_bits_high_from ?x ?v ?d ?w =>
  apply HN; [lia | first [ assumption | apply H0; assumption ] | first [ assumption | rewrite Z.land_comm; assumption ] ]
end.
