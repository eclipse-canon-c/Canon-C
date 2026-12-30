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

#ifndef CANON_UTIL_CRC_H
#define CANON_UTIL_CRC_H

#include "core/primitives/types.h"
#include "core/primitives/contract.h"
#include "core/ownership.h"

/**
 * @file util/crc.h
 * @brief Thirteen standard CRCs, each named as the CRC catalogue names it
 *
 * Each function computes one CRC whose parameters are fixed and published:
 * its name is its entry in Greg Cook's "Catalogue of parametrised CRC
 * algorithms" (reveng.sourceforge.io/crc-catalogue), lowercased, so that a
 * name says exactly which CRC it is. A name such as "CRC-16/CCITT" does not:
 * libraries give it to at least two different CRCs (the catalogue's
 * CRC-16/KERMIT and CRC-16/IBM-3740). The set is AUTOSAR's CRC library's
 * seven and six that Zephyr's sys/crc.h computes (the author's choice of
 * 2026-12-21, VERIFY-317).
 *
 * The CRCs:
 * ────────────────────────────────────────────────────────────────────────────
 *   function         catalogue         width  poly                init    refl  xorout  check
 *   crc7_mmc         CRC-7/MMC             7  0x09                0x00    no    0x00    0x75
 *   crc8_smbus       CRC-8/SMBUS           8  0x07                0x00    no    0x00    0xF4
 *   crc8_sae_j1850   CRC-8/SAE-J1850       8  0x1D                0xFF    no    0xFF    0x4B
 *   crc8_autosar     CRC-8/AUTOSAR         8  0x2F                0xFF    no    0xFF    0xDF
 *   crc16_ibm_3740   CRC-16/IBM-3740      16  0x1021              0xFFFF  no    0x0000  0x29B1
 *   crc16_xmodem     CRC-16/XMODEM        16  0x1021              0x0000  no    0x0000  0x31C3
 *   crc16_kermit     CRC-16/KERMIT        16  0x1021              0x0000  yes   0x0000  0x2189
 *   crc16_modbus     CRC-16/MODBUS        16  0x8005              0xFFFF  yes   0x0000  0x4B37
 *   crc16_arc        CRC-16/ARC           16  0x8005              0x0000  yes   0x0000  0xBB3D
 *   crc32_iso_hdlc   CRC-32/ISO-HDLC      32  0x04C11DB7          ~0      yes   ~0      0xCBF43926
 *   crc32_iscsi      CRC-32/ISCSI         32  0x1EDC6F41          ~0      yes   ~0      0xE3069283
 *   crc32_autosar    CRC-32/AUTOSAR       32  0xF4ACFB13          ~0      yes   ~0      0x1697D06A
 *   crc64_xz         CRC-64/XZ            64  0x42F0E1EBA9EA3693  ~0      yes   ~0      0x995DC9BBDF1939FA
 *
 *   "refl": input and output reflected (the catalogue's refin and refout,
 *   equal for all thirteen). "~0": every bit set. "check": the CRC of the
 *   nine ASCII bytes "123456789", the catalogue's check value.
 *
 * Other names for them:
 * ────────────────────────────────────────────────────────────────────────────
 *   crc7_mmc         CRC-7; the CRC of SD and MMC cards' commands
 *   crc8_smbus       CRC-8
 *   crc8_sae_j1850   AUTOSAR's Crc_CalculateCRC8
 *   crc8_autosar     AUTOSAR's Crc_CalculateCRC8H2F
 *   crc16_ibm_3740   CRC-16/CCITT-FALSE, CRC-16/AUTOSAR; AUTOSAR's Crc_CalculateCRC16
 *   crc16_xmodem     CRC-16/ACORN, CRC-16/LTE, CRC-16/V-41-MSB, ZMODEM
 *   crc16_kermit     CRC-16/CCITT, CRC-16/CCITT-TRUE, CRC-16/BLUETOOTH, CRC-CCITT
 *   crc16_modbus     MODBUS
 *   crc16_arc        CRC-16, CRC-16/LHA, CRC-IBM; AUTOSAR's Crc_CalculateCRC16ARC
 *   crc32_iso_hdlc   CRC-32, PKZIP, CRC-32/V-42; AUTOSAR's Crc_CalculateCRC32
 *   crc32_iscsi      CRC-32C, CRC-32/CASTAGNOLI, CRC-32/NVME
 *   crc32_autosar    AUTOSAR's Crc_CalculateCRC32P4
 *   crc64_xz         CRC-64/GO-ECMA; AUTOSAR's Crc_CalculateCRC64
 *
 *   By Zephyr's documentation of sys/crc.h: crc7_be(0, d, n) is
 *   crc7_mmc(d, n) shifted left by one; crc8_ccitt(0x00, d, n) is
 *   crc8_smbus; crc16_itu_t(0xFFFF, d, n) is crc16_ibm_3740 and
 *   crc16_itu_t(0x0000, d, n) crc16_xmodem; crc16_ccitt(0x0000, d, n) is
 *   crc16_kermit; crc16_ansi is crc16_modbus; crc32_ieee is crc32_iso_hdlc;
 *   crc32_c(0, d, n, true, true) is crc32_iscsi.
 *
 * Data in pieces:
 * ────────────────────────────────────────────────────────────────────────────
 * Each CRC has two functions. crc16_kermit(data, len) is the CRC of len
 * bytes. crc16_kermit_update(crc, data, len) continues one: if crc is the
 * CRC of some bytes, the result is the CRC of those bytes followed by these.
 * So for a message that arrives in pieces:
 *
 *   u16 crc = crc16_kermit(first, first_len);
 *   crc = crc16_kermit_update(crc, second, second_len);
 *   crc = crc16_kermit_update(crc, third, third_len);
 *
 * gives crc16_kermit of the whole message. crc16_kermit(NULL, 0), the CRC
 * of no bytes, starts one with no first piece. crc7_mmc_update takes a
 * 7-bit CRC and ignores crc's top bit.
 *
 * How they are computed:
 * ────────────────────────────────────────────────────────────────────────────
 * - Bit by bit, eight steps a byte, with no table: no constant data and
 *   the smallest code, at the cost of speed on large buffers (the author's
 *   choice of 2026-12-21). Five loops serve the thirteen: for the CRCs not
 *   reflected, one at 8 and one at 16 bits, the register's top bit the
 *   polynomial's highest term (CRC-7 in the top seven bits of a byte); for
 *   the reflected ones, one at 16, 32 and 64 bits, the polynomial
 *   reflected, so that the register holds the CRC as it is returned.
 * - Byte by byte: the same results on any byte order and any int width.
 * - Every operation on unsigned operands: no undefined behaviour, no
 *   division, no compiler builtin, no library call.
 * - Not cryptographic: a CRC detects accidental changes, not deliberate
 *   ones.
 *
 * Contracts:
 * ────────────────────────────────────────────────────────────────────────────
 * - data may be NULL only when len is 0 — violated → contract abort
 *   (require_msg); len 0 returns the CRC of no bytes, or crc unchanged
 */

