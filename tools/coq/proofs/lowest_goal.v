(* The goal: one step, from what the step before it left, or from the value. *)
intros. repeat match goal with v := _ |- _ => subst v end. unfold is_uint32 in *. rewrite ?LAND in *.
assert (DL : forall x v d w, P_bits_low_from x v d w -> (0 <= d /\ d + w <= 64)%Z) by (unfold P_bits_low_from; intros; lia).
match goal with
| |- P_bits_low_from ?x (lsr ?v ?w) ?e ?w =>
  first [ match goal with H : P_bits_low_from x v ?d ?u |- _ =>
            assert (D := DL x v d u H); replace e with (d + w)%Z by (rewrite ?U32, ?Z.mod_small; lia);
            apply LT; [lia | exact H | ] end
        | replace e with (0 + w)%Z by reflexivity; apply LT; [lia | apply L0; assumption | ] ];
  first [ assumption | rewrite Z.land_comm; assumption ]
| |- P_bits_low_from ?x ?v ?d ?w =>
  apply LN; [lia | first [ assumption | apply L0; assumption ] | first [ assumption | rewrite Z.land_comm; assumption ] ]
end.
