(* The sum of 64 bits is 64 at most, whether the goal asks it of the result or of the product. *)
set (Y := ((VAL (2 ^ 8) p3 * 72340172838076673) mod 2 ^ 64)%Z) in *.
assert (YD := Z.div_mod Y (2 ^ 56) ltac:(lia)). assert (YM := Z.mod_pos_bound Y (2 ^ 56) ltac:(lia)). rewrite E4 in YD.
first [rewrite E4, ?U32, ?Z.mod_small by lia; lia | lia].