/* ────────────────────────────────────────────────────────────────────────────
   The five loops — internal
   ──────────────────────────────────────────────────────────────────────────── */

/*@ // A CRC as its definition has it, bit by bit: one step takes the register's
    // outgoing bit, and adds the polynomial where that bit was 1; a byte is added to
    // the register, then eight steps. One set for each of the five registers.
    logic integer crc_msb8_bit(integer r, integer poly) = (r & 0x80) != 0 ? (u8)((u8)(r << 1) ^ poly) : (u8)(r << 1);
    axiomatic Crc_msb8 {
      logic integer crc_msb8_bits(integer r, integer poly, integer k);
      axiom crc_msb8_bits_none: \forall integer r, poly; crc_msb8_bits(r, poly, 0) == r;
      axiom crc_msb8_bits_next: \forall integer r, poly, k; 0 <= k ==>
        crc_msb8_bits(r, poly, k + 1) == crc_msb8_bit(crc_msb8_bits(r, poly, k), poly);
      logic integer crc_msb8_run{L}(integer reg, integer poly, u8* data, integer n) reads data[0 .. n - 1];
      axiom crc_msb8_run_none{L}: \forall integer reg, poly, u8* data; crc_msb8_run(reg, poly, data, 0) == reg;
      axiom crc_msb8_run_next{L}: \forall integer reg, poly, u8* data, integer n; 0 <= n ==>
        crc_msb8_run(reg, poly, data, n + 1) == crc_msb8_bits((u8)(crc_msb8_run(reg, poly, data, n) ^ data[n]), poly, 8);
    }
    logic integer crc_msb16_bit(integer r, integer poly) = (r & 0x8000) != 0 ? (u16)((u16)(r << 1) ^ poly) : (u16)(r << 1);
    axiomatic Crc_msb16 {
      logic integer crc_msb16_bits(integer r, integer poly, integer k);
      axiom crc_msb16_bits_none: \forall integer r, poly; crc_msb16_bits(r, poly, 0) == r;
      axiom crc_msb16_bits_next: \forall integer r, poly, k; 0 <= k ==>
        crc_msb16_bits(r, poly, k + 1) == crc_msb16_bit(crc_msb16_bits(r, poly, k), poly);
      logic integer crc_msb16_run{L}(integer reg, integer poly, u8* data, integer n) reads data[0 .. n - 1];
      axiom crc_msb16_run_none{L}: \forall integer reg, poly, u8* data; crc_msb16_run(reg, poly, data, 0) == reg;
      axiom crc_msb16_run_next{L}: \forall integer reg, poly, u8* data, integer n; 0 <= n ==>
        crc_msb16_run(reg, poly, data, n + 1) == crc_msb16_bits((u16)(crc_msb16_run(reg, poly, data, n) ^ (u16)((u16)data[n] << 8)), poly, 8);
    }
    logic integer crc_lsb16_bit(integer r, integer poly) = (r & 1) != 0 ? (u16)((u16)(r >> 1) ^ poly) : (u16)(r >> 1);
    axiomatic Crc_lsb16 {
      logic integer crc_lsb16_bits(integer r, integer poly, integer k);
      axiom crc_lsb16_bits_none: \forall integer r, poly; crc_lsb16_bits(r, poly, 0) == r;
      axiom crc_lsb16_bits_next: \forall integer r, poly, k; 0 <= k ==>
        crc_lsb16_bits(r, poly, k + 1) == crc_lsb16_bit(crc_lsb16_bits(r, poly, k), poly);
      logic integer crc_lsb16_run{L}(integer reg, integer poly, u8* data, integer n) reads data[0 .. n - 1];
      axiom crc_lsb16_run_none{L}: \forall integer reg, poly, u8* data; crc_lsb16_run(reg, poly, data, 0) == reg;
      axiom crc_lsb16_run_next{L}: \forall integer reg, poly, u8* data, integer n; 0 <= n ==>
        crc_lsb16_run(reg, poly, data, n + 1) == crc_lsb16_bits((u16)(crc_lsb16_run(reg, poly, data, n) ^ (u16)data[n]), poly, 8);
    }
    logic integer crc_lsb32_bit(integer r, integer poly) = (r & 1) != 0 ? (u32)((u32)(r >> 1) ^ poly) : (u32)(r >> 1);
    axiomatic Crc_lsb32 {
      logic integer crc_lsb32_bits(integer r, integer poly, integer k);
      axiom crc_lsb32_bits_none: \forall integer r, poly; crc_lsb32_bits(r, poly, 0) == r;
      axiom crc_lsb32_bits_next: \forall integer r, poly, k; 0 <= k ==>
        crc_lsb32_bits(r, poly, k + 1) == crc_lsb32_bit(crc_lsb32_bits(r, poly, k), poly);
      logic integer crc_lsb32_run{L}(integer reg, integer poly, u8* data, integer n) reads data[0 .. n - 1];
      axiom crc_lsb32_run_none{L}: \forall integer reg, poly, u8* data; crc_lsb32_run(reg, poly, data, 0) == reg;
      axiom crc_lsb32_run_next{L}: \forall integer reg, poly, u8* data, integer n; 0 <= n ==>
        crc_lsb32_run(reg, poly, data, n + 1) == crc_lsb32_bits((u32)(crc_lsb32_run(reg, poly, data, n) ^ (u32)data[n]), poly, 8);
    }
    logic integer crc_lsb64_bit(integer r, integer poly) = (r & 1) != 0 ? (u64)((u64)(r >> 1) ^ poly) : (u64)(r >> 1);
    axiomatic Crc_lsb64 {
      logic integer crc_lsb64_bits(integer r, integer poly, integer k);
      axiom crc_lsb64_bits_none: \forall integer r, poly; crc_lsb64_bits(r, poly, 0) == r;
      axiom crc_lsb64_bits_next: \forall integer r, poly, k; 0 <= k ==>
        crc_lsb64_bits(r, poly, k + 1) == crc_lsb64_bit(crc_lsb64_bits(r, poly, k), poly);
      logic integer crc_lsb64_run{L}(integer reg, integer poly, u8* data, integer n) reads data[0 .. n - 1];
      axiom crc_lsb64_run_none{L}: \forall integer reg, poly, u8* data; crc_lsb64_run(reg, poly, data, 0) == reg;
      axiom crc_lsb64_run_next{L}: \forall integer reg, poly, u8* data, integer n; 0 <= n ==>
        crc_lsb64_run(reg, poly, data, n + 1) == crc_lsb64_bits((u64)(crc_lsb64_run(reg, poly, data, n) ^ (u64)data[n]), poly, 8);
    }
 */

