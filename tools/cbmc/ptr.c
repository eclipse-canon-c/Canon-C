/* ptr.c -- ptr.h's functions under CBMC, each against what it computes,
 * for every input its requires allow (tools/cbmc/cbmc.py, VERIFY-217).
 *
 * One harness a function, harness_<function>. Its integers are CBMC's
 * nondeterministic values; an alignment is 2^s for any s below 64. A
 * pointer is NULL where the function takes NULL, and otherwise points into
 * an object of any size below 2^56 bytes, the offsets CBMC models with its
 * default of eight bits for an object, at any offset its requires allow;
 * the pointers of a range or a difference point into the same object.
 * What the function computes is asserted from a statement written here:
 * an alignment by shifts, not by the masks of its code or contract; an
 * offset, a difference and a range by offsets in the object, not by the
 * addresses its code compares.
 *
 * ptr.h checks its own preconditions with require_msg and ensure_msg,
 * which call the contract handler. Each harness installs one that fails:
 * CBMC finds no input its requires allow on which a contract of ptr.h
 * fails. control_false_claim calls ptr_elem with an element size of 0,
 * which its requires forbid, and must fail there.
 *
 * ptr.h has one path: its GNU branch defines macros only. cbmc.py adds
 * CBMC's checks of pointer arithmetic to its usual ones.
 *
 * CBMC 5.95.1 reports every negative difference of two pointers as a
 * signed overflow: its test of an overflow of p - q is exactly p < q,
 * while the difference it computes is right. ptr_diff returns negative
 * differences by its contract, and cbmc.py's SET_ASIDE sets aside that
 * one property of harness_ptr_diff, ptr_diff.overflow.1, strictly
 * (VERIFY-217): CBMC decides each property apart, and the harness's own
 * claim holds for every pair.
 */
#define CANON_CONTRACT_IMPL
#include "core/primitives/ptr.h"

#include <stdlib.h>

usize nondet_usize(void);
bool nondet_bool(void);

typedef unsigned __int128 u128;

static void contract_fails(const char* file, int line, const char* func, const char* expr,
                           const char* msg)
{
    (void)file; (void)line; (void)func; (void)expr; (void)msg;
    __CPROVER_assert(0, "no contract of ptr.h fails where its requires hold");
}

/* An object of any size CBMC models, below 2^56 bytes. */
static u8* any_object(usize* len)
{
    usize n = nondet_usize();
    __CPROVER_assume(n > 0u && n < ((usize)1 << 56));
    u8* p = malloc(n);
    __CPROVER_assume(p != NULL);
    *len = n;
    return p;
}

/* An offset into an object of len bytes, its end included. */
static usize any_offset(usize len)
{
    usize i = nondet_usize();
    __CPROVER_assume(i <= len);
    return i;
}

/* An alignment, 2^s for any s below 64. */
static usize any_alignment(usize* s)
{
    usize k = nondet_usize();
    __CPROVER_assume(k < 64u);
    *s = k;
    return (usize)1 << k;
}

/* Whether x is a multiple of 2^s, by shifts. */
static bool multiple(u128 x, usize s)
{
    return ((x >> s) << s) == x;
}

static u32 ones(usize x)
{
    u32 n = 0;
    for (u32 i = 0; i < 64u; i++)
        n += (u32)((x >> i) & 1u);
    return n;
}

/* ---- integers ---------------------------------------------------------- */

void harness_is_power_of_two(void)
{
    contract_set_handler(contract_fails);
    usize n = nondet_usize();
    __CPROVER_assert(is_power_of_two(n) == (ones(n) == 1u), "true exactly when one bit is 1");
}

void harness_is_aligned(void)
{
    contract_set_handler(contract_fails);
    usize s, align = any_alignment(&s), n = nondet_usize();
    __CPROVER_assert(is_aligned(n, align) == multiple(n, s), "true exactly when n is a multiple of align");
}

