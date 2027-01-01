(* The four steps of the code, on the list of the value's 64 bits. *)
assert (EIGHT : forall a b c d e f g h, Forall (fun t => 0 <= t <= 8)%Z (a :: b :: c :: d :: e :: f :: g :: h :: nil) ->
          (((VAL 256 (a :: b :: c :: d :: e :: f :: g :: h :: nil) * 72340172838076673) mod 2 ^ 64) / 2 ^ 56 = a + (b + (c + (d + (e + (f + (g + (h + 0))))))))%Z).
{ intros a b c d e f g h H. repeat match goal with V : Forall _ (_ :: _) |- _ => inversion V; clear V; subst end.
  change (VAL 256%Z (a :: b :: c :: d :: e :: f :: g :: h :: nil)) with (a + 256 * (b + 256 * (c + 256 * (d + 256 * (e + 256 * (f + 256 * (g + 256 * (h + 256 * 0))))))))%Z.
  set (S := (a + (b + (c + (d + (e + (f + (g + (h + 0))))))))%Z).
  set (L := (a + 256 * (a + b) + 65536 * (a + b + c) + 16777216 * (a + b + c + d) + 4294967296 * (a + b + c + d + e)
             + 1099511627776 * (a + b + c + d + e + f) + 281474976710656 * (a + b + c + d + e + f + g))%Z).
  set (U := (b + c + d + e + f + g + h + 256 * (c + d + e + f + g + h) + 65536 * (d + e + f + g + h) + 16777216 * (e + f + g + h)
             + 4294967296 * (f + g + h) + 1099511627776 * (g + h) + 281474976710656 * h)%Z).
  match goal with |- ((?t mod _) / _ = _)%Z => replace t with ((L + 2 ^ 56 * S) + U * 2 ^ 64)%Z by (unfold L, S, U; ring) end.
  rewrite Z.mod_add by lia. rewrite Z.mod_small by (unfold L, S; lia).
  replace (L + 2 ^ 56 * S)%Z with (L + S * 2 ^ 56)%Z by ring. rewrite Z.div_add by lia. rewrite Z.div_small by (unfold L; lia). reflexivity. }
intros. repeat match goal with v := _ : Z |- _ => subst v end. unfold is_uint64 in *. rewrite ?LAND in *.
match goal with |- context [lsr ?x 1%Z] => set (X := x) in * end.
set (l := BITS X 0 64) in *.
assert (L0 : length l = (2 * 32)%nat) by (unfold l, BITS; rewrite map_length, seq_length; reflexivity).
assert (F0 : Forall (fun d => 0 <= d < 2 ^ 1)%Z l) by exact (ALLBITS X 64%nat 0%nat).
assert (EX : VAL (2 ^ 1)%Z l = X).
{ change (2 ^ 1)%Z with 2%Z. unfold l. rewrite WHOLEBITS by lia. change (2 ^ Z.of_nat 0)%Z with 1%Z. rewrite Z.div_1_r. apply Z.mod_small. change (2 ^ Z.of_nat 64)%Z with 18446744073709551616%Z. lia. }
assert (F0' : Forall (fun d => 0 <= d <= 1)%Z l) by (eapply Forall_impl; [ | exact F0]; intros d Hd; cbv beta in *; change (2 ^ 1)%Z with 2%Z in Hd; lia).
set (p1 := pairs l) in *. assert (L1 : length p1 = (2 * 16)%nat) by exact (MANY 32%nat l L0). assert (F1 := LESS 1%Z 32%nat l L0 F0'). fold p1 in F1.
set (p2 := pairs p1) in *. assert (L2 : length p2 = (2 * 8)%nat) by exact (MANY 16%nat p1 L1). assert (F2 := LESS _ 16%nat p1 L1 F1). fold p2 in F2.
set (p3 := pairs p2) in *. assert (L3 : length p3 = 8%nat) by exact (MANY 8%nat p2 L2). assert (F3 := LESS _ 8%nat p2 L2 F2). fold p3 in F3.
assert (S0 : SUM l = SUM p3) by (unfold p3, p2, p1; rewrite (SAMESUM 8%nat), (SAMESUM 16%nat), (SAMESUM 32%nat) by assumption; reflexivity).
(* the pairs *)
assert (E1 : (X - Z.land (X / 2 ^ 1) 6148914691236517205 = VAL (2 ^ 2) p1)%Z) by (rewrite <- EX; exact (FIRST 32%nat l L0 F0)).
assert (B1 := BOUND2 (2 ^ 2)%Z 2%Z p1 ltac:(lia) F1). rewrite L1 in B1. change (2 ^ 2 - 1)%Z with 3%Z in B1. change ((2 ^ 2) ^ Z.of_nat (2 * 16))%Z with 18446744073709551616%Z in B1.
assert (E2 : (Z.land (VAL (2 ^ 2) p1) 3689348814741910323 + Z.land (VAL (2 ^ 2) p1 / 2 ^ 2) 3689348814741910323 = VAL (2 ^ 4) p2)%Z).
{ apply (EVEN 2%Z 16%nat p1 ltac:(lia) L1). eapply Forall_impl; [ | exact F1]. intros d Hd. cbv beta in *. change (2 ^ 2)%Z with 4%Z. lia. }
assert (B2 := BOUND2 (2 ^ 4)%Z 4%Z p2 ltac:(lia) F2). rewrite L2 in B2. change (2 ^ 4 - 1)%Z with 15%Z in B2. change ((2 ^ 4) ^ Z.of_nat (2 * 8))%Z with 18446744073709551616%Z in B2.
assert (E3 : (Z.land (VAL (2 ^ 4) p2 + VAL (2 ^ 4) p2 / 2 ^ 4) 1085102592571150095 = VAL (2 ^ 8) p3)%Z).
{ apply (NEXT 4%Z 8%nat p2 ltac:(lia) L2). eapply Forall_impl; [ | exact F2]. intros d Hd. cbv beta in *. change (2 ^ 4)%Z with 16%Z. lia. }
assert (E4 : (((VAL (2 ^ 8) p3 * 72340172838076673) mod 2 ^ 64) / 2 ^ 56 = SUM p3)%Z).
{ change (2 ^ 8)%Z with 256%Z. clearbody p3. destruct p3 as [ | a [ | b [ | c [ | d [ | e [ | f [ | g [ | h [ | ? ?]]]]]]]]]; try discriminate. exact (EIGHT a b c d e f g h F3). }
assert (S3 : (0 <= SUM p3 <= 64)%Z).
{ clearbody p3. destruct p3 as [ | a [ | b [ | c [ | d [ | e [ | f [ | g [ | h [ | ? ?]]]]]]]]]; try discriminate.
  repeat match goal with V : Forall _ (_ :: _) |- _ => inversion V; clear V; subst end.
  match goal with |- (0 <= SUM ?t <= 64)%Z => change (SUM t) with (a + (b + (c + (d + (e + (f + (g + (h + 0))))))))%Z end. lia. }
(* the code's four lines *)
assert (T1 : forall t, t = (X - Z.land (X / 2 ^ 1) 6148914691236517205)%Z -> to_uint64 t = VAL (2 ^ 2)%Z p1).
{ intros t ->. rewrite U64, E1. apply Z.mod_small. change (2 ^ 64)%Z with 18446744073709551616%Z. lia. }
assert (T2 : forall t, t = (Z.land (VAL (2 ^ 2) p1) 3689348814741910323 + Z.land (VAL (2 ^ 2) p1 / 2 ^ 2) 3689348814741910323)%Z -> to_uint64 t = VAL (2 ^ 4)%Z p2).
{ intros t ->. rewrite U64, E2. apply Z.mod_small. change (2 ^ 64)%Z with 18446744073709551616%Z. lia. }
assert (Q2 := Z.div_le_upper_bound (VAL (2 ^ 4)%Z p2) (2 ^ 4) (VAL (2 ^ 4)%Z p2) ltac:(lia) ltac:(lia)).
assert (Q3 := Z.div_pos (VAL (2 ^ 4)%Z p2) (2 ^ 4) ltac:(lia) ltac:(lia)).
assert (T3 : forall t, t = (VAL (2 ^ 4) p2 + VAL (2 ^ 4) p2 / 2 ^ 4)%Z -> to_uint64 t = (VAL (2 ^ 4) p2 + VAL (2 ^ 4) p2 / 2 ^ 4)%Z).
{ intros t ->. rewrite U64. apply Z.mod_small. change (2 ^ 64)%Z with 18446744073709551616%Z. lia. }
assert (T4 : forall t, t = (VAL (2 ^ 8) p3 * 72340172838076673)%Z -> to_uint64 t = ((VAL (2 ^ 8) p3 * 72340172838076673) mod 2 ^ 64)%Z) by (intros t ->; apply U64).
rewrite ?LSR, ?Z.shiftr_div_pow2 by lia.
rewrite ?(Z.land_comm 6148914691236517205), ?(Z.land_comm 3689348814741910323), ?(Z.land_comm 1085102592571150095).
repeat match goal with |- context [to_uint64 ?t] => rewrite (T1 t) by lia end.
repeat match goal with |- context [to_uint64 ?t] => rewrite (T2 t) by lia end.
repeat match goal with |- context [to_uint64 ?t] => rewrite (T3 t) by lia end.
rewrite ?E3. repeat match goal with |- context [to_uint64 ?t] => rewrite (T4 t) by lia end.