/**
 * @brief Runs len bytes through an 8-bit register, most significant bit first
 *
 * @param reg  The register before the bytes
 * @param poly The polynomial without its x^8 term (CRC-7's shifted left by one)
 * @param data The bytes (NULL only when len is 0)
 * @param len  Their count
 * @return The register after the bytes
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_msb8_run(reg, poly, data, len);
 */
static inline u8 crc_msb8_(u8 reg, u8 poly, borrowed(const u8*) data, usize len) {
    u8 r = reg;
    /*@ loop invariant 0 <= i <= len;
        loop invariant bytes: r == crc_msb8_run(reg, poly, data, i);
        loop assigns i, r;
        loop variant len - i;
     */
    for (usize i = 0u; i < len; i++) {
        r = (u8)(r ^ data[i]);
        /*@ ghost u8 start = r; */
        /*@ loop invariant 0 <= k <= 8;
            loop invariant bits: r == crc_msb8_bits(start, poly, k);
            loop assigns k, r;
            loop variant 8 - k;
         */
        for (u32 k = 0u; k < 8u; k++) {
            if ((r & 0x80u) != 0u) {
                r = (u8)((u8)(r << 1u) ^ poly);
            } else {
                r = (u8)(r << 1u);
            }
        }
    }
    return r;
}