void harness_align_up(void)
{
    contract_set_handler(contract_fails);
    usize s, align = any_alignment(&s), n = nondet_usize();
    __CPROVER_assume(n <= CANON_USIZE_MAX - (align - 1u));
    usize r = align_up(n, align);
    __CPROVER_assert(multiple(r, s) && r >= n && r - n < align, "the least multiple of align at least n");
}

void harness_align_down(void)
{
    contract_set_handler(contract_fails);
    usize s, align = any_alignment(&s), n = nondet_usize();
    usize r = align_down(n, align);
    __CPROVER_assert(multiple(r, s) && r <= n && n - r < align, "the greatest multiple of align at most n");
}

void harness_align_padding(void)
{
    contract_set_handler(contract_fails);
    usize s, align = any_alignment(&s), n = nondet_usize();
    usize pad = align_padding(n, align);
    __CPROVER_assert(pad < align && multiple((u128)n + pad, s), "the least pad making n + pad a multiple of align");
}

/* ---- addresses --------------------------------------------------------- */

void harness_ptr_align_up(void)
{
    contract_set_handler(contract_fails);
    usize s, align = any_alignment(&s), len;
    u8* buf = any_object(&len);
    u8* p = nondet_bool() ? NULL : buf + any_offset(len);
    usize a = (usize)(uintptr_t)p;
    __CPROVER_assume(p == NULL || a <= CANON_USIZE_MAX - (align - 1u));
    void* r = ptr_align_up(p, align);
    usize ra = (usize)(uintptr_t)r;
    __CPROVER_assert(p != NULL || r == NULL, "NULL for NULL");
    __CPROVER_assert(p == NULL || (multiple(ra, s) && ra >= a && ra - a < align),
                     "the least multiple of align at least p's address");
}

void harness_ptr_align_down(void)
{
    contract_set_handler(contract_fails);
    usize s, align = any_alignment(&s), len;
    u8* buf = any_object(&len);
    u8* p = nondet_bool() ? NULL : buf + any_offset(len);
    usize a = (usize)(uintptr_t)p;
    void* r = ptr_align_down(p, align);
    usize ra = (usize)(uintptr_t)r;
    __CPROVER_assert(p != NULL || r == NULL, "NULL for NULL");
    __CPROVER_assert(p == NULL || (multiple(ra, s) && ra <= a && a - ra < align),
                     "the greatest multiple of align at most p's address");
}

void harness_ptr_is_aligned(void)
{
    contract_set_handler(contract_fails);
    usize s, align = any_alignment(&s), len;
    u8* buf = any_object(&len);
    u8* p = nondet_bool() ? NULL : buf + any_offset(len);
    bool r = ptr_is_aligned(p, align);
    __CPROVER_assert(p == NULL ? !r : r == multiple((usize)(uintptr_t)p, s),
                     "false for NULL, else true exactly when p's address is a multiple of align");
}

void harness_ptr_align_padding(void)
{
    contract_set_handler(contract_fails);
    usize s, align = any_alignment(&s), len;
    u8* buf = any_object(&len);
    u8* p = nondet_bool() ? NULL : buf + any_offset(len);
    usize pad = ptr_align_padding(p, align);
    __CPROVER_assert(p == NULL ? pad == 0u : (pad < align && multiple((u128)(usize)(uintptr_t)p + pad, s)),
                     "0 for NULL, else the least pad making p's address plus pad a multiple of align");
}

/* ---- offsets in an object ---------------------------------------------- */

void harness_ptr_offset(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    usize i = any_offset(len), n = nondet_usize();
    bool null = nondet_bool();
    __CPROVER_assume(null || n <= len - i);
    void* r = ptr_offset(null ? NULL : buf + i, n);
    __CPROVER_assert(null ? r == NULL : (u8*)r == buf + (i + n), "NULL for NULL, else n bytes on");
}

void harness_ptr_offset_const(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    usize i = any_offset(len), n = nondet_usize();
    bool null = nondet_bool();
    __CPROVER_assume(null || n <= len - i);
    const void* r = ptr_offset_const(null ? NULL : buf + i, n);
    __CPROVER_assert(null ? r == NULL : (const u8*)r == buf + (i + n), "NULL for NULL, else n bytes on");
}

