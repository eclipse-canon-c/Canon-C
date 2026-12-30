/***************************************************************************
 * Copyright (C) 2026 Eclipse Canon-C contributors
 *
 * This program and the accompanying materials are made available under the
 * terms of the MIT License which is available at
 * https://opensource.org/licenses/MIT.
 *
 * AI Disclosure: This file was largely AI-generated.
 * The AI-generated portions may be considered public domain (CC0-1.0)
 * and not subject to the project's licence. The human contributor has
 * reviewed and verified that the code is correct.
 *
 * SPDX-License-Identifier: MIT AND CC0-1.0
 **************************************************************************/

/**
 * @file crc_test.c
 * @brief Unit tests (and optional fuzz harness) for util/crc.h
 *
 * Build modes
 * ───────────────────────────────────────────────────────────────────────────
 *   Unit test  (default)  : int main(void) runs all TEST() groups
 *   Fuzz twin  (CANON_FUZZING defined by CMake):
 *              LLVMFuzzerTestOneInput takes arbitrary bytes and, for each
 *              of the thirteen CRCs, checks the function against the
 *              reference below and against itself continued at a split
 *              point the input chooses; a difference traps.
 *
 * What is checked, for each of the thirteen CRCs
 * ───────────────────────────────────────────────────────────────────────────
 *   check values  — the CRC of "123456789", the catalogue's check value
 *   residues      — a message followed by its CRC, as it is sent (low
 *                   byte first where the CRC is reflected, high byte first
 *                   where not, CRC-7 in a byte's top seven bits), leaves
 *                   the catalogue's residue in the register
 *   no bytes      — the CRC of no bytes is init XOR xorout, and an update
 *                   with no bytes changes nothing
 *   AUTOSAR       — the seven CRCs of AUTOSAR's CRC library give the
 *                   results its specification publishes for its seven
 *                   test messages (AUTOSAR_CP_SWS_CRCLibrary, section 7.2)
 *   pieces        — the CRC of "123456789" continued from every split
 *                   point, and a message continued piece by piece
 *   reference     — every one-byte message and a 256-byte one, against a
 *                   CRC computed by the catalogue's model, bit by bit,
 *                   which is checked against the check values first
 *
 * The reference
 * ───────────────────────────────────────────────────────────────────────────
 *   The catalogue's parameter model (Williams' "Rocksoft" model): a
 *   register of the CRC's width, the polynomial not reflected, each input
 *   byte reflected when refin is, the register reflected at the end when
 *   refout is, then XORed with xorout. crc.h shifts reflected registers for
 *   the reflected CRCs; this reflects the data instead, so that the two
 *   share no step.
 *
 * Contract note
 * ───────────────────────────────────────────────────────────────────────────
 *   NULL data with a non-zero length is a contract violation (require_msg
 *   → abort): contracts_fire.
 *
 * Portability note
 * ───────────────────────────────────────────────────────────────────────────
 *   At aarch64-macos, where Apple's ABI passes a variadic call's values on
 *   the stack, CompCert 3.18's prelude leaves the stack pointer unaligned
 *   in a function whose outgoing arguments are 8 mod 16, and stores
 *   through it when the frame passes 512 bytes (analysis.yml's
 *   compcert-macos, VERIFY-149). So each fprintf and printf here passes
 *   two values, and the messages are static, so that no frame is large.
 *   A failure prints its line and what it checks, no value: avr-libc's and
 *   newlib 2.4's printf have no long long. The checks accumulate with an
 *   if, not with &&: avr-gcc 7.3 at -Os gave `pieces`' && chain a branch
 *   its target was out of reach of.
 */

#define CANON_CONTRACT_IMPL
#include "util/crc.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test/support/fires.h"

/* =========================================================================
 * Portability: unused-function suppression
 * ====================================================================== */

#if defined(__GNUC__) || defined(__clang__)
    #define CANON_MAYBE_UNUSED __attribute__((unused))
#else
    #define CANON_MAYBE_UNUSED
#endif

/* =========================================================================
 * The thirteen CRCs, each through one signature
 * ====================================================================== */

typedef u64 (*crc_fn)(const u8* data, usize len);
typedef u64 (*crc_update_fn)(u64 crc, const u8* data, usize len);

