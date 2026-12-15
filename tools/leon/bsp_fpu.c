/*
 * tools/leon/bsp_fpu.c -- the FPU turned on before main in Gaisler's BCC2
 * board support package (tools/leon/leon.py --bsp, VERIFY-274).
 *
 * On QEMU's LEON3 BCC2's start-up leaves the FPU off, the PSR's EF 0, when
 * main starts, though QEMU models one: the first FPU instruction, in the
 * probe or in printf's code for a number, takes an FPU Disabled trap, and
 * BCC2's trap table stops the run there (VERIFY-273). QEMU's %asr17 says
 * there is no FPU (VERIFY-273's measure, 0x00000107). This sets EF, the
 * rest of the PSR kept, in BCC2's last start-up hook, __bcc_init70, which
 * a program may define in place of BCC2's own (its manual, 8.1 and 8.6):
 * the way VERIFY-273's program E ran the probe.
 */
void __bcc_init70(void);

void __bcc_init70(void)
{
    unsigned int psr;

    __asm__ volatile ("rd %%psr, %0" : "=r"(psr));
    __asm__ volatile ("wr %0, %%psr\n\tnop\n\tnop\n\tnop" : : "r"(psr | 0x1000u) : "memory");
}