void harness_ptr_retreat(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    usize i = any_offset(len), n = nondet_usize();
    bool null = nondet_bool();
    __CPROVER_assume(null || n <= i);
    void* r = ptr_retreat(null ? NULL : buf + i, n);
    __CPROVER_assert(null ? r == NULL : (u8*)r == buf + (i - n), "NULL for NULL, else n bytes back");
}

void harness_ptr_diff(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    usize i = any_offset(len), j = any_offset(len);
    __CPROVER_assume(i < len && j < len);
    __CPROVER_assert(ptr_diff(buf + i, buf + j) == (isize)i - (isize)j, "the offsets' difference");
}

void harness_ptr_span(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    usize i = any_offset(len), j = any_offset(len);
    __CPROVER_assume(i < len && j < len && i >= j);
    __CPROVER_assert(ptr_span(buf + i, buf + j) == i - j, "the offsets' difference");
}

void harness_ptr_in_range(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    usize i = any_offset(len), lo = any_offset(len), hi = any_offset(len);
    bool np = nondet_bool(), ns = nondet_bool(), ne = nondet_bool();
    bool r = ptr_in_range(np ? NULL : buf + i, ns ? NULL : buf + lo, ne ? NULL : buf + hi);
    __CPROVER_assert((np || ns || ne) ? !r : r == (lo <= i && i < hi),
                     "false where a pointer is NULL, else true exactly when start <= p < end");
}

void harness_ptr_range_in_range(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    usize i = any_offset(len), lo = any_offset(len), hi = any_offset(len), n = nondet_usize();
    bool np = nondet_bool(), ns = nondet_bool(), ne = nondet_bool();
    bool r = ptr_range_in_range(np ? NULL : buf + i, n, ns ? NULL : buf + lo, ne ? NULL : buf + hi);
    __CPROVER_assert((np || ns || ne) ? !r : r == (lo <= i && (u128)i + n <= hi),
                     "false where a pointer is NULL, else true exactly when start <= p and p + len <= end");
}

void harness_ptr_elem(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    usize index = nondet_usize(), size = nondet_usize();
    __CPROVER_assume(size > 0u && (u128)index * size <= len);
    void* r = ptr_elem(buf, index, size);
    __CPROVER_assert((u8*)r == buf + index * size, "index elements of size bytes on");
}

void harness_ptr_elem_const(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    usize index = nondet_usize(), size = nondet_usize();
    __CPROVER_assume(size > 0u && (u128)index * size <= len);
    const void* r = ptr_elem_const(buf, index, size);
    __CPROVER_assert((const u8*)r == buf + index * size, "index elements of size bytes on");
}

/* ---- the others -------------------------------------------------------- */

void harness_ptr_or(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    u8 other = 0;
    void* p = nondet_bool() ? NULL : buf + any_offset(len);
    void* fallback = nondet_bool() ? NULL : &other;
    void* r = ptr_or(p, fallback);
    __CPROVER_assert(p == NULL ? r == fallback : r == p, "the fallback for NULL, else p");
}

void harness_ptr_or_const(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    u8 other = 0;
    const void* p = nondet_bool() ? NULL : buf + any_offset(len);
    const void* fallback = nondet_bool() ? NULL : &other;
    const void* r = ptr_or_const(p, fallback);
    __CPROVER_assert(p == NULL ? r == fallback : r == p, "the fallback for NULL, else p");
}

void harness_ptr_is_valid(void)
{
    contract_set_handler(contract_fails);
    usize len;
    u8* buf = any_object(&len);
    const void* p = nondet_bool() ? NULL : buf + any_offset(len);
    __CPROVER_assert(ptr_is_valid(p) == (p != NULL), "true exactly when p is not NULL");
}

/* False: ptr_elem's requires forbid an element size of 0, and its contract
 * fails there. */
void control_false_claim(void)
{
    contract_set_handler(contract_fails);
    u8 buf[4];
    (void)ptr_elem(buf, 0u, 0u);
}