#define ADAPT(NAME, T)                                                      \
    static u64 one_##NAME(const u8* data, usize len) {                      \
        return (u64)NAME(data, len);                                        \
    }                                                                       \
    static u64 upd_##NAME(u64 crc, const u8* data, usize len) {             \
        return (u64)NAME##_update((T)crc, data, len);                       \
    }

ADAPT(crc7_mmc, u8)
ADAPT(crc8_smbus, u8)
ADAPT(crc8_sae_j1850, u8)
ADAPT(crc8_autosar, u8)
ADAPT(crc16_ibm_3740, u16)
ADAPT(crc16_xmodem, u16)
ADAPT(crc16_kermit, u16)
ADAPT(crc16_modbus, u16)
ADAPT(crc16_arc, u16)
ADAPT(crc32_iso_hdlc, u32)
ADAPT(crc32_iscsi, u32)
ADAPT(crc32_autosar, u32)
ADAPT(crc64_xz, u64)

/** A CRC's catalogue entry and its two functions. */
typedef struct {
    const char*   name;
    u32           width;
    u64           poly;      /* not reflected, without its x^width term */
    u64           init;
    bool          refl;      /* refin and refout, equal for all thirteen */
    u64           xorout;
    u64           check;     /* the CRC of "123456789" */
    u64           residue;   /* the register after a message and its CRC */
    crc_fn        one;
    crc_update_fn upd;
} Variant;

#define ONES64 0xFFFFFFFFFFFFFFFFULL

/* The catalogue's entries (reveng.sourceforge.io/crc-catalogue). */
static const Variant VARIANTS[] = {
    { "CRC-7/MMC",        7, 0x09u,       0x00u,       false, 0x00u,
      0x75u,        0x00u,       one_crc7_mmc,       upd_crc7_mmc },
    { "CRC-8/SMBUS",      8, 0x07u,       0x00u,       false, 0x00u,
      0xF4u,        0x00u,       one_crc8_smbus,     upd_crc8_smbus },
    { "CRC-8/SAE-J1850",  8, 0x1Du,       0xFFu,       false, 0xFFu,
      0x4Bu,        0xC4u,       one_crc8_sae_j1850, upd_crc8_sae_j1850 },
    { "CRC-8/AUTOSAR",    8, 0x2Fu,       0xFFu,       false, 0xFFu,
      0xDFu,        0x42u,       one_crc8_autosar,   upd_crc8_autosar },
    { "CRC-16/IBM-3740", 16, 0x1021u,     0xFFFFu,     false, 0x0000u,
      0x29B1u,      0x0000u,     one_crc16_ibm_3740, upd_crc16_ibm_3740 },
    { "CRC-16/XMODEM",   16, 0x1021u,     0x0000u,     false, 0x0000u,
      0x31C3u,      0x0000u,     one_crc16_xmodem,   upd_crc16_xmodem },
    { "CRC-16/KERMIT",   16, 0x1021u,     0x0000u,     true,  0x0000u,
      0x2189u,      0x0000u,     one_crc16_kermit,   upd_crc16_kermit },
    { "CRC-16/MODBUS",   16, 0x8005u,     0xFFFFu,     true,  0x0000u,
      0x4B37u,      0x0000u,     one_crc16_modbus,   upd_crc16_modbus },
    { "CRC-16/ARC",      16, 0x8005u,     0x0000u,     true,  0x0000u,
      0xBB3Du,      0x0000u,     one_crc16_arc,      upd_crc16_arc },
    { "CRC-32/ISO-HDLC", 32, 0x04C11DB7u, 0xFFFFFFFFu, true,  0xFFFFFFFFu,
      0xCBF43926u,  0xDEBB20E3u, one_crc32_iso_hdlc, upd_crc32_iso_hdlc },
    { "CRC-32/ISCSI",    32, 0x1EDC6F41u, 0xFFFFFFFFu, true,  0xFFFFFFFFu,
      0xE3069283u,  0xB798B438u, one_crc32_iscsi,    upd_crc32_iscsi },
    { "CRC-32/AUTOSAR",  32, 0xF4ACFB13u, 0xFFFFFFFFu, true,  0xFFFFFFFFu,
      0x1697D06Au,  0x904CDDBFu, one_crc32_autosar,  upd_crc32_autosar },
    { "CRC-64/XZ",       64, 0x42F0E1EBA9EA3693ULL, ONES64, true, ONES64,
      0x995DC9BBDF1939FAULL, 0x49958C9ABD7D353FULL,
      one_crc64_xz, upd_crc64_xz },
};