/**
 * @brief Runs len bytes through a 16-bit register, most significant bit first
 *
 * @param reg  The register before the bytes
 * @param poly The polynomial without its x^16 term
 * @param data The bytes (NULL only when len is 0)
 * @param len  Their count
 * @return The register after the bytes
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_msb16_run(reg, poly, data, len);
 */
static inline u16 crc_msb16_(u16 reg, u16 poly, borrowed(const u8*) data, usize len) {
    u16 r = reg;
    /*@ loop invariant 0 <= i <= len;
        loop invariant bytes: r == crc_msb16_run(reg, poly, data, i);
        loop assigns i, r;
        loop variant len - i;
     */
    for (usize i = 0u; i < len; i++) {
        r = (u16)(r ^ (u16)((u16)data[i] << 8u));
        /*@ ghost u16 start = r; */
        /*@ loop invariant 0 <= k <= 8;
            loop invariant bits: r == crc_msb16_bits(start, poly, k);
            loop assigns k, r;
            loop variant 8 - k;
         */
        for (u32 k = 0u; k < 8u; k++) {
            if ((r & 0x8000u) != 0u) {
                r = (u16)((u16)(r << 1u) ^ poly);
            } else {
                r = (u16)(r << 1u);
            }
        }
    }
    return r;
}

/**
 * @brief Runs len bytes through a 16-bit register, least significant bit first
 *
 * @param reg   The register before the bytes, reflected
 * @param rpoly The polynomial without its x^16 term, reflected
 * @param data  The bytes (NULL only when len is 0)
 * @param len   Their count
 * @return The register after the bytes, reflected
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_lsb16_run(reg, rpoly, data, len);
 */
