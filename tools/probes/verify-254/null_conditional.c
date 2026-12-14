/* null_conditional.c -- VERIFY-254's second reproducer: a function
 * pointer initialized by a conditional whose last operand is a null
 * pointer constant, which takes the other operand's type (C99 6.5.15p6),
 * as tools/cbmc/ownership.c's harness_owned_elem_drop chose its free
 * function until VERIFY-243. Written as gcc -E gives it: NULL is
 * ((void *)0).
 *
 * CPAchecker 4.3 does not parse ownership.c's source: "Parsing failed
 * (line 515: Type const (void free_fn(elem *))* of declaration and type
 * org.eclipse.cdt.internal.core.dom.parser.ProblemType@...: Failure to
 * determine type of expression of initializer are not assignment
 * compatible: given == 1 ? free_one : given == 2 ? free_two : ((void *)0)
 * ..." (VERIFY-242). Nothing here can fail: a CPAchecker that reads this
 * program answers TRUE.
 */
typedef int elem;

extern int __VERIFIER_nondet_int(void);

static void free_one(elem *p) { (void)p; }
static void free_two(elem *p) { (void)p; }

int main(void)
{
    const int given = __VERIFIER_nondet_int();
    void (*const free_fn)(elem *) = given == 1 ? free_one : given == 2 ? free_two : ((void *)0);
    if (free_fn != ((void *)0)) {
        free_fn(((void *)0));
    }
    return 0;
}