#define N_VARIANTS (sizeof VARIANTS / sizeof VARIANTS[0])

/* =========================================================================
 * The reference: the catalogue's model, bit by bit
 * ====================================================================== */

static u64 width_mask(u32 width) {
    return (width == 64u) ? ONES64 : (((u64)1u << width) - 1u);
}

static u64 reflect_bits(u64 v, u32 width) {
    u64 in = v;
    u64 r  = 0u;
    u32 i;
    for (i = 0u; i < width; i++) {
        r  = (r << 1u) | (in & 1u);
        in = in >> 1u;
    }
    return r;
}

/* Shifts by one only, so that a 64-bit register costs no library call's
   loop at 8 and 16 bits (AVR, MSP430). */
static u64 reference(const Variant* v, const u8* data, usize len) {
    u64 mask = width_mask(v->width);
    u64 top  = (u64)1u << (v->width - 1u);
    u64 reg  = v->init;
    usize i;
    for (i = 0u; i < len; i++) {
        u32 b = v->refl ? (u32)reflect_bits(data[i], 8u) : (u32)data[i];
        u32 k;
        for (k = 0u; k < 8u; k++) {
            bool in  = (b & 0x80u) != 0u;
            bool out = (reg & top) != 0u;
            b   = (b << 1u) & 0xFFu;
            reg = (reg << 1u) & mask;
            if (in != out) {
                reg ^= v->poly;
            }
        }
    }
    if (v->refl) {
        reg = reflect_bits(reg, v->width);
    }
    return reg ^ v->xorout;
}

#ifndef CANON_FUZZING

/* The catalogue's check message: the nine ASCII bytes "123456789". */
static const u8 CHECK_MSG[9] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };

/* =========================================================================
 * Minimal test framework
 * ====================================================================== */

static int g_pass = 0;
static int g_fail = 0;

#define TEST(name) static CANON_MAYBE_UNUSED void test_##name(void)
#define RUN(name)  do { test_##name(); } while (0)

/* Counts one pass, or prints a FAIL line naming the check. Two values to
   each fprintf: see the portability note above. */
static void report(bool ok, const char* name, const char* what, int line) {
    if (ok) {
        g_pass++;
    } else {
        g_fail++;
        fprintf(stderr, "FAIL  %s:%d", __FILE__, line);
        fprintf(stderr, "  %s%s\n", name, what);
    }
}

#define EXPECT(expr) report((expr), "", #expr, __LINE__)

/* A message followed by its CRC, as it is sent; returns its length. */
static usize codeword(const Variant* v, const u8* msg, usize len, u8* out) {
    u64 crc = v->one(msg, len);
    usize n = len;
    if (len > 0u) {
        memcpy(out, msg, len);
    }
    if (v->width == 7u) {
        out[n] = (u8)((crc << 1u) & 0xFEu);
        n++;
    } else {
        u32 bytes = v->width / 8u;
        u32 j;
        for (j = 0u; j < bytes; j++) {
            u32 shift = v->refl ? (8u * j) : (8u * (bytes - 1u - j));
            out[n] = (u8)((crc >> shift) & 0xFFu);
            n++;
        }
    }
    return n;
}


/* =========================================================================
 * The tests
 * ====================================================================== */

/* The reference itself gives the catalogue's check values. */
TEST(reference_model) {
    usize i;
    for (i = 0u; i < N_VARIANTS; i++) {
        const Variant* v = &VARIANTS[i];
        report(reference(v, CHECK_MSG, 9u) == v->check, v->name,
               ": reference(\"123456789\") is the check value", __LINE__);
    }
}