static inline u16 crc_lsb16_(u16 reg, u16 rpoly, borrowed(const u8*) data, usize len) {
    u16 r = reg;
    /*@ loop invariant 0 <= i <= len;
        loop invariant bytes: r == crc_lsb16_run(reg, rpoly, data, i);
        loop assigns i, r;
        loop variant len - i;
     */
    for (usize i = 0u; i < len; i++) {
        r = (u16)(r ^ (u16)data[i]);
        /*@ ghost u16 start = r; */
        /*@ loop invariant 0 <= k <= 8;
            loop invariant bits: r == crc_lsb16_bits(start, rpoly, k);
            loop assigns k, r;
            loop variant 8 - k;
         */
        for (u32 k = 0u; k < 8u; k++) {
            if ((r & 1u) != 0u) {
                r = (u16)((u16)(r >> 1u) ^ rpoly);
            } else {
                r = (u16)(r >> 1u);
            }
        }
    }
    return r;
}

/**
 * @brief Runs len bytes through a 32-bit register, least significant bit first
 *
 * @param reg   The register before the bytes, reflected
 * @param rpoly The polynomial without its x^32 term, reflected
 * @param data  The bytes (NULL only when len is 0)
 * @param len   Their count
 * @return The register after the bytes, reflected
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_lsb32_run(reg, rpoly, data, len);
 */
static inline u32 crc_lsb32_(u32 reg, u32 rpoly, borrowed(const u8*) data, usize len) {
    u32 r = reg;
    /*@ loop invariant 0 <= i <= len;
        loop invariant bytes: r == crc_lsb32_run(reg, rpoly, data, i);
        loop assigns i, r;
        loop variant len - i;
     */
    for (usize i = 0u; i < len; i++) {
        r ^= (u32)data[i];
        /*@ ghost u32 start = r; */
        /*@ loop invariant 0 <= k <= 8;
            loop invariant bits: r == crc_lsb32_bits(start, rpoly, k);
            loop assigns k, r;
            loop variant 8 - k;
         */
        for (u32 k = 0u; k < 8u; k++) {
            if ((r & 1u) != 0u) {
                r = (r >> 1u) ^ rpoly;
            } else {
                r = r >> 1u;
            }
        }
    }
    return r;
}

/**
 * @brief Runs len bytes through a 64-bit register, least significant bit first
 *
 * @param reg   The register before the bytes, reflected
 * @param rpoly The polynomial without its x^64 term, reflected
 * @param data  The bytes (NULL only when len is 0)
 * @param len   Their count
 * @return The register after the bytes, reflected
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_lsb64_run(reg, rpoly, data, len);
 */
static inline u64 crc_lsb64_(u64 reg, u64 rpoly, borrowed(const u8*) data, usize len) {
    u64 r = reg;
    /*@ loop invariant 0 <= i <= len;
        loop invariant bytes: r == crc_lsb64_run(reg, rpoly, data, i);
        loop assigns i, r;
        loop variant len - i;
     */
    for (usize i = 0u; i < len; i++) {
        r ^= (u64)data[i];
        /*@ ghost u64 start = r; */
        /*@ loop invariant 0 <= k <= 8;
            loop invariant bits: r == crc_lsb64_bits(start, rpoly, k);
            loop assigns k, r;
            loop variant 8 - k;
         */
        for (u32 k = 0u; k < 8u; k++) {
            if ((r & 1u) != 0u) {
                r = (r >> 1u) ^ rpoly;
            } else {
                r = r >> 1u;
            }
        }
    }
    return r;
}

/* ────────────────────────────────────────────────────────────────────────────
   7 and 8 bits
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief CRC-7/MMC of len bytes: SD and MMC cards' command CRC
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC, 7 bits, in the low bits of the result (check: 0x75)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (u8)(crc_msb8_run(0x00, 0x12, data, len) >> 1);
 */
static inline u8 crc7_mmc(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc7_mmc: NULL data with non-zero len");
    return (u8)(crc_msb8_(0x00u, 0x12u, data, len) >> 1u);
}

