/* algo_mapped_lemmas.h -- elements mapped, for the driver of map: how an
 * element that the mapping has made stays so while others are written, beside
 * algo_kept_lemmas.h's. The predicates are map_impl.h's; every lemma is proved.
 */
/*@ lemma algo_made_then{L1, L2, L3}: \forall char* from, char* to, char* ctx, integer size;
      algo_made{L1, L2}(from, to, ctx, size) && algo_copied{L2, L3}(to, to, size) ==>
      algo_made{L1, L3}(from, to, ctx, size);
    lemma algo_mapped_one{L1, L2}: \forall char* in, char* out, char* ctx, integer in_size, out_size, n, j;
      algo_mapped{L1, L2}(in, in_size, out, out_size, ctx, n) && 0 <= j < n ==>
      algo_made{L1, L2}(in + j * in_size, out + j * out_size, ctx, out_size);
    lemma algo_mapped_then{L1, L2, L3}: \forall char* in, char* out, char* ctx, integer in_size, out_size, n;
      algo_mapped{L1, L2}(in, in_size, out, out_size, ctx, n) && algo_same{L2, L3}(out, 0, n, out_size) ==>
      algo_mapped{L1, L3}(in, in_size, out, out_size, ctx, n);
    lemma algo_mapped_next{L1, L2}: \forall char* in, char* out, char* ctx, integer in_size, out_size, n;
      algo_mapped{L1, L2}(in, in_size, out, out_size, ctx, n) && 0 <= n &&
      algo_made{L1, L2}(in + n * in_size, out + n * out_size, ctx, out_size) ==>
      algo_mapped{L1, L2}(in, in_size, out, out_size, ctx, n + 1);
 */