TEST(check_values) {
    usize i;
    for (i = 0u; i < N_VARIANTS; i++) {
        const Variant* v = &VARIANTS[i];
        report(v->one(CHECK_MSG, 9u) == v->check, v->name,
               ": the CRC of \"123456789\" is the check value", __LINE__);
    }
    /* The functions by name, as a caller writes them. */
    EXPECT(crc7_mmc(CHECK_MSG, 9u) == 0x75u);
    EXPECT(crc8_smbus(CHECK_MSG, 9u) == 0xF4u);
    EXPECT(crc8_sae_j1850(CHECK_MSG, 9u) == 0x4Bu);
    EXPECT(crc8_autosar(CHECK_MSG, 9u) == 0xDFu);
    EXPECT(crc16_ibm_3740(CHECK_MSG, 9u) == 0x29B1u);
    EXPECT(crc16_xmodem(CHECK_MSG, 9u) == 0x31C3u);
    EXPECT(crc16_kermit(CHECK_MSG, 9u) == 0x2189u);
    EXPECT(crc16_modbus(CHECK_MSG, 9u) == 0x4B37u);
    EXPECT(crc16_arc(CHECK_MSG, 9u) == 0xBB3Du);
    EXPECT(crc32_iso_hdlc(CHECK_MSG, 9u) == 0xCBF43926u);
    EXPECT(crc32_iscsi(CHECK_MSG, 9u) == 0xE3069283u);
    EXPECT(crc32_autosar(CHECK_MSG, 9u) == 0x1697D06Au);
    EXPECT(crc64_xz(CHECK_MSG, 9u) == 0x995DC9BBDF1939FAULL);
}

TEST(residues) {
    static const u8 msgs[4][9] = {
        { '1', '2', '3', '4', '5', '6', '7', '8', '9' },
        { 0x00u },
        { 0xFFu },
        { 0x00u },                              /* read for none of its bytes */
    };
    static const usize lens[4] = { 9u, 1u, 1u, 0u };
    usize i;
    for (i = 0u; i < N_VARIANTS; i++) {
        const Variant* v = &VARIANTS[i];
        bool ok = true;
        usize m;
        for (m = 0u; m < 4u; m++) {
            u8 cw[17];
            usize n = codeword(v, msgs[m], lens[m], cw);
            if ((v->one(cw, n) ^ v->xorout) != v->residue) { ok = false; }
        }
        report(ok, v->name, ": a message and its CRC leave the residue", __LINE__);
    }
}

TEST(no_bytes) {
    usize i;
    for (i = 0u; i < N_VARIANTS; i++) {
        const Variant* v = &VARIANTS[i];
        bool ok = (v->one(NULL, 0u) == (v->init ^ v->xorout))
               && (v->upd(v->check, NULL, 0u) == v->check)
               && (v->upd(v->check, CHECK_MSG, 0u) == v->check)
               && (v->upd(v->one(NULL, 0u), CHECK_MSG, 9u) == v->check);
        report(ok, v->name, ": no bytes: init ^ xorout, and no change", __LINE__);
    }
}

/* AUTOSAR_CP_SWS_CRCLibrary (R24-11), section 7.2: its seven messages. */
TEST(autosar_vectors) {
    static const u8 data[7][9] = {
        { 0x00u, 0x00u, 0x00u, 0x00u },
        { 0xF2u, 0x01u, 0x83u },
        { 0x0Fu, 0xAAu, 0x00u, 0x55u },
        { 0x00u, 0xFFu, 0x55u, 0x11u },
        { 0x33u, 0x22u, 0x55u, 0xAAu, 0xBBu, 0xCCu, 0xDDu, 0xEEu, 0xFFu },
        { 0x92u, 0x6Bu, 0x55u },
        { 0xFFu, 0xFFu, 0xFFu, 0xFFu },
    };
    static const usize lens[7] = { 4u, 3u, 4u, 4u, 9u, 3u, 4u };
    static const u8 crc8[7] = { 0x59u, 0x37u, 0x79u, 0xB8u, 0xCBu, 0x8Cu, 0x74u };
    static const u8 crc8h2f[7] = { 0x12u, 0xC2u, 0xC6u, 0x77u, 0x11u, 0x33u, 0x6Cu };
    static const u16 crc16[7] = {
        0x84C0u, 0xD374u, 0x2023u, 0xB8F9u, 0xF53Fu, 0x0745u, 0x1D0Fu };
    static const u16 crc16arc[7] = {
        0x0000u, 0xC2E1u, 0x0BE3u, 0x6CCFu, 0xAE98u, 0xE24Eu, 0x9401u };
    static const u32 crc32[7] = {
        0x2144DF1Cu, 0x24AB9D77u, 0xB6C9B287u, 0x32A06212u,
        0xB0AE863Du, 0x9CDEA29Bu, 0xFFFFFFFFu };
    static const u32 crc32p4[7] = {
        0x6FB32240u, 0x4F721A25u, 0x20662DF8u, 0x9BD7996Eu,
        0xA65A343Du, 0xEE688A78u, 0xFFFFFFFFu };
    static const u64 crc64[7] = {
        0xF4A586351E1B9F4BULL, 0x319C27668164F1C6ULL, 0x54C5D0F7667C1575ULL,
        0xA63822BE7E0704E6ULL, 0x701ECEB219A8E5D5ULL, 0x5FAA96A9B59F3E4EULL,
        0xFFFFFFFF00000000ULL };
    bool ok8 = true, ok8h2f = true, ok16 = true, ok16arc = true;
    bool ok32 = true, ok32p4 = true, ok64 = true;
    usize i;
    for (i = 0u; i < 7u; i++) {
        if (crc8_sae_j1850(data[i], lens[i]) != crc8[i]) { ok8 = false; }
        if (crc8_autosar(data[i], lens[i]) != crc8h2f[i]) { ok8h2f = false; }
        if (crc16_ibm_3740(data[i], lens[i]) != crc16[i]) { ok16 = false; }
        if (crc16_arc(data[i], lens[i]) != crc16arc[i]) { ok16arc = false; }
        if (crc32_iso_hdlc(data[i], lens[i]) != crc32[i]) { ok32 = false; }
        if (crc32_autosar(data[i], lens[i]) != crc32p4[i]) { ok32p4 = false; }
        if (crc64_xz(data[i], lens[i]) != crc64[i]) { ok64 = false; }
    }
    EXPECT(ok8);
    EXPECT(ok8h2f);
    EXPECT(ok16);
    EXPECT(ok16arc);
    EXPECT(ok32);
    EXPECT(ok32p4);
    EXPECT(ok64);
}

