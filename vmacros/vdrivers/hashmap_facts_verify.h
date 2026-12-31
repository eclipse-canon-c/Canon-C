/* hashmap_facts_verify.h -- the facts that hashmap_lemmas.h takes as axioms,
 * for each needs an induction, proved here without them. The induction is a
 * loop: what holds of d places or n slots holds of one more. The functions are
 * run by nobody; the contract of each is the axiom, or the axioms, of its name.
 */
#define CANON_HASHMAP_FACTS
#include "vmacros/vdrivers/hashmap_verify.h"

/*@ lemma hm_before_one_more: \forall integer j, integer d, integer cap; 0 <= j < cap && 0 <= d < cap - 1 ==>
      hm_before(j, d + 1, cap) == hm_prev_of(hm_before(j, d, cap), cap);
    lemma hm_before_in: \forall integer j, integer d, integer cap; 0 <= j < cap && 0 <= d < cap ==> 0 <= hm_before(j, d, cap) < cap;
    // the slot d places before j is used, and its element as far from home as is needed to lead to j's
    predicate hashmap_leads{L}(hashmap_slot* s, integer cap, integer j, integer d) =
      s[hm_before(j, d, cap)].occupied && s[hm_before(j, d, cap)].psl + d >= s[j].psl;
    lemma hashmap_leads_on{L}: \forall hashmap_slot* s, integer cap, integer j, integer d; 0 < cap && hashmap_led_(s, cap) && 0 <= j < cap && s[j].psl < cap &&
      0 <= d < s[j].psl && hashmap_leads(s, cap, j, d) ==> hashmap_leads(s, cap, j, d + 1);
 */

/* hashmap_way */
/*@ requires 0 < cap && hashmap_led_(s, cap) && j < cap && s[j].occupied && d <= s[j].psl && s[j].psl < cap;
    requires \valid_read(s + (0 .. cap - 1));
    assigns \nothing;
    ensures way: s[hm_before(j, d, cap)].occupied && s[hm_before(j, d, cap)].psl + d >= s[j].psl;
 */
static void hashmap_way_by_steps(const hashmap_slot* s, usize cap, usize j, usize d)
{
    /*@ loop invariant 0 <= e <= d && hashmap_leads(s, cap, j, e);
        loop assigns e;
        loop variant d - e; */
    for (usize e = 0; e < d; e++) { }
}

/* Another state: any, but that every slot but p is used where it was. */
/*@ assigns s[0 .. cap - 1];
    ensures \forall integer j; 0 <= j < cap && j != p ==> (s[j].occupied <==> \at(s[j].occupied, Pre));
 */
extern void hashmap_another_state(hashmap_slot* s, usize cap, usize p);

/* hashmap_used_changed */
/*@ requires p < cap && \valid(s + (0 .. cap - 1));
    assigns s[0 .. cap - 1];
    ensures same:  \forall integer j; 0 <= j < cap && j != p ==> (s[j].occupied <==> \at(s[j].occupied, Pre));
    ensures count: hashmap_used_{Post}(s, cap) == hashmap_used_{Pre}(s, cap) + (\at(s[p].occupied, Post) ? 1 : 0) - (\at(s[p].occupied, Pre) ? 1 : 0);
 */
static void hashmap_used_by_steps(hashmap_slot* s, usize cap, usize p)
{
    hashmap_another_state(s, cap, p);
    /*@ loop invariant 0 <= n <= cap;
        loop invariant count: hashmap_used_{Here}(s, n) - (p < n && s[p].occupied ? 1 : 0) ==
                              hashmap_used_{Pre}(s, n) - (p < n && \at(s[p].occupied, Pre) ? 1 : 0);
        loop assigns n;
        loop variant cap - n; */
    for (usize n = 0; n < cap; n++) {
        /*@ assert now:  hashmap_used_{Here}(s, n + 1) == hashmap_used_{Here}(s, n) + (s[n].occupied ? 1 : 0); */
        /*@ assert then: hashmap_used_{Pre}(s, n + 1) == hashmap_used_{Pre}(s, n) + (\at(s[\at(n, Here)].occupied, Pre) ? 1 : 0); */
        /*@ assert same: n != p ==> (s[n].occupied <==> \at(s[\at(n, Here)].occupied, Pre)); */
    }
}

/* hashmap_used_in, _empty, _one and _full, and what _free comes from */
/*@ requires \valid_read(s + (0 .. cap - 1));
    assigns \nothing;
    ensures in:    0 <= hashmap_used_(s, cap) <= cap;
    ensures empty: (\forall integer j; 0 <= j < cap ==> !s[j].occupied) ==> hashmap_used_(s, cap) == 0;
    ensures one:   \forall integer j; 0 <= j < cap && s[j].occupied ==> 1 <= hashmap_used_(s, cap);
    ensures full:  (\forall integer j; 0 <= j < cap ==> s[j].occupied) ==> hashmap_used_(s, cap) == cap;
    ensures free:  \result < cap ==> !s[\result].occupied;
    ensures none:  \result >= cap ==> hashmap_used_(s, cap) == cap;
 */
static usize hashmap_free_by_steps(const hashmap_slot* s, usize cap)
{
    usize free = cap;
    /*@ loop invariant 0 <= n <= cap;
        loop invariant in:    0 <= hashmap_used_(s, n) <= n;
        loop invariant empty: (\forall integer j; 0 <= j < n ==> !s[j].occupied) ==> hashmap_used_(s, n) == 0;
        loop invariant one:   \forall integer j; 0 <= j < n && s[j].occupied ==> 1 <= hashmap_used_(s, n);
        loop invariant full:  (\forall integer j; 0 <= j < n ==> s[j].occupied) ==> hashmap_used_(s, n) == n;
        loop invariant free:  free < cap ? free < n && !s[free].occupied : hashmap_used_(s, n) == n;
        loop assigns n, free;
        loop variant cap - n; */
    for (usize n = 0; n < cap; n++) {
        /*@ assert next: hashmap_used_(s, n + 1) == hashmap_used_(s, n) + (s[n].occupied ? 1 : 0); */
        if (!s[n].occupied) { free = n; }
    }
    return free;
}

/* hashmap_used_free: a slot that is empty lies some places after start */
/*@ requires start < cap && \valid_read(s + (0 .. cap - 1)) && hashmap_used_(s, cap) < cap;
    assigns \nothing;
    ensures ahead: hashmap_ahead_(s, cap, start, 0);
 */
static void hashmap_ahead_by_steps(const hashmap_slot* s, usize cap, usize start)
{
    usize free = hashmap_free_by_steps(s, cap);
    usize e = (free >= start) ? (free - start) : (free + (cap - start));
    /*@ assert there: 0 <= e < cap && hm_after(start, e, cap) == free; */
    /*@ assert empty: !s[hm_after(start, e, cap)].occupied; */
    (void)e;
}

/* hashmap_used_skip */
/*@ requires from <= to && \valid_read(s + (0 .. to - 1)) && \forall integer j; from <= j < to ==> !s[j].occupied;
    assigns \nothing;
    ensures skip: hashmap_used_(s, to) == hashmap_used_(s, from);
 */
static void hashmap_skip_by_steps(const hashmap_slot* s, usize from, usize to)
{
    /*@ loop invariant from <= n <= to && hashmap_used_(s, n) == hashmap_used_(s, from);
        loop assigns n;
        loop variant to - n; */
    for (usize n = from; n < to; n++) {
        /*@ assert next: hashmap_used_(s, n + 1) == hashmap_used_(s, n) + (s[n].occupied ? 1 : 0); */
    }
}