/**
 * @brief Continues a CRC-7/MMC with len more bytes
 *
 * @param crc  The CRC-7/MMC of the bytes before (its top bit ignored)
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-7/MMC of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (u8)(crc_msb8_run((u8)(crc << 1), 0x12, data, len) >> 1);
 */
static inline u8 crc7_mmc_update(u8 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc7_mmc_update: NULL data with non-zero len");
    return (u8)(crc_msb8_((u8)(crc << 1u), 0x12u, data, len) >> 1u);
}

/**
 * @brief CRC-8/SMBUS of len bytes
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0xF4)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_msb8_run(0x00, 0x07, data, len);
 */
static inline u8 crc8_smbus(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc8_smbus: NULL data with non-zero len");
    return crc_msb8_(0x00u, 0x07u, data, len);
}

/**
 * @brief Continues a CRC-8/SMBUS with len more bytes
 *
 * @param crc  The CRC-8/SMBUS of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-8/SMBUS of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_msb8_run(crc, 0x07, data, len);
 */
static inline u8 crc8_smbus_update(u8 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc8_smbus_update: NULL data with non-zero len");
    return crc_msb8_(crc, 0x07u, data, len);
}

/**
 * @brief CRC-8/SAE-J1850 of len bytes: AUTOSAR's Crc_CalculateCRC8
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0x4B)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (u8)(crc_msb8_run(0xFF, 0x1D, data, len) ^ 0xFF);
 */
static inline u8 crc8_sae_j1850(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc8_sae_j1850: NULL data with non-zero len");
    return (u8)(crc_msb8_(0xFFu, 0x1Du, data, len) ^ 0xFFu);
}

/**
 * @brief Continues a CRC-8/SAE-J1850 with len more bytes
 *
 * @param crc  The CRC-8/SAE-J1850 of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-8/SAE-J1850 of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (u8)(crc_msb8_run((u8)(crc ^ 0xFF), 0x1D, data, len) ^ 0xFF);
 */
static inline u8 crc8_sae_j1850_update(u8 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc8_sae_j1850_update: NULL data with non-zero len");
    return (u8)(crc_msb8_((u8)(crc ^ 0xFFu), 0x1Du, data, len) ^ 0xFFu);
}

/**
 * @brief CRC-8/AUTOSAR of len bytes: AUTOSAR's Crc_CalculateCRC8H2F
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0xDF)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (u8)(crc_msb8_run(0xFF, 0x2F, data, len) ^ 0xFF);
 */
static inline u8 crc8_autosar(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc8_autosar: NULL data with non-zero len");
    return (u8)(crc_msb8_(0xFFu, 0x2Fu, data, len) ^ 0xFFu);
}

/**
 * @brief Continues a CRC-8/AUTOSAR with len more bytes
 *
 * @param crc  The CRC-8/AUTOSAR of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-8/AUTOSAR of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (u8)(crc_msb8_run((u8)(crc ^ 0xFF), 0x2F, data, len) ^ 0xFF);
 */
static inline u8 crc8_autosar_update(u8 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc8_autosar_update: NULL data with non-zero len");
    return (u8)(crc_msb8_((u8)(crc ^ 0xFFu), 0x2Fu, data, len) ^ 0xFFu);
}

/* ────────────────────────────────────────────────────────────────────────────
   16 bits
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief CRC-16/IBM-3740 of len bytes: CRC-16/CCITT-FALSE, AUTOSAR's
 *        Crc_CalculateCRC16
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0x29B1)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_msb16_run(0xFFFF, 0x1021, data, len);
 */
static inline u16 crc16_ibm_3740(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc16_ibm_3740: NULL data with non-zero len");
    return crc_msb16_(0xFFFFu, 0x1021u, data, len);
}

/**
 * @brief Continues a CRC-16/IBM-3740 with len more bytes
 *
 * @param crc  The CRC-16/IBM-3740 of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-16/IBM-3740 of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_msb16_run(crc, 0x1021, data, len);
 */
static inline u16 crc16_ibm_3740_update(u16 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc16_ibm_3740_update: NULL data with non-zero len");
    return crc_msb16_(crc, 0x1021u, data, len);
}

