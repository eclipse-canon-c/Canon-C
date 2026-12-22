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

## Release plan: v2.0.0

The next release is v2.0.0, the project's first at the Eclipse Foundation,
planned for the first half of 2027. The date may move; the conditions below
do not.

It is a major release because a program written for v1.3.0 has names to
change ("Since v1.3.0", below), and a breaking change asks for one
(`CONTRIBUTING.md`). It is also the first under the MIT License: v1.3.0 is
under MPL-2.0, all but six files of it.

**Before it:**

- [ ] The Eclipse Foundation's progress review 2027.01 has passed, after
      which the project may release for a year, and the licence the
      Foundation records for the project agrees with `LICENSE`.
- [ ] Every file carries its copyright and licence notice.
- [ ] `algo/` and `util/`, which are tested but not proved, have been
      reviewed function by function against what their comments promise.
- [ ] "Since v1.3.0" is complete: each change a program has to follow, and
      what to write instead.
- [ ] A release candidate, `v2.0.0-rc1`, has been out for at least four
      weeks, and every report on it has an answer.
- [ ] Every workflow that a push runs passes on the commit released.

**With it:** the tagged sources on GitHub, labelled as incubating, as the
Foundation asks of a project in that phase; a software bill of materials
(SBOM); and the state of its checks, `docs/status.md` at that commit.

**After it:** a CMake target to link, with `find_package` and a pkg-config
file, then the package managers (`docs/for-future.md`), and the
certification package (issue #15).

A change to this plan is made here and announced on the project's mailing
list, [canon-c-dev](https://accounts.eclipse.org/mailing-list/canon-c-dev).

## Since v1.3.0

Changes on `master` that a caller of v1.3.0 can observe; v1.3.0 itself is
not changed.

### Names and files to change

| in v1.3.0 | now |
|---|---|
| `core/primitives/limits.h` | the types' limits are in `core/primitives/types.h`, the sizes, alignments and capacities in `core/primitives/sizes.h`, the pointer tags' constants in `core/primitives/ptr.h` (VERIFY-140) |
| `util/time.h` | `util/stopwatch.h` (VERIFY-143) |
| `canon_vec_T`, `canon_deque_T`, `canon_stack_T`, `canon_queue_T`, and their functions | `vec_T`, `deque_T`, `stack_T`, `queue_T`: `canon_vec_int_push` is `vec_int_push` |
| `hm_key_t`, `hm_val_t` | `hashmap_key_t`, `hashmap_val_t`, or with the map's own prefix where it has one: `option_hm_val_t` is `option_hashmap_val_t` (VERIFY-054) |
| `CANON_C_DEFINE_OPTION`, `CANON_C_DEFINE_RESULT` | `CANON_OPTION`, `CANON_RESULT` |
| `CANON_OPTION(usize)` before `data/bitset.h` | nothing: the header makes it. A program that makes it first defines `CANON_OPTION_USIZE_DEFINED` too |
| `SCOPE_DEFER { cleanup; }`, `defer { cleanup; }` | `DEFER(cleanup) { body }`. The old form ran the cleanup where it stood; this one runs it after the body, but not if a `break`, a `return` or a `goto` leaves the body (`core/scope.h`) |
| `REGION_SCOPE(r)` | `region_begin(&r)` and `region_end(&r)` (`core/region.h` says why) |
| `CANON_PANIC(msg)`, defined by the program | a handler, installed by `contract_set_handler()`: a panic is a failed contract |
| a `const` object given to a function that returns a writable view: `arena_as_bytes`, `arena_buffer_bytes`, `arena_free_bytes`, `pool_as_bytes`, `pool_reserved_bytes`, `bitset_as_bytes`, `pq_as_bytes`, `pq_T_as_bytes`, `stringbuf_as_bytes`, `stringbuf_buffer_bytes`, `pool_get` | the read-only view: the same name with `_cbytes` for `_bytes`, and `pool_get_const` (API-001) |

Checked on 2026-12-22 with v1.3.0's own 51 test programs, these names
changed in them (and in one a call of an internal function): 44 pass on
`master`; six fail, each only where it expects a behaviour that the next
list says has changed; the last tests `SCOPE_DEFER` itself.

### Behaviour

Each with its record. The changes made before VERIFY-173 are not all here
yet (the plan, above).

- **`smallvec_T_as_vec`** gives a view whose length is the smallvec's, where
  it was 0 and showed none of its elements (VERIFY-053).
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
- **`util/file.h`'s writes** return `ERR_IO_FAILED` where only closing the
  file reports that its content was not stored, as on a full disk. They
  returned Ok, and `file_write_all_atomic` had by then put the empty or cut
  temporary file in the good one's place (VERIFY-328).
- **`util/file.h`'s reads** give the whole of a file or stream, or None. A
  pipe longer than the arena's space was cut to it; one was not read at all
  where the arena's next allocation needed padding; and a file longer than a
  `long` counts, 2 GB on Windows, was read as `""`. A read that fails, and
  `file_read_all`'s scratch arena in any case, give the arena's space back
  (VERIFY-328).
- **`util/random.h`'s `random_seed`** starts where PCG's own C library
  does, `pcg32_srandom_r`: a seed and a stream give the numbers PCG's author
  publishes for them, and no longer those of v1.3.0 (VERIFY-328, the author's
  choice of 2026-12-22).
- **`util/str/str.h`'s `str_alloc_sub`** clamps any length to the rest of the
  string, `CANON_USIZE_MAX` too: where `start + len` passed `usize`, it
  returned None (VERIFY-328).
- **`util/str/intern.h`'s `intern_pool_init`** returns false for a capacity
  whose table's size passes `usize`, where it made a table too small for it,
  and where the arena has no room for the empty string, where it returned
  true without it (VERIFY-328).
- **`util/str/str_view.h`'s `str_view_from_len`** with a null pointer and a
  length is a failed contract, as `core/slice.h`'s `str_from` is
  (VERIFY-328).
- **`util/stopwatch.h` on Windows** measures an interval across the points
  where its counter times 10^9 passes 64 bits, every 31 minutes at 10 MHz.
  It came out as about 584 years (VERIFY-328).