TEST(pieces) {
    usize i;
    for (i = 0u; i < N_VARIANTS; i++) {
        const Variant* v = &VARIANTS[i];
        bool ok = true;
        usize k, j;
        for (k = 0u; k <= 9u; k++) {
            u64 c = v->upd(v->one(CHECK_MSG, k), &CHECK_MSG[k], 9u - k);
            if (c != v->check) { ok = false; }
        }
        for (k = 0u; k <= 9u; k++) {
            for (j = k; j <= 9u; j++) {
                u64 c = v->one(CHECK_MSG, k);
                c = v->upd(c, &CHECK_MSG[k], j - k);
                c = v->upd(c, &CHECK_MSG[j], 9u - j);
                if (c != v->check) { ok = false; }
            }
        }
        report(ok, v->name, ": continued from every split point", __LINE__);
    }
}

TEST(crc7_top_bit) {
    u8 c = crc7_mmc(CHECK_MSG, 4u);
    EXPECT(c < 0x80u);
    EXPECT(crc7_mmc_update((u8)(c | 0x80u), &CHECK_MSG[4], 5u) == 0x75u);
}

static u8 g_long[256];

TEST(reference_one_byte) {
    usize i;
    for (i = 0u; i < N_VARIANTS; i++) {
        const Variant* v = &VARIANTS[i];
        bool ok = true;
        u32 b;
        for (b = 0u; b < 256u; b++) {
            u8 byte = (u8)b;
            if (v->one(&byte, 1u) != reference(v, &byte, 1u)) { ok = false; }
        }
        report(ok, v->name, ": each one-byte message as the reference", __LINE__);
    }
}

TEST(reference_long) {
    u32 x = 12345u;
    usize i;
    for (i = 0u; i < sizeof g_long; i++) {
        x = (x * 1103515245u) + 12345u;      /* an LCG; its high byte */
        g_long[i] = (u8)(x >> 24u);
    }
    for (i = 0u; i < N_VARIANTS; i++) {
        const Variant* v = &VARIANTS[i];
        u64 whole = v->one(g_long, sizeof g_long);
        u64 c = v->one(NULL, 0u);
        usize at = 0u, step = 1u;
        while (at < sizeof g_long) {
            usize n = ((sizeof g_long) - at < step) ? (sizeof g_long) - at : step;
            c = v->upd(c, &g_long[at], n);
            at += n;
            step = (step % 7u) + 1u;
        }
        report(whole == reference(v, g_long, sizeof g_long), v->name,
               ": a 256-byte message as the reference", __LINE__);
        report(c == whole, v->name,
               ": the 256-byte message in pieces of 1 to 7 bytes", __LINE__);
    }
}

/* =========================================================================
 * Main
 * ====================================================================== */