/**
 * @brief CRC-16/XMODEM of len bytes
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0x31C3)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_msb16_run(0x0000, 0x1021, data, len);
 */
static inline u16 crc16_xmodem(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc16_xmodem: NULL data with non-zero len");
    return crc_msb16_(0x0000u, 0x1021u, data, len);
}

/**
 * @brief Continues a CRC-16/XMODEM with len more bytes
 *
 * @param crc  The CRC-16/XMODEM of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-16/XMODEM of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_msb16_run(crc, 0x1021, data, len);
 */
static inline u16 crc16_xmodem_update(u16 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc16_xmodem_update: NULL data with non-zero len");
    return crc_msb16_(crc, 0x1021u, data, len);
}

/**
 * @brief CRC-16/KERMIT of len bytes: CRC-16/CCITT, CRC-16/CCITT-TRUE
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0x2189)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_lsb16_run(0x0000, 0x8408, data, len);
 */
static inline u16 crc16_kermit(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc16_kermit: NULL data with non-zero len");
    return crc_lsb16_(0x0000u, 0x8408u, data, len);
}

/**
 * @brief Continues a CRC-16/KERMIT with len more bytes
 *
 * @param crc  The CRC-16/KERMIT of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-16/KERMIT of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_lsb16_run(crc, 0x8408, data, len);
 */
static inline u16 crc16_kermit_update(u16 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc16_kermit_update: NULL data with non-zero len");
    return crc_lsb16_(crc, 0x8408u, data, len);
}

/**
 * @brief CRC-16/MODBUS of len bytes
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0x4B37)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_lsb16_run(0xFFFF, 0xA001, data, len);
 */
static inline u16 crc16_modbus(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc16_modbus: NULL data with non-zero len");
    return crc_lsb16_(0xFFFFu, 0xA001u, data, len);
}

/**
 * @brief Continues a CRC-16/MODBUS with len more bytes
 *
 * @param crc  The CRC-16/MODBUS of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-16/MODBUS of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_lsb16_run(crc, 0xA001, data, len);
 */
static inline u16 crc16_modbus_update(u16 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc16_modbus_update: NULL data with non-zero len");
    return crc_lsb16_(crc, 0xA001u, data, len);
}

/**
 * @brief CRC-16/ARC of len bytes: CRC-16, AUTOSAR's Crc_CalculateCRC16ARC
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0xBB3D)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_lsb16_run(0x0000, 0xA001, data, len);
 */
static inline u16 crc16_arc(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc16_arc: NULL data with non-zero len");
    return crc_lsb16_(0x0000u, 0xA001u, data, len);
}

/**
 * @brief Continues a CRC-16/ARC with len more bytes
 *
 * @param crc  The CRC-16/ARC of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-16/ARC of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == crc_lsb16_run(crc, 0xA001, data, len);
 */
static inline u16 crc16_arc_update(u16 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc16_arc_update: NULL data with non-zero len");
    return crc_lsb16_(crc, 0xA001u, data, len);
}

/* ────────────────────────────────────────────────────────────────────────────
   32 and 64 bits
   ──────────────────────────────────────────────────────────────────────────── */

/**
 * @brief CRC-32/ISO-HDLC of len bytes: CRC-32, AUTOSAR's Crc_CalculateCRC32
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0xCBF43926)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (crc_lsb32_run(0xFFFFFFFF, 0xEDB88320, data, len) ^ 0xFFFFFFFF);
 */
static inline u32 crc32_iso_hdlc(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc32_iso_hdlc: NULL data with non-zero len");
    return crc_lsb32_(0xFFFFFFFFu, 0xEDB88320u, data, len) ^ 0xFFFFFFFFu;
}

/**
 * @brief Continues a CRC-32/ISO-HDLC with len more bytes
 *
 * @param crc  The CRC-32/ISO-HDLC of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-32/ISO-HDLC of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (crc_lsb32_run(crc ^ 0xFFFFFFFF, 0xEDB88320, data, len) ^ 0xFFFFFFFF);
 */
