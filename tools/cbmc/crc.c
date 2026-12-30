/* crc.c -- util/crc.h's functions under CBMC, each against the CRC catalogue's
 * model, for every message of up to MOST bytes (tools/cbmc/cbmc.py, VERIFY-389).
 *
 * The model is the catalogue's (Williams' "Rocksoft" model), one bit of the
 * message at a time: a register of the CRC's width, which shifts one place for
 * each bit, and takes the polynomial where the bit that leaves it differs from
 * the message's; at the end it is XORed with xorout. Where refin and refout are,
 * as they are together here, each byte's bits come from its low end, and the
 * register is that division's in a mirror: it shifts the other way, and the
 * polynomial is reflected. crc.h takes a byte at a time. The parameters are the
 * catalogue's, written here again.
 *
 * One harness a function, harness_<function>. A loop is held to the model
 * over a byte from any register, by each polynomial that crc.h gives it. A CRC
 * is held to it over the whole message, NULL among its data where the length
 * is 0. An update is held to it over a byte from any CRC; and a message is cut
 * in two at any place: the CRC of the first part, continued with the second,
 * is the CRC of the whole. Longer messages are WP's, whose contracts say the
 * same of any length (vmacros/vdrivers/crc_verify.h).
 *
 * control_false_claim states something false of crc8_smbus, and must fail: a
 * run in which CBMC finds nothing wrong there means nothing.
 */
#include "util/crc.h"

#define MOST 2u     /* bytes in a message, at most */

u64 nondet_u64(void);
u32 nondet_u32(void);
u16 nondet_u16(void);
u8 nondet_u8(void);
bool nondet_bool(void);

static u8 g_data[MOST];

/* Any message. Its length is a constant to each claim, one after another: where it is any, MiniSat
 * takes minutes for what it otherwise decides in a second. */
static void any_message(void)
{
    for (u32 i = 0u; i < MOST; i++)
        g_data[i] = nondet_u8();
}

/* The low `width` bits of x, in the opposite order. */
static u64 reflect(u64 x, u32 width)
{
    u64 y = 0u;
    for (u32 i = 0u; i < width; i++)
        y |= ((x >> i) & 1u) << (width - 1u - i);
    return y;
}

/* The register after n bytes, bit by bit: in a mirror where ref is. */
static u64 divide(u64 reg, u32 width, u64 poly, bool ref, const u8* data, usize n)
{
    const u64 mask = width == 64u ? ~(u64)0 : (((u64)1 << width) - 1u), mirrored = reflect(poly, width);
    for (usize i = 0u; i < n; i++)
        for (u32 k = 0u; k < 8u; k++) {
            const u64 bit = ((u64)data[i] >> (ref ? k : 7u - k)) & 1u;
            const u64 out = ref ? reg & 1u : (reg >> (width - 1u)) & 1u;
            reg = ref ? reg >> 1u : (reg << 1u) & mask;
            if (out != bit)
                reg ^= ref ? mirrored : poly;
        }
    return reg;
}

/* The catalogue's CRC of n bytes, from the register init: all of them here are
 * their own mirror's, 0 or every bit 1. */
static u64 model(u64 init, u32 width, u64 poly, bool ref, u64 xorout, const u8* data, usize n)
{
    return divide(init, width, poly, ref, data, n) ^ xorout;
}

void harness_crc_msb8_(void)
{
    const u8 polys[4] = {0x12u, 0x07u, 0x1Du, 0x2Fu};
    u8 reg = nondet_u8();
    any_message();
    for (u32 i = 0u; i < 4u; i++)
        __CPROVER_assert(crc_msb8_(reg, polys[i], g_data, 1u) == divide(reg, 8u, polys[i], false, g_data, 1u), "the remainder after a byte");
}

void harness_crc_msb16_(void)
{
    u16 reg = nondet_u16();
    any_message();
    __CPROVER_assert(crc_msb16_(reg, 0x1021u, g_data, 1u) == divide(reg, 16u, 0x1021u, false, g_data, 1u), "the remainder after a byte");
}

void harness_crc_lsb16_(void)
{
    const u16 polys[2] = {0x1021u, 0x8005u};
    u16 reg = nondet_u16();
    any_message();
    for (u32 i = 0u; i < 2u; i++)
        __CPROVER_assert(crc_lsb16_(reg, (u16)reflect(polys[i], 16u), g_data, 1u)
                         == divide(reg, 16u, polys[i], true, g_data, 1u), "the remainder after a byte, in the mirror");
}