/* A length without its bytes, for each function, by its message. */
TEST(contracts_fire) {
    #define NO_DATA FIRES_NULL(const u8*)
    EXPECT_FIRES((void)crc7_mmc(NO_DATA, 1u),          "crc7_mmc: NULL data with non-zero len");
    EXPECT_FIRES((void)crc7_mmc_update(0u, NO_DATA, 1u), "crc7_mmc_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc8_smbus(NO_DATA, 1u),        "crc8_smbus: NULL data with non-zero len");
    EXPECT_FIRES((void)crc8_smbus_update(0u, NO_DATA, 1u), "crc8_smbus_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc8_sae_j1850(NO_DATA, 1u),    "crc8_sae_j1850: NULL data with non-zero len");
    EXPECT_FIRES((void)crc8_sae_j1850_update(0u, NO_DATA, 1u), "crc8_sae_j1850_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc8_autosar(NO_DATA, 1u),      "crc8_autosar: NULL data with non-zero len");
    EXPECT_FIRES((void)crc8_autosar_update(0u, NO_DATA, 1u), "crc8_autosar_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc16_ibm_3740(NO_DATA, 1u),    "crc16_ibm_3740: NULL data with non-zero len");
    EXPECT_FIRES((void)crc16_ibm_3740_update(0u, NO_DATA, 1u), "crc16_ibm_3740_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc16_xmodem(NO_DATA, 1u),      "crc16_xmodem: NULL data with non-zero len");
    EXPECT_FIRES((void)crc16_xmodem_update(0u, NO_DATA, 1u), "crc16_xmodem_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc16_kermit(NO_DATA, 1u),      "crc16_kermit: NULL data with non-zero len");
    EXPECT_FIRES((void)crc16_kermit_update(0u, NO_DATA, 1u), "crc16_kermit_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc16_modbus(NO_DATA, 1u),      "crc16_modbus: NULL data with non-zero len");
    EXPECT_FIRES((void)crc16_modbus_update(0u, NO_DATA, 1u), "crc16_modbus_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc16_arc(NO_DATA, 1u),         "crc16_arc: NULL data with non-zero len");
    EXPECT_FIRES((void)crc16_arc_update(0u, NO_DATA, 1u), "crc16_arc_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc32_iso_hdlc(NO_DATA, 1u),    "crc32_iso_hdlc: NULL data with non-zero len");
    EXPECT_FIRES((void)crc32_iso_hdlc_update(0u, NO_DATA, 1u), "crc32_iso_hdlc_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc32_iscsi(NO_DATA, 1u),       "crc32_iscsi: NULL data with non-zero len");
    EXPECT_FIRES((void)crc32_iscsi_update(0u, NO_DATA, 1u), "crc32_iscsi_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc32_autosar(NO_DATA, 1u),     "crc32_autosar: NULL data with non-zero len");
    EXPECT_FIRES((void)crc32_autosar_update(0u, NO_DATA, 1u), "crc32_autosar_update: NULL data with non-zero len");
    EXPECT_FIRES((void)crc64_xz(NO_DATA, 1u),          "crc64_xz: NULL data with non-zero len");
    EXPECT_FIRES((void)crc64_xz_update(0u, NO_DATA, 1u), "crc64_xz_update: NULL data with non-zero len");
    EXPECT_SILENT((void)crc32_iso_hdlc(NO_DATA, FIRES_ZERO));
    #undef NO_DATA
}

int main(void) {
    RUN(reference_model);
    RUN(check_values);
    RUN(residues);
    RUN(no_bytes);
    RUN(autosar_vectors);
    RUN(pieces);
    RUN(crc7_top_bit);
    RUN(reference_one_byte);
    RUN(reference_long);
    RUN(contracts_fire);

    printf("\ncrc_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}

#else /* CANON_FUZZING */

/* =========================================================================
 * Fuzz twin: each CRC against the reference, and continued at a split
 * point the input's first byte chooses
 * ====================================================================== */

int LLVMFuzzerTestOneInput(const unsigned char* data, size_t size) {
    usize i;
    usize split;
    if (size == 0u) { return 0; }
    split = (usize)data[0] % ((usize)size + 1u);
    for (i = 0u; i < N_VARIANTS; i++) {
        const Variant* v = &VARIANTS[i];
        u64 whole = v->one(data, (usize)size);
        if (whole != reference(v, data, (usize)size)) { __builtin_trap(); }
        if (v->upd(v->one(data, split), &data[split], (usize)size - split) != whole) {
            __builtin_trap();
        }
    }
    return 0;
}

#endif /* CANON_FUZZING */