static inline u32 crc32_iso_hdlc_update(u32 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc32_iso_hdlc_update: NULL data with non-zero len");
    return crc_lsb32_(crc ^ 0xFFFFFFFFu, 0xEDB88320u, data, len) ^ 0xFFFFFFFFu;
}

/**
 * @brief CRC-32/ISCSI of len bytes: CRC-32C, Castagnoli's
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0xE3069283)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (crc_lsb32_run(0xFFFFFFFF, 0x82F63B78, data, len) ^ 0xFFFFFFFF);
 */
static inline u32 crc32_iscsi(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc32_iscsi: NULL data with non-zero len");
    return crc_lsb32_(0xFFFFFFFFu, 0x82F63B78u, data, len) ^ 0xFFFFFFFFu;
}

/**
 * @brief Continues a CRC-32/ISCSI with len more bytes
 *
 * @param crc  The CRC-32/ISCSI of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-32/ISCSI of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (crc_lsb32_run(crc ^ 0xFFFFFFFF, 0x82F63B78, data, len) ^ 0xFFFFFFFF);
 */
static inline u32 crc32_iscsi_update(u32 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc32_iscsi_update: NULL data with non-zero len");
    return crc_lsb32_(crc ^ 0xFFFFFFFFu, 0x82F63B78u, data, len) ^ 0xFFFFFFFFu;
}

/**
 * @brief CRC-32/AUTOSAR of len bytes: AUTOSAR's Crc_CalculateCRC32P4
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0x1697D06A)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (crc_lsb32_run(0xFFFFFFFF, 0xC8DF352F, data, len) ^ 0xFFFFFFFF);
 */
static inline u32 crc32_autosar(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc32_autosar: NULL data with non-zero len");
    return crc_lsb32_(0xFFFFFFFFu, 0xC8DF352Fu, data, len) ^ 0xFFFFFFFFu;
}

/**
 * @brief Continues a CRC-32/AUTOSAR with len more bytes
 *
 * @param crc  The CRC-32/AUTOSAR of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-32/AUTOSAR of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (crc_lsb32_run(crc ^ 0xFFFFFFFF, 0xC8DF352F, data, len) ^ 0xFFFFFFFF);
 */
static inline u32 crc32_autosar_update(u32 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc32_autosar_update: NULL data with non-zero len");
    return crc_lsb32_(crc ^ 0xFFFFFFFFu, 0xC8DF352Fu, data, len) ^ 0xFFFFFFFFu;
}

/**
 * @brief CRC-64/XZ of len bytes: AUTOSAR's Crc_CalculateCRC64
 *
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC (check: 0x995DC9BBDF1939FA)
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (crc_lsb64_run(0xFFFFFFFFFFFFFFFF, 0xC96C5795D7870F42, data, len) ^ 0xFFFFFFFFFFFFFFFF);
 */
static inline u64 crc64_xz(borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc64_xz: NULL data with non-zero len");
    return crc_lsb64_(0xFFFFFFFFFFFFFFFFULL, 0xC96C5795D7870F42ULL, data, len)
           ^ 0xFFFFFFFFFFFFFFFFULL;
}

/**
 * @brief Continues a CRC-64/XZ with len more bytes
 *
 * @param crc  The CRC-64/XZ of the bytes before
 * @param data The bytes (NULL only when len is 0 — contract)
 * @param len  Their count
 * @return The CRC-64/XZ of the bytes before followed by these
 */
/*@
    requires len == 0 || \valid_read(data + (0 .. len - 1));
    assigns  \nothing;
    ensures  \result == (crc_lsb64_run(crc ^ 0xFFFFFFFFFFFFFFFF, 0xC96C5795D7870F42, data, len) ^ 0xFFFFFFFFFFFFFFFF);
 */
static inline u64 crc64_xz_update(u64 crc, borrowed(const u8*) data, usize len) {
    require_msg((data != NULL) || (len == 0u), "crc64_xz_update: NULL data with non-zero len");
    return crc_lsb64_(crc ^ 0xFFFFFFFFFFFFFFFFULL, 0xC96C5795D7870F42ULL, data, len)
           ^ 0xFFFFFFFFFFFFFFFFULL;
}

#endif /* CANON_UTIL_CRC_H */