void harness_crc_lsb32_(void)
{
    const u32 polys[3] = {0x04C11DB7u, 0x1EDC6F41u, 0xF4ACFB13u};
    u32 reg = nondet_u32();
    any_message();
    for (u32 i = 0u; i < 3u; i++)
        __CPROVER_assert(crc_lsb32_(reg, (u32)reflect(polys[i], 32u), g_data, 1u)
                         == divide(reg, 32u, polys[i], true, g_data, 1u), "the remainder after a byte, in the mirror");
}

void harness_crc_lsb64_(void)
{
    const u64 poly = 0x42F0E1EBA9EA3693ULL;
    u64 reg = nondet_u64();
    any_message();
    __CPROVER_assert(crc_lsb64_(reg, reflect(poly, 64u), g_data, 1u)
                     == divide(reg, 64u, poly, true, g_data, 1u), "the remainder after a byte, in the mirror");
}

void harness_crc7_mmc(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc7_mmc((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0x00u, 7u, 0x09u, false, 0x00u, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc7_mmc_update(void)
{
    u8 crc = nondet_u8();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc7_mmc_update(crc, g_data, n) == model(crc & 0x7Fu, 7u, 0x09u, false, 0x00u, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc7_mmc_update(crc7_mmc(g_data, cut), g_data + cut, MOST - cut) == crc7_mmc(g_data, MOST), "the CRC of the whole message");
}

void harness_crc8_smbus(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc8_smbus((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0x00u, 8u, 0x07u, false, 0x00u, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc8_smbus_update(void)
{
    u8 crc = nondet_u8();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc8_smbus_update(crc, g_data, n) == model(crc ^ 0x00u, 8u, 0x07u, false, 0x00u, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc8_smbus_update(crc8_smbus(g_data, cut), g_data + cut, MOST - cut) == crc8_smbus(g_data, MOST), "the CRC of the whole message");
}

void harness_crc8_sae_j1850(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc8_sae_j1850((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0xFFu, 8u, 0x1Du, false, 0xFFu, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc8_sae_j1850_update(void)
{
    u8 crc = nondet_u8();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc8_sae_j1850_update(crc, g_data, n) == model(crc ^ 0xFFu, 8u, 0x1Du, false, 0xFFu, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc8_sae_j1850_update(crc8_sae_j1850(g_data, cut), g_data + cut, MOST - cut) == crc8_sae_j1850(g_data, MOST), "the CRC of the whole message");
}

void harness_crc8_autosar(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc8_autosar((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0xFFu, 8u, 0x2Fu, false, 0xFFu, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc8_autosar_update(void)
{
    u8 crc = nondet_u8();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc8_autosar_update(crc, g_data, n) == model(crc ^ 0xFFu, 8u, 0x2Fu, false, 0xFFu, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc8_autosar_update(crc8_autosar(g_data, cut), g_data + cut, MOST - cut) == crc8_autosar(g_data, MOST), "the CRC of the whole message");
}

void harness_crc16_ibm_3740(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc16_ibm_3740((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0xFFFFu, 16u, 0x1021u, false, 0x0000u, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc16_ibm_3740_update(void)
{
    u16 crc = nondet_u16();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc16_ibm_3740_update(crc, g_data, n) == model(crc ^ 0x0000u, 16u, 0x1021u, false, 0x0000u, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc16_ibm_3740_update(crc16_ibm_3740(g_data, cut), g_data + cut, MOST - cut) == crc16_ibm_3740(g_data, MOST), "the CRC of the whole message");
}

void harness_crc16_xmodem(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc16_xmodem((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0x0000u, 16u, 0x1021u, false, 0x0000u, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc16_xmodem_update(void)
{
    u16 crc = nondet_u16();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc16_xmodem_update(crc, g_data, n) == model(crc ^ 0x0000u, 16u, 0x1021u, false, 0x0000u, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc16_xmodem_update(crc16_xmodem(g_data, cut), g_data + cut, MOST - cut) == crc16_xmodem(g_data, MOST), "the CRC of the whole message");
}

void harness_crc16_kermit(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc16_kermit((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0x0000u, 16u, 0x1021u, true, 0x0000u, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc16_kermit_update(void)
{
    u16 crc = nondet_u16();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc16_kermit_update(crc, g_data, n) == model(crc ^ 0x0000u, 16u, 0x1021u, true, 0x0000u, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc16_kermit_update(crc16_kermit(g_data, cut), g_data + cut, MOST - cut) == crc16_kermit(g_data, MOST), "the CRC of the whole message");
}

void harness_crc16_modbus(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc16_modbus((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0xFFFFu, 16u, 0x8005u, true, 0x0000u, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc16_modbus_update(void)
{
    u16 crc = nondet_u16();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc16_modbus_update(crc, g_data, n) == model(crc ^ 0x0000u, 16u, 0x8005u, true, 0x0000u, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc16_modbus_update(crc16_modbus(g_data, cut), g_data + cut, MOST - cut) == crc16_modbus(g_data, MOST), "the CRC of the whole message");
}

void harness_crc16_arc(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc16_arc((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0x0000u, 16u, 0x8005u, true, 0x0000u, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc16_arc_update(void)
{
    u16 crc = nondet_u16();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc16_arc_update(crc, g_data, n) == model(crc ^ 0x0000u, 16u, 0x8005u, true, 0x0000u, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc16_arc_update(crc16_arc(g_data, cut), g_data + cut, MOST - cut) == crc16_arc(g_data, MOST), "the CRC of the whole message");
}

void harness_crc32_iso_hdlc(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc32_iso_hdlc((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0xFFFFFFFFu, 32u, 0x04C11DB7u, true, 0xFFFFFFFFu, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc32_iso_hdlc_update(void)
{
    u32 crc = nondet_u32();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc32_iso_hdlc_update(crc, g_data, n) == model(crc ^ 0xFFFFFFFFu, 32u, 0x04C11DB7u, true, 0xFFFFFFFFu, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc32_iso_hdlc_update(crc32_iso_hdlc(g_data, cut), g_data + cut, MOST - cut) == crc32_iso_hdlc(g_data, MOST), "the CRC of the whole message");
}

void harness_crc32_iscsi(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc32_iscsi((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0xFFFFFFFFu, 32u, 0x1EDC6F41u, true, 0xFFFFFFFFu, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc32_iscsi_update(void)
{
    u32 crc = nondet_u32();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc32_iscsi_update(crc, g_data, n) == model(crc ^ 0xFFFFFFFFu, 32u, 0x1EDC6F41u, true, 0xFFFFFFFFu, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc32_iscsi_update(crc32_iscsi(g_data, cut), g_data + cut, MOST - cut) == crc32_iscsi(g_data, MOST), "the CRC of the whole message");
}

void harness_crc32_autosar(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc32_autosar((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0xFFFFFFFFu, 32u, 0xF4ACFB13u, true, 0xFFFFFFFFu, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc32_autosar_update(void)
{
    u32 crc = nondet_u32();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc32_autosar_update(crc, g_data, n) == model(crc ^ 0xFFFFFFFFu, 32u, 0xF4ACFB13u, true, 0xFFFFFFFFu, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc32_autosar_update(crc32_autosar(g_data, cut), g_data + cut, MOST - cut) == crc32_autosar(g_data, MOST), "the CRC of the whole message");
}

void harness_crc64_xz(void)
{
    any_message();
    for (usize n = 0u; n <= MOST; n++)
        __CPROVER_assert(crc64_xz((n == 0u && nondet_bool()) ? NULL : g_data, n) == model(0xFFFFFFFFFFFFFFFFULL, 64u, 0x42F0E1EBA9EA3693ULL, true, 0xFFFFFFFFFFFFFFFFULL, g_data, n), "the catalogue's CRC of the message");
}

void harness_crc64_xz_update(void)
{
    u64 crc = nondet_u64();
    any_message();
    for (usize n = 0u; n <= 1u; n++)
        __CPROVER_assert(crc64_xz_update(crc, g_data, n) == model(crc ^ 0xFFFFFFFFFFFFFFFFULL, 64u, 0x42F0E1EBA9EA3693ULL, true, 0xFFFFFFFFFFFFFFFFULL, g_data, n), "goes on from any CRC by a byte");
    for (usize cut = 0u; cut <= MOST; cut++)
        __CPROVER_assert(crc64_xz_update(crc64_xz(g_data, cut), g_data + cut, MOST - cut) == crc64_xz(g_data, MOST), "the CRC of the whole message");
}

void control_false_claim(void)
{
    any_message();
    __CPROVER_assert(crc8_smbus(g_data, 1u) != 0u, "FALSE: no message has the CRC 0");
}
