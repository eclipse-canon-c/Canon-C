/*
 * tools/gaisler/fpu_on.c -- the FPU turned on before main in BCC2's board
 * support package, two ways, for tools/gaisler/bsp_diag.sh (VERIFY-273):
 * the PSR's EF bit set in BCC2's last start-up hook, __bcc_init70, which a
 * program may define in place of BCC2's own (its manual, 8.1 and 8.6),
 * or, built with -DCANON_FPU_ON_CONSTRUCTOR, in a constructor, which runs
 * after the hooks. Either way the rest of the PSR is kept.
 */
static void canon_fpu_on(void)
{
    unsigned int psr;

    __asm__ volatile ("rd %%psr, %0" : "=r"(psr));
    __asm__ volatile ("wr %0, %%psr\n\tnop\n\tnop\n\tnop" : : "r"(psr | 0x1000u) : "memory");
}

#if defined(CANON_FPU_ON_CONSTRUCTOR)
__attribute__((constructor)) static void canon_fpu_on_constructor(void)
{
    canon_fpu_on();
}
#else
void __bcc_init70(void);

void __bcc_init70(void)
{
    canon_fpu_on();
}
#endif
