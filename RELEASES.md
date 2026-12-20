# Release Clarification

Early CANON-C releases document the evolution of the project
and may describe modules that were later reclassified or removed.

These releases should be read as:
- Historical snapshots
- Design exploration
- Progressive narrowing toward a canonical core

Only versions ≥ v1.2.0 are considered semantically frozen.

No released code has been retroactively changed.
Only documentation and classification have been clarified.

## Since v1.3.0

Changes on `master` that a caller of v1.3.0 can observe, each with its
record; v1.3.0 itself is not changed.

- **`ERR_EMPTY` (104)** is a new `Error`: a container holds no element to
  take or read. The pops of an empty container return it, where they
  returned `ERR_INVALID_STATE`: `vec`'s `pop` and `remove`, `deque`'s
  `pop_front` and `pop_back`, `stack`'s `pop` and `queue`'s `dequeue`
  (`docs/design-decisions.md`, API-002; VERIFY-173).
- **`util/file.h`'s `file_write_all` and `file_write_all_atomic`** return
  `ERR_NOT_FOUND` or `ERR_PERMISSION` where the C library's `errno` says
  so, and `ERR_IO_FAILED` otherwise, as before (API-002; VERIFY-173).
- **`core/slice.h`'s `bytes_equal` and `str_equal`** return true for two
  empty views wherever they point, where they returned false when one of
  the two pointers was null: `bytes_empty()` and `bytes_from(buf, 0)`,
  `str_empty()` and `str_from_cstr("")`. `semantics/borrow.h`'s
  `borrowed_str_eq`, which calls `str_equal`, follows (VERIFY-225).
- **`core/memory.h`'s `mem_equal_bytes`** does the same for `cbytes_t`:
  `cbytes_empty()` and `cbytes_from(buf, 0)` are equal, as its comment
  said; a null pointer with a length still equals no view at another
  pointer (VERIFY-226).
- **`core/primitives/checked.h`** uses GCC's `__builtin_add_overflow`,
  `__builtin_sub_overflow` and `__builtin_mul_overflow` from GCC 5, which
  added them, and its portable C under an older GCC, where it called
  them and they were not there; Clang keeps them. **`semantics/diag.h`**
  turns off `-Wformat-truncation` from GCC 7, which added the warning.
  NXP's GCC 4.9.4 for its e200 cores is such a GCC (VERIFY-284).
- **`semantics/diag.h`'s `diag_init`** names its first frame's first
  member in its initializer, where it wrote `{0}`: the same zeros, and
  GCC 4.9's `-Wmissing-braces` and `-Wmissing-field-initializers`, of
  `-Wall` and `-Wextra`, no longer warn wherever `diag.h` is included.
  What GCC before 7 still warns of, an address a caller passes to a
  macro that compares it with NULL: `docs/architectures.md`, the e200
  (VERIFY-285).
- **`core/primitives/saturating.h`** is new: `saturating_add_T`,
  `saturating_sub_T` and `saturating_mul_T` for each `T` of `u8`, `u16`,
  `u32`, `u64`, `usize`, `i8`, `i16`, `i32`, `i64` and `isize`, the exact
  result clamped to the type's range. Tier 0: it includes `types.h` alone
  (VERIFY-311). `saturating_mul_usize` and `saturating_mul_isize`
  multiply in the type twice as wide where the pointer width has 32 bits
  or fewer (VERIFY-314): at the MSP430's large model, TI's GCC 9.3.1
  compiled the comparison with a quotient into an overflow check that
  never fires, and no product saturated (VERIFY-313); on LEON3, Ubuntu's
  QEMU 8.2.2 divides by a negative SDIV divisor as if it were unsigned.
  Its test fails at RX at `-O2` and `-O3`, pinned: GCC 13.3 miscompiles
  the test's reference, not the header (`docs/verification.md`).
- **`util/crc.h`** is new: thirteen standard CRCs, each named by its
  entry in the CRC catalogue (reveng.sourceforge.io/crc-catalogue):
  AUTOSAR's seven, `crc8_sae_j1850`, `crc8_autosar`, `crc16_ibm_3740`,
  `crc16_arc`, `crc32_iso_hdlc`, `crc32_autosar` and `crc64_xz`, and six
  that Zephyr's `sys/crc.h` computes, `crc7_mmc`, `crc8_smbus`,
  `crc16_xmodem`, `crc16_kermit`, `crc16_modbus` and `crc32_iscsi`. Each
  has a one-shot function and an `_update` that continues it over data in
  pieces; each is computed bit by bit, with no table, and tested against
  the catalogue's check value and residue, and AUTOSAR's seven against
  the results AUTOSAR's specification publishes (VERIFY-317, the author's
  choices of 2026-12-21).
