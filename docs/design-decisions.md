<!--
  ============================================================================
  OWN-001 — Runtime lifetime substrate for owning containers
  ----------------------------------------------------------------------------

  Cross-references to confirm before pushing:
    - README anchor "Borrow lifetime — know when a borrowed value is still
      valid"  — verified present in the README example block.
    - README anchor "What about compile-time ownership enforcement?"
      — verified present; covers DEFINE_OWNED / DEFINE_BORROWED.
    - README anchor "Lifetime token types shared across owning modules"
      — verified present in the core/primitives/ getting-started section.
    - README anchor "From shared vocabulary to compositional verification"
      — verified present; positions the substrate as the runtime layer of
      the same compositional bet (§1, §7).
    - CMakeLists.txt comment block on CANON_LIFETIME (off/debug)
      — verified present; documents the ABI guarantee.
    - docs/verification.md, docs/deviations.md, docs/traceability.md
      — referenced as the canonical homes for VERIFY-NNN / MCDC-NNN entries.
      Non-macro substrate entries landed: VERIFY-009/-010/-011 and, closing
      the set, VERIFY-016 + MCDC-008 (borrow.h, CI #1110); §7 and §8 carry
      the ID-specific cross-references OWN-001 promised.
    - Release record for v1.3.0 — this project keeps NO CHANGELOG file, by
      design. The change record is the CI history itself: every landed
      commit has an Actions run carrying its verification, coverage and
      MISRA results, and the records in this directory cite those runs by
      number. `RELEASES.md` carries the versioning policy (the semantic
      freeze begins with v2.0.0). Cite a CI run or a commit SHA, never a
      CHANGELOG anchor.
    - OWN-002 — Arena/Pool restamp migration; shipped post-v1.3.0 at
      CI #944. See OWN-002 entry below.
  ============================================================================
-->

## OWN-001 — Runtime lifetime substrate for owning containers

This entry records the runtime lifetime substrate shipped in v1.3.0:
opt-in runtime tracking of borrow validity across container reset,
realloc, swap, and teardown, enabled by `CANON_LIFETIME=debug` and
byte-identical to v1.2.x in default builds. The substrate covers every
owning container type in `core/` and `data/` and composes with the
formally-verified primitive layer described in the README's
*"From shared vocabulary to compositional verification"* section.

| Field          | Value                                                             |
| -------------- | ----------------------------------------------------------------- |
| Status         | Shipped in v1.3.0                                                 |
| Merged at      | Phase 5 sequence: CI #936 (`55b6aaf`, bitset substrate), CI #937 (`302cf0f`, stringbuf substrate), CI #938 (`da6ed2e`, Phase 5 tests). v1.3.0 = state of master at `da6ed2e`. |
| Last green     | CI #938 across all 16 configs (8 default × `build` + 8 lifetime-debug × `lifetime-debug`, ubuntu/windows/macos × Release/Debug × default/lifetime-debug) at v1.3.0 ship. Subsequent extensions tracked under their own entries (see OWN-002 for the post-v1.3.0 Arena/Pool migration). |
| Scope          | All owning container types in `core/` and `data/`                 |
| Build knob     | `CANON_LIFETIME=off` (default) or `CANON_LIFETIME=debug` — see `CMakeLists.txt` |
| Verification   | Runtime-validated via `test/semantics/borrow_test.c` across all 16 configs. The non-macro substrate is now WP-verified end to end: `arena.h` (VERIFY-009), `pool.h` (VERIFY-010), `region.h` including `lifetime_assert_valid` (VERIFY-011), `lifetime.h` (VERIFY-021 — **at ladder level 4 only**; the "typedefs only" reading here predated the token generator landing in this header at CI #1243–#1245 and was already stale before VERIFY-021), and the non-macro surface of `semantics/borrow.h` (VERIFY-016, verified under the default `CANON_LIFETIME`-off configuration — the exact shipped ABI bodies). Macro-templated bodies were recorded as runtime-only by construction (see §7); that reading is corrected by VERIFY-025 — contracts now live inside the macro bodies for six families. |
| Cross-refs     | README sections *"Borrow lifetime — know when a borrowed value is still valid"*, *"What about compile-time ownership enforcement?"*, *"From shared vocabulary to compositional verification"*; `CMakeLists.txt` `CANON_LIFETIME` block; `docs/verification.md`, `docs/deviations.md`, `docs/traceability.md` (substrate VERIFY-NNN entries land here as headers get annotated); `RELEASES.md` plus the CI run history, which together serve as this project's change record in place of a CHANGELOG; OWN-002 (Arena/Pool restamp migration, shipped post-v1.3.0). |

### Phase chronology

| Phase | Dates           | Scope                                                                                                                | Marker commits / runs                                         |
| ----- | --------------- | -------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------- |
| 1     | May 11–13, 2026 | `lifetime.h` introduced; `arena`, `region`, `pool` instrumented; `lifetime_assert_valid` added to `region.h`         | CI #865 (`59ddf7d`) → CI #887                                 |
| 2     | May 15, 2026    | `dynvec`, `dynstring`, `smallvec` instrumented. Shipped with bare-address ID derivation; retrofitted later (see §5). | CI #888 → CI #903                                             |
| 3a    | May 15–16, 2026 | `vec` and `deque` instrumented. **Value-return ID collision discovered.** Per-TU counter pattern introduced.         | CI #905 → CI #919; key fix at CI #913 (`51f941b`)             |
| 3b    | May 16, 2026    | `priority_queue` and `hashmap` instrumented. Restamp-on-every-mutation contract for reordering containers.           | CI #923 → CI #929                                             |
| 4     | May 15–16, 2026 | End-to-end borrow tests in `test/semantics/borrow_test.c`. Interleaved with Phase 3 — tests landed per container.    | CI #919, #924, #928                                           |
| 5     | May 17, 2026    | `bitset` and `stringbuf` view-tracking. Phase 2 retrofit (XOR-constant → per-TU counter) landed as prep.             | Retrofit at CI #933–#935 (`ab59935`, `7393eb9`, `f5a6dfa`); Phase 5 substrate at CI #936 (`55b6aaf`, bitset) and CI #937 (`302cf0f`, stringbuf); Phase 5 tests at CI #938 (`da6ed2e`) |

Note: The Phase chronology covers Phases 1–5 of the v1.3.0 substrate
shipment. Post-v1.3.0 extensions are recorded under their own OWN-NNN
entries — the Arena/Pool restamp migration at CI #944 lives in OWN-002,
not in this table.

### 1. Context

Ownership annotations in Canon-C (`owned()`, `borrowed()`, `moved()`,
`dropped()` from `core/ownership.h`) are documentation at the source
level. C99 has no flow-sensitive type system that could promote them to
compile-time enforcement project-wide, and the README explicitly rejects
adding one: *"if behavior cannot be understood by reading the header, it
does not belong."* `DEFINE_OWNED(T)` and `DEFINE_BORROWED(T)` give
compile-time enforcement at API boundaries on a per-type opt-in basis;
external static analyzers (Frama-C, Polyspace, LDRA) cover flow-sensitive
properties like use-after-move and double-drop.

That leaves a third class of bug the annotations and the wrappers cannot
catch on their own: a borrow that was valid when constructed but became
stale because the owning container reset, freed, reallocated, or
otherwise invalidated the backing storage. The README's *"Borrow
lifetime — know when a borrowed value is still valid"* example
demonstrates the canonical shape of this bug:

```c
const char* name = get_name(&scratch);   /* borrows from scratch arena */
/* scratch is reset somewhere in between */
printf("%s\n", name);                    /* undefined behavior */
```

In plain C this is undefined behavior, often manifesting as a crash
under load or silent data corruption in production. Static analyzers
can catch some patterns of this, but not all — and the annotation
layer, being doc-only, cannot catch any.

OWN-001 records the runtime substrate added to close that gap: a small
lifetime token embedded in every owning container, captured by every
borrow at construction, and validated on every read. The substrate
fires `require_msg` at the use site if the captured lifetime has been
invalidated. It is opt-in, runs under `CANON_LIFETIME_DEBUG`, and is
byte-identical to v1.2.x when the flag is off — the same ABI guarantee
the `CMakeLists.txt` `CANON_LIFETIME` block documents.

The substrate is the runtime layer of the same compositional bet the
README's *"From shared vocabulary to compositional verification"*
section describes. Where formal verification currently reaches — the
primitives in `core/primitives/`, the borrow types in `core/slice.h`,
and the memory primitives in `core/memory.h` — calling code inherits
proved runtime-safety obligations. The runtime substrate documented
here is the companion piece for the layer above: owning containers
whose macro-templated bodies sit outside WP's reach (§7), validated
at runtime instead while WP coverage walks up the dependency tree
toward them.

### 2. Decision

The substrate is one design across five phases. Every owning container
embeds a `lifetime_t` field; every borrow captures a `region_id_t`
snapshot of that field at construction; every `_get` validates the
snapshot before returning the inner value. The shape is:

```c
typedef struct { region_id_t id; bool open; } lifetime_t;
/* region_id_t = u64; REGION_ID_STATIC = 0 is reserved */
```

`lifetime_assert_valid` (in `core/region.h`) is the runtime check called
by borrow `_get` accessors. It fires `require_msg` on either of two
conditions: the source's `open` flag is `false`, or the captured `id`
no longer matches the source's current `id`. Containers vary in which
events they signal:

- **Close events** — the source flips `open` to `false`. Owners with a
  destructor (`vec`, `dynvec`, `dynstring`, `smallvec`, `bitset`,
  `stringbuf`) use this to invalidate every outstanding borrow at
  teardown.
- **Restamp events** — the source draws a new `id` while leaving `open`
  true. Owners that mutate or reallocate without semantic destruction
  use this; convenience containers restamp when `realloc` relocates
  the buffer, fixed-capacity owners with internal reordering restamp on
  every mutation that could shift element addresses.
- **No-op events** — purely additive or address-stable mutations do not
  restamp. The substrate's *honesty boundary* (§4) records which
  mutations are deliberately untracked.

Borrows that opt out of tracking — the classic `_from` constructors,
distinct from `_from_lifetime` — store `source_lt = NULL` and bypass
the check entirely. This preserves binary compatibility with code that
predates the substrate and gives callers an explicit escape hatch for
performance-critical paths. `borrow_test.c` exercises both:
`test_lifetime_untracked_borrow_bypasses_check` pins that `_from`
borrows remain silent across `arena_reset`, while
`test_lifetime_get_after_reset_fires` pins the symmetric positive case.

The default build (`CANON_LIFETIME=off`) leaves the `lifetime_t` field
out of every owning struct, leaves `source_lt` and `captured_id` out of
every borrow struct, and compiles every `_open_`, `_restamp_`, and
`_close_` helper to nothing. Struct layouts, function bodies, and
emitted machine code are byte-identical to v1.2.x — per `CMakeLists.txt`:
*"same constraint as NDEBUG. Mixing debug and release Canon-C objects in
one binary is undefined."* The two configurations are intentionally
incompatible; the substrate is a build-wide choice, not a per-call-site
one.

### 3. Contract table

Each row records the substrate behavior of one owning container type as
shipped in v1.3.0. The table is descriptive: it reports what each type
does, not whether the behavior is desirable. Evaluative content lives
in §4.

The Arena and Pool rows below reflect the post-OWN-002 state. The
shipped v1.3.0 mechanism for both was XOR-with-constant restamp; the
per-TU counter migration is recorded in OWN-002 and the rows are
updated here so the contract table remains the authoritative
description of the current substrate. The historical XOR-with-constant
mechanism and the cycle issue that motivated the migration are
preserved in §4 and §5.

The *ID derivation* column reflects the post-OWN-004 state: "the
generator" is `canon_lifetime_next_id_` in `core/primitives/lifetime.h`,
which gives no ID twice. Until then every ID but `Region`'s was a per-TU
counter XOR'd with the owner's address, and `Region`'s was its address in
every build.

| Type             | Phase | Field embedded?          | Open on                                       | Restamp on                                                                                                       | Close on                              | ID derivation                                                                                              |
| ---------------- | ----- | ------------------------ | --------------------------------------------- | ---------------------------------------------------------------------------------------------------------------- | ------------------------------------- | ---------------------------------------------------------------------------------------------------------- |
| `Arena`          | 1     | Yes                      | `arena_init`                                  | `arena_reset`, `arena_reset_secure` — per-TU counter (see OWN-002)                                               | —                                     | The generator (OWN-004); per-TU counter since CI #944 (OWN-002)                                            |
| `Pool`           | 1     | Yes                      | `pool_init` (on success only)                 | `pool_reset`, `pool_reset_secure` — per-TU counter (see OWN-002)                                                 | —                                     | The generator (OWN-004); per-TU counter since CI #944 (OWN-002)                                            |
| `Region`         | 1     | No — separate `id`, `open` fields | `region_begin`                                | —                                                                                                                | `region_end`                          | With the flag, the generator; without it, its own address (OWN-004)                                        |
| `vec_T`          | 3a    | Yes                      | `vec_T_init`, `vec_T_alloc`                   | Being overwritten by another struct, as in `vec_T_swap`, which exchanges `lt` along with everything else. A copy made of it restamps neither (§4) | `vec_T_free` (heap-backed only)       | The generator (OWN-004)                                                                                    |
| `deque_T`        | 3a    | Yes                      | `deque_T_init`                                | As `vec_T`'s, by `deque_T_swap`                                                                                    | —                                     | The generator (OWN-004)                                                                                    |
| `pq_T`           | 3b    | Yes (via inner PQ)       | `pq_T_init`                                   | Every successful `push` / `pop` / `remove_at` / `heapify`; error paths preserve `id`; internal helpers don't restamp | —                                 | The generator (OWN-004)                                                                                    |
| `hashmap`        | 3b    | Yes                      | `hashmap_init`                                | Every successful `insert` / `remove` / `clear`; error paths preserve `id` (Robin Hood backward-shift may move adjacent slots) | —                          | The generator (OWN-004), shared across `hashmap` instantiations via the `CANON_HM_LIFETIME_NEXT_ID_DEFINED` guard|
| `dynvec_T`       | 2     | Yes                      | `dynvec_T_init`, `dynvec_T_with_capacity`     | `realloc` actually relocating the buffer (`new_data != old_data` inside `grow`); every `shrink_to_fit` that gives elements back (VERIFY-385) | `dynvec_T_free`                       | The generator (OWN-004); per-TU counter since CI #933 (see §5)                                             |
| `dynstring`      | 2     | Yes                      | `dynstring_init`, `dynstring_with_capacity`, `dynstring_from` | `realloc` actually relocating the buffer (inside `ensure_capacity`); every `shrink_to_fit` that gives room back (VERIFY-385); and every growth of `append` / `append_fmt` / `append_n`, which allocate anew and free the old buffer after writing (VERIFY-053)         | `dynstring_free`                      | The generator (OWN-004); per-TU counter since CI #935 (see §5)                                             |
| `smallvec_T`     | 2     | Yes                      | `smallvec_T_init`, `smallvec_T_init_arena`    | Spill from inline to heap or arena — unconditional; at most once between two `smallvec_T_free`                    | `smallvec_T_free` (close-then-reinit) | The generator (OWN-004); per-TU counter since CI #934 (see §5)                                             |
| `Bitset`         | 5     | Yes                      | `bitset_init`                                 | —                                                                                                                | `bitset_close`                        | The generator (OWN-004)                                                                                    |
| `StringBuf`      | 5     | Yes                      | `stringbuf_init_arena`, `stringbuf_init_buffer` | —                                                                                                              | `stringbuf_close`                     | The generator (OWN-004)                                                                                    |

**Notes on the table:**

- **`Region` does not participate via `lifetime_t`.** `core/region.h`
  keeps separate `id` and `open` fields whose layout is frozen by
  regression tests. With the flag its ID comes from the same generator
  (OWN-004). The two are interoperable with `lifetime_assert_valid`
  at the call site only — the substrate does not redefine `Region`'s
  internal shape. This is the most common misreading of OWN-001 at
  review and is called out here to prevent it.
- **`Pool`'s lifetime is independent of its backing arena.** Per
  `pool.h`: *"if the caller resets the backing arena directly while the
  pool is still live, the pool's reserved region is gone but the pool's
  `lt.id` is unchanged. This is caller error and out of scope for
  pool's lifetime tracking."* Use a dedicated arena for the pool if
  this matters. The pool itself notices, in every build with contracts,
  while the arena's offset is below its region's end, and says "the arena
  was reset below the pool" (VERIFY-385).
- **`StringBuf`'s arena variant does not track its arena's lifetime.**
  When initialized via `stringbuf_init_arena`, the StringBuf's `lt`
  catches `stringbuf_close`; the Arena's `lt` catches `arena_reset`.
  Capture both if both bug classes matter.
- **`arena_reset_to(mark)` does not touch the lifetime ID.** Borrows
  allocated before the mark must remain valid through rollback by the
  rollback contract. `arena_reset` and `arena_reset_secure` restamp an
  arena rolled back to 0 too, though it is empty (VERIFY-385). `borrow_test.c` pins this via
  `test_lifetime_get_after_reset_to_silent`.
- **Borrows that propagate lifetimes do so explicitly.**
  `BORROW_LT_INHERIT_` (in `semantics/borrow.h`) carries `source_lt`
  and `captured_id` from a source borrow into a derived borrow through
  `_slice` and `_as_bytes`. The case
  `test_lifetime_slice_int_as_bytes_inherits_and_fires` in
  `borrow_test.c` pins this: a tracked `borrowed_slice_int` derives a
  tracked `borrowed_bytes` view, and `arena_reset` invalidates both.

### 4. Honesty boundary

The substrate catches a specific, bounded class of bugs. Future
maintainers debugging a *"lifetime tracking should have caught this"*
report should start here. The canonical phrasing comes from `bitset.h`:

> *"lifetime tracking catches use-after-relocation and use-after-close,
> not use-of-mutated-value."*

#### Caught

- **Use-after-close.** Reading a borrow after the owner's destructor or
  `_close` (`vec_free`, `dynvec_free`, `bitset_close`, `stringbuf_close`,
  etc.) fires `require_msg`. Every owner with a destructor in the
  contract table participates. Phase 4/5 tests in `borrow_test.c`
  (e.g. `test_lifetime_vec_free_closes_fires`,
  `test_lifetime_bitset_close_fires`,
  `test_lifetime_stringbuf_close_fires_str`) pin this per container.
- **Use-after-restamp.** Reading a borrow after the owner has restamped
  (Phase 1 reset, Phase 2 reallocating realloc, Phase 3 mutation,
  smallvec spill) fires `require_msg`. Tests:
  `test_lifetime_get_after_reset_fires`,
  `test_lifetime_vec_swap_invalidates_a_fires`,
  `test_lifetime_pq_push_restamps_fires`,
  `test_lifetime_hashmap_insert_restamps_fires`.
- **Type-erased view inheritance.** A `borrowed_bytes` derived from a
  tracked typed slice carries the source's lifetime forward.
  Pinned by `test_lifetime_slice_int_as_bytes_inherits_and_fires`.

#### Not caught — by design

The substrate deliberately stops short of the following bug classes.
Each is documented in the relevant header docblock.

- **Use of mutated value.** A `bitset_set(&bs, 7)` does not invalidate
  a `borrowed_bytes` view over the words array — the address is
  unchanged; the bytes read are simply the new value. Same for
  `stringbuf_append`, `stringbuf_clear`, `stringbuf_truncate`,
  `dynvec_clear`, `dynstring_clear`. Pinned silent by
  `test_lifetime_bitset_mutation_silent`,
  `test_lifetime_stringbuf_mutation_silent`,
  `test_lifetime_vec_in_place_push_silent`,
  `test_lifetime_deque_in_place_push_silent`. Per `dynvec.h`: *"the
  substrate does not catch use-of-removed-element, because the memory
  addresses of removed elements are still valid bytes in the same
  buffer owned by the same dynvec. That bug class is out of scope for
  the substrate."*
- **Arena reset of a Pool's backing arena.** Resetting an Arena
  directly while a Pool drawing from it is still live invalidates the
  pool's reserved region but does not change the pool's `lt.id`. See
  `pool.h` note quoted in §3. The recommendation is a dedicated arena
  per pool if this matters.
- **The end of memory a container was given.** A container's `lt` tells of
  the container, never of the memory under it: a StringBuf from
  `stringbuf_init_arena`, a `vec_T` from `vec_T_arena_alloc`, a
  `smallvec_T` from `smallvec_T_init_arena` that has spilled, and any
  container over a caller's buffer. After `arena_reset` a borrow stamped
  with the container's `lt` still passes. Stamp such a borrow with the
  Arena's `lt`, or keep one of each.
- **A move by struct copy, then the end of the copy.** `m = v;` copies the
  token with the rest: both have one ID, and both are open. `vec_T_free(&m)`,
  or a growth of `m`, closes or restamps `m`'s, and a borrow stamped with
  `v`'s passes. So it is for `deque_T`, `dynvec_T`, `dynstring` and
  `smallvec_T`. After a move use `m` alone, and take the borrows anew from
  it.
- **Two-reset cycles on `Arena` and `Pool`.** *Historical, closed by
  OWN-002.* The original Phase 1 restamp was XOR with the constant
  `0x9E3779B97F4A7C15ULL`. Two consecutive resets cycled the ID back
  to its original value: `A → A ^ K → A`. A borrow captured at the
  original ID would silently re-validate after the second reset. The
  Phase 3a discovery (see §5) introduced the per-TU counter that
  avoids this; Arena and Pool were not retroactively migrated when
  the convenience containers were. The asymmetry was documented here
  as a known limitation and forward-referenced for closure. OWN-002
  (shipped at CI #944, commits 2a7c0ba / a7c0413 / 83fa70b) migrated
  Arena and Pool to the per-TU counter pattern, closing this cycle.
  See OWN-002 for the migration details and regression tests; this
  bullet is preserved for chronological continuity and so future
  readers tracing the substrate's evolution see how the limitation
  was discovered, documented, and resolved.
- **A `Region` opened again, in a build without the flag.** Its ID is its
  address there, the same at each opening, so a borrow stamped before
  `region_end` passes `region_assert_borrow_valid` again once the `Region`,
  or another at its address, is open. With the flag each opening has an ID
  of its own. See OWN-004, which found this in every build and closed it in
  the one that tracks lifetimes.

### 5. Phase 2 retrofit chronology

The Phase 2 convenience containers shipped first (May 15) with a
bare-address ID derivation: `lt.id = (region_id_t)(uintptr_t)&v`. This
was a clean design at the time. The flaw became visible in Phase 3a on
the same day, when `vec_int_init` — a value-returning constructor —
revealed that the compiler reuses the same stack slot for consecutive
constructor calls, so two `vec_int` instances declared back-to-back end
up with identical `lt.id` values. A `vec_swap` test surfaced the
collision: after swapping `a` and `b`, a borrow originally against `a`
re-validated against `b` because both had the same ID.

The fix, introduced at CI #913 (`51f941b`, *"Improve lifetime tracking
with unique IDs"*), was a per-TU monotonic counter XOR'd with the local
address. The counter is a `static region_id_t` inside a `static inline`
helper function, so each translation unit gets its own copy; the XOR
with the local address preserves cross-TU diversity. Phase 3+
containers adopted this pattern from inception. The Phase 2 convenience
containers were retroactively migrated two days later, in Phase 5 prep,
at CI #933 (dynvec, `ab59935`), CI #934 (smallvec, `7393eb9`), and CI
#935 (dynstring, `f5a6dfa`).

`dynstring.h`'s docblock narrates the retrofit motivation directly:

> *"Previously the restamp XOR'd a constant into the id, which could
> cycle (x ^ K ^ K == x) across grow-then-shrink and spuriously
> re-validate a stale borrow. Drawing a fresh value from the counter
> eliminates that issue."*

The same narration appears verbatim in `dynvec.h` and is reflected in
`smallvec.h`'s comments. The header text is the canonical version of
the story; anything else is reinterpretation.

Arena and Pool predate Phase 2 and were not part of the Phase 5 prep
retrofit. `arena.h`'s original restamp comment recorded the intent of
the XOR constant: *"XOR with golden-ratio constant guarantees the new
id differs from the old one even when the arena address is reused."*
That guarantee held for a single reset; the cycle issue noted in §4
was the cost of stopping there. Arena and Pool were subsequently
migrated to the per-TU counter pattern at CI #944 — see OWN-002 for
the migration details. The XOR-with-constant restamp comments in
`arena.h` and `pool.h` were updated at the same time to reflect the
new mechanism.

> **Note (2026-12-29, OWN-004).** "The XOR with the local address preserves
> cross-TU diversity" did not hold: each unit's counter starts at 1, so the
> first owners of two units had one ID wherever they stood at one address.
> Since OWN-004 no owner's address is in an ID; the counter's own is.

### 6. Alternatives considered

**Extend `bytes_t` / `str_t` to carry the lifetime token directly.**
Rejected. `bytes_t` and `str_t` are the canonical `{ptr, len}` borrow
types and are designed to be ABI-stable across every Canon-C release.
Adding two fields (`source_lt`, `captured_id`) would have changed their
layout, broken binary compatibility, and forced every consumer of the
existing types — including the verified primitives in `core/slice.h`
whose ACSL contracts depend on the `{ptr, len}` shape — to either
re-verify or be rewritten. The chosen design wraps `bytes_t` / `str_t`
inside `borrowed_bytes` / `borrowed_str` as separate types that carry
the substrate fields. The unmodified canonical types remain available
for the verified path; the tracked variants are opt-in at the call
site.

This is the only alternative that was both seriously considered and
fully sourced against the codebase. Earlier drafts of OWN-001 named two
other options (a separate `tracked_slice.h` header; ACSL temporal
contracts via Frama-C). Those have been removed: the first would have
duplicated the entire slice surface for marginal benefit, and the
second is outside the scope of v1.3.0's runtime-checked substrate. If
formal temporal verification of the substrate becomes a priority in a
later release, it will get its own entry.

### 7. Verification posture: macro-templated vs non-macro substrate

The substrate splits cleanly into two surfaces with different
verification stories. OWN-001 records both so the boundary is not
later mistaken for an omission.

**Macro-templated bodies — runtime-only by construction.** Several
substrate surfaces are macro-templated: `BORROW_LT_FIELDS_`,
`BORROW_LT_INHERIT_`, `BORROW_LT_CHECK_`, and `DEFINE_BORROWED_SLICE`
in `semantics/borrow.h`; `DEFINE_DYNVEC`, `DEFINE_SMALLVEC`, and the
per-instantiation helper bodies in the convenience containers. The
C99 preprocessor strips ACSL annotations inside `#define` before
expansion, so macro-generated function bodies cannot be WP-verified
directly — they exist only after preprocessing, and only at the
instantiation sites. Extending WP coverage to these would require
generating per-instantiation ACSL specs at template expansion time,
which is outside the C99 preprocessor's reach and would need either a
code generator or a switch to a different annotation toolchain.
Neither is in scope for v1.3.0; if it ever becomes a priority, it
will get its own entry.

> **Correction (2026-09-16, VERIFY-025).** The paragraph above is retained as
> written; its premise is too strong. The preprocessor strips comments
> inside `#define` under `-C`, which is Frama-C's default. Under GCC's `-CC`
> it preserves them through macro expansion, and Frama-C accepts
> `-cpp-extra-args="-CC"`. With that one flag, `/*@ ... */` contracts written
> inside `DEFINE_*`/`IMPL_*` bodies are emitted at every instantiation,
> attach to the generated functions, and prove — no code generator, no
> toolchain switch. Demonstrated across six families (117 functions) with
> lossless or better results against the driver baselines. The constraint
> that survives is stylistic: nothing inside the comment is token-pasted or
> parameter-substituted, so per-type predicates are inlined and element
> sizes are written as `sizeof(*expr)`. See VERIFY-025 in
> `docs/deviations.md`.

**Non-macro substrate — WP-verified (roadmap complete).**
`core/primitives/lifetime.h`, `core/region.h`'s `lifetime_assert_valid`,
the lifecycle functions in `core/arena.h` and `core/pool.h`, and the
non-macro surface of `semantics/borrow.h` are all conventional C99
inline functions amenable to WP, and all have now landed:
arena.h under VERIFY-009, pool.h under VERIFY-010, region.h (including
`lifetime_assert_valid`) under VERIFY-011, lifetime.h under **VERIFY-021** — but at ladder
level 4 only, and as an INSTRUMENT-INTEGRITY result rather than a module
arc. This paragraph previously read "N/A (three typedefs and a constant
— nothing to prove)", which stopped being true at CI #1243–#1245 when
`canon_lifetime_next_id_` was consolidated into this header from eleven
private copies; the description was stale for roughly two weeks before
VERIFY-021 surfaced it. The claim now proved is
`\result != REGION_ID_STATIC` on the non-atomic path; **levels 1–3 carry
no machine-checked claim** and the correctness argument for them stays
prose in docs/thread-safety.md, and borrow.h's 24
non-macro functions under **VERIFY-016** (this is the cross-reference
this paragraph promised). borrow.h's entry makes the §-boundary
explicit from the verification side: the verified configuration is the
default build, where the `BORROW_LT_*` macros expand to nothing — WP
proves the exact shipped ABI bodies, and the lifetime-debug
instrumentation above remains runtime-only per this section. As
anticipated, the substrate's behavioral contracts did not change: the
contract table in §3 is the spec; the verification entries added
formal evidence that the implementation meets it. borrow.h's MC/DC
record landed alongside as MCDC-008 (its `borrowed_bytes_eq` one-NULL
guard proved dead under `cbytes_invariant` via a named in-body
assertion).

**Current evidence stream.** While the WP work walks up to the
substrate headers, the substrate is validated at runtime via
`test/semantics/borrow_test.c`. The test covers every phase of the
substrate end-to-end across all four borrow types (`borrowed_ptr`,
`borrowed_str`, `borrowed_bytes`, `borrowed_slice_int`), every Phase 3
container (vec, deque, pq, hashmap), every Phase 5 view container
(bitset, stringbuf), the type-erasure path (`as_bytes` inheritance),
and the opt-out path (untracked `_from` constructors). It runs in each
build of `1 · Build & test`, in the standard ones and with
`CANON_LIFETIME=debug`, with ASan + UBSan enabled on Linux and macOS
debug builds. This is the substrate's current verification evidence;
it remains the evidence for macro-templated bodies indefinitely, and
sits alongside formal proof for the non-macro headers once they land.

### 8. Cross-references

- **README**, sections *"Borrow lifetime — know when a borrowed value
  is still valid"* and *"What about compile-time ownership
  enforcement?"* — user-facing introduction to the substrate and the
  complementary compile-time wrappers (`DEFINE_OWNED`,
  `DEFINE_BORROWED`). OWN-001 is the substrate-internal companion.
- **README**, *"1. `core/primitives/` — Foundations"* — lists
  *"Lifetime token types shared across owning modules"* as a core
  primitive.
- **`CMakeLists.txt`**, `CANON_LIFETIME` block — documents the build
  knob, the `off` / `debug` values, and the ABI guarantee.
- **`core/primitives/lifetime.h`** — canonical home of `lifetime_t`,
  `region_id_t`, `REGION_ID_STATIC`.
- **`core/region.h`** — `lifetime_assert_valid`; the CI regression
  story pinned by `test_lifetime_get_after_reset_fires`.
- **`semantics/borrow.h`** — `borrowed_ptr` / `borrowed_str` /
  `borrowed_bytes`; `BORROW_LT_*` macros; `_from_lifetime` constructors
  and the inheriting `_slice` / `_as_bytes` accessors.
- **`test/semantics/borrow_test.c`** — substrate evidence stream.
- **`docs/verification.md`** — canonical home for `VERIFY-NNN` entries.
  The non-macro substrate entries have landed: VERIFY-009 (arena.h),
  VERIFY-010 (pool.h), VERIFY-011 (region.h, incl.
  `lifetime_assert_valid`), and VERIFY-016 (borrow.h's non-macro
  surface, verified under `CANON_LIFETIME` off — see §7).
- **`docs/deviations.md`** — canonical home for documented unproved
  goals with their manual proof arguments. Substrate residuals live
  under the same IDs; borrow.h's are VERIFY-016 (2 memcmp-danglingness
  goals + 17 inherited, as enforced; since VERIFY-039 G13 borrow.h's own
  goals are 4, true for every admitted call and filed under VERIFY-008's
  Category 3, and VERIFY-016's own block is retired) and MCDC-008 (the
  `borrowed_bytes_eq` one-NULL guard, proved dead via the named
  `dead_by_invariant` assertion).
- **`docs/traceability.md`** — MC/DC coverage record. borrow.h sits at
  its documented 36/38 = 94.7% ceiling (MCDC-008); the three
  `_get(NULL)` defensive outcomes are closed by
  `CANON_NO_REQUIRE`-gated tests in `borrow_test.c`.
- **Release record**, v1.3.0 — no CHANGELOG file exists; the CI run history
  is the per-commit change record and `RELEASES.md` the versioning policy.
- **OWN-002** — Arena/Pool restamp migration. Shipped at CI #944
  (commits 2a7c0ba / a7c0413 / 83fa70b). Closes the two-reset cycle
  documented in §4 by migrating Arena and Pool from XOR-with-constant
  restamp to the per-TU counter pattern used by every Phase 3+
  container.

> **Note (2027-01-01).** The list is of its day. The VERIFY- and MCDC- records
> are in `docs/deviations.md`; what holds today of each header, its goals, its
> conditions and its checks, is in `docs/verification.md` and
> `docs/traceability.md`. And the builds with `CANON_LIFETIME=debug`, which WP
> does not read, CBMC does: `arena.h`'s, `pool.h`'s, `region.h`'s and those of the
> three containers that grow (VERIFY-220 to VERIFY-222, VERIFY-387).

<!--
  ============================================================================
  OWN-002 — Arena and Pool restamp migration to per-TU counter
  ----------------------------------------------------------------------------
  Paste this entry into docs/design-decisions.md under the OWN- section,
  immediately after OWN-001.

  Cross-references to confirm before pushing:
    - OWN-001 §3 (contract table) — Arena and Pool rows reflect the
      post-migration state; the historical XOR-with-constant mechanism
      is preserved in §4 and §5.
    - OWN-001 §4 (Honesty Boundary) — the "Two-reset cycles" bullet
      forward-references OWN-002 as the closure.
    - OWN-001 §5 (Phase 2 retrofit chronology) — the closing paragraph
      references OWN-002 as the Arena/Pool migration follow-up.
    - docs/decision-families.md — Category A description names OWN-002
      as the canonical example.
    - core/arena.h, core/pool.h — restamp helper comments updated to
      describe the per-TU counter mechanism rather than the original
      XOR-with-constant rationale.
    - test/core/arena_test.c, test/core/pool_test.c — regression tests
      pin the no-cycle property for Arena and Pool respectively.
  ============================================================================
-->

## OWN-002 — Arena and Pool restamp migration to per-TU counter

This entry records the post-v1.3.0 migration of `Arena` and `Pool` from
XOR-with-constant restamp to the per-TU counter pattern used by every
Phase 3+ container. The migration closes the two-reset cycle documented
in OWN-001 §4 and is the first Category A entry per the Decision
Families guide — closing a known limitation from an earlier OWN-NNN
entry's Honesty Boundary.

| Field          | Value                                                             |
| -------------- | ----------------------------------------------------------------- |
| Status         | Shipped post-v1.3.0                                               |
| Merged at      | CI #944 sequence: CI #942 (`2a7c0ba`, *"Refactor lifetime ID generation in arena.h"*), CI #943 (`a7c0413`, *"Refactor lifetime ID generation in pool functions"*), CI #944 (`83fa70b`, *"Implement OWN-002 regression tests for Arena and Pool"*). |
| Last green     | CI #944 across all 16 configs (8 default × `build` + 8 lifetime-debug × `lifetime-debug`, ubuntu/windows/macos × Release/Debug × default/lifetime-debug). All six Frama-C WP wrappers (checked.h, bits.h, compare.h, ptr.h, slice.h, memory.h) passed with their exact expected proved/unproved counts and named residuals — the migration did not perturb the verified substrate. |
| Scope          | `core/arena.h`, `core/pool.h` — restamp helpers and ID derivation |
| Build knob     | Inherits `CANON_LIFETIME=off/debug` from OWN-001; no new knob added |
| Category       | A — Closing a known limitation from an earlier OWN-NNN entry. See `docs/decision-families.md`, "Category A — Closing known limitations from earlier entries." |
| Cross-refs     | OWN-001 §3 (contract table, post-migration state), §4 (Honesty Boundary, closed bullet), §5 (Phase 2 retrofit chronology, closing paragraph); `docs/decision-families.md` Category A; `core/arena.h` and `core/pool.h` restamp helper comments; `test/core/arena_test.c` and `test/core/pool_test.c` regression tests. |

### 1. Context

OWN-001 §4 documented a deliberate limitation in the v1.3.0 substrate:
the Phase 1 restamp mechanism for `Arena` and `Pool` was XOR with the
constant `0x9E3779B97F4A7C15ULL`. Two consecutive resets cycled the ID
back to its original value (`A → A ^ K → A`), so a borrow captured at
the original ID would silently re-validate after the second reset. The
practical impact was bounded — three or more resets cycle further
around the ring, and `arena_reset_to(mark)` does not restamp at all —
but the asymmetry with the per-TU counter pattern used by every
Phase 3+ container was real and acknowledged.

The Phase 3a discovery (OWN-001 §5) introduced the per-TU counter
pattern in response to the value-return ID collision in `vec_int_init`.
The Phase 2 convenience containers were retroactively migrated at
CI #933–#935. Arena and Pool predated Phase 2 and were not part of the
Phase 5 prep retrofit; OWN-001 §4 forward-referenced the migration as
OWN-002, conditional on whether the consistency benefit justified the
churn.

This entry records the decision to ship the migration and the evidence
that it landed cleanly. The trigger was simply that the cycle was the
most legitimate "but what about—" question anyone reviewing the
substrate could raise. Closing it removes the asymmetry and means every
restamping container in Canon-C uses the same ID-generation pattern.

### 2. Decision

Both `arena.h` and `pool.h` migrated their restamp helpers from
XOR-with-constant to the same per-TU monotonic counter pattern that
every Phase 3+ container uses. The pattern is a `static region_id_t`
counter inside a `static inline` helper function, drawn fresh on every
restamp and XOR'd with the local address of the container being
restamped. The counter gives uniqueness across consecutive restamps of
the same container (no cycle); the XOR with the local address
preserves cross-container diversity within a translation unit and
cross-TU diversity overall.

> **Note (2026-12-29, OWN-004).** The first half of that sentence holds, and
> the second did not: two containers met whenever their counts differed as
> their addresses did, and two units' first ones at one address. The counter
> stayed; the address is the counter's now, not the container's.

The migration touched:

- `core/arena.h` — `arena_reset` and `arena_reset_secure` restamp
  helpers, and the `arena_init` ID derivation.
- `core/pool.h` — `pool_reset` and `pool_reset_secure` restamp
  helpers, and the `pool_init` ID derivation.
- `test/core/arena_test.c` — regression tests pinning the no-cycle
  property: two consecutive `arena_reset` calls produce three distinct
  IDs, and a borrow captured at the original ID fires on the first
  reset rather than re-validating on the second.
- `test/core/pool_test.c` — symmetric regression tests for `Pool`.

The shipped v1.3.0 ABI is unchanged. The `lifetime_t` field layout in
`Arena` and `Pool` is the same; only the function bodies that draw and
update `lt.id` changed. Default builds (`CANON_LIFETIME=off`) remain
byte-identical to v1.2.x by the same ABI guarantee documented in
OWN-001 §2 — the helper functions compile to nothing under the
default flag.

### 3. Honesty boundary

The migration does not introduce new not-caught cases. The other items
in OWN-001 §4's "Not caught — by design" list (use-of-mutated-value,
arena-reset of a Pool's backing arena, arena-reset under an
arena-backed StringBuf) are unchanged and remain deliberate boundaries
of what the runtime substrate is *for*, not limitations to be closed.

What the migration changes about the Honesty Boundary is bounded and
explicit: the "Two-reset cycles on Arena and Pool" bullet is now a
historical record of a closed limitation rather than an open one. The
bullet is preserved in OWN-001 §4 so future readers tracing the
substrate's evolution see how the limitation was discovered,
documented, and resolved.

The regression tests added in CI #944 are the trust-by-mechanism layer
for the closure. If anyone reverts the change or accidentally
reintroduces the XOR-with-constant pattern, the regression tests fail
the build. This is the same pattern used for the verified substrate
(named unproved-goal lists in the WP wrappers) and the runtime
substrate generally (the lifetime-debug job's ASan + UBSan coverage in
each of its builds).

### 4. Alternatives considered

There was effectively one alternative considered and one path taken.

**Leave the asymmetry in place.** The cycle issue was bounded in
practice — three or more resets cycle further around the ring, and
`arena_reset_to(mark)` does not restamp at all — so the cost of
shipping the asymmetry was small. The cost of *not* closing it was
that the substrate had a documented limitation with a known fix, and
every reviewer reading OWN-001 §4 would reasonably ask why the fix
wasn't applied. The migration is small (two restamp helpers and two
test files), and the consistency benefit across the substrate
outweighs the churn cost. Closing the cycle was the path taken.

**Other ID derivations** (hash-of-counter, monotonic clock,
per-process counter) were not seriously considered. The per-TU
monotonic counter pattern is already proved out across every Phase 3+
container — it has the right properties (uniqueness across
consecutive restamps, cross-TU diversity via address XOR, no
synchronization required, no observable performance cost) and shipping
a different pattern for Arena and Pool would introduce a second
implementation to maintain.

### 5. Verification posture

OWN-002 is a runtime-substrate change, validated by the same evidence
stream as OWN-001: `test/semantics/borrow_test.c` plus the new
regression tests in `test/core/arena_test.c` and
`test/core/pool_test.c`, running in each build of `1 · Build & test`, in
the standard ones and with `CANON_LIFETIME=debug`, with ASan + UBSan
enabled on Linux and macOS debug builds.

The migration is mechanical (the per-TU counter helper is already
proved out by every Phase 3+ container) and the change surface is
small (four restamp helper bodies plus two test files). The CI #944
green-across-16-configs result is the verification evidence for the
shipped behavior.

The non-macro surface of `arena.h` and `pool.h` remains on the
WP-verification roadmap, as recorded in OWN-001 §7 and in the CI
file's candidate list. The migration does not change what will need
to be proved when WP coverage reaches these headers; the helper
function bodies are amenable to the same ACSL annotation approach as
the rest of the substrate. When those VERIFY-NNN entries land, this
entry will gain cross-references to them.

> **Note (2027-01-01).** They landed: VERIFY-009 for `arena.h` and VERIFY-010 for
> `pool.h`, of the default build, in which these helpers are nothing. In the build
> that tracks lifetimes CBMC checks that a reset draws the generator's next ID
> (VERIFY-220, VERIFY-221).

### 6. Cross-references

- **OWN-001 §3** — contract table rows for Arena and Pool, updated
  post-migration. The historical XOR-with-constant mechanism is
  preserved in §4 and §5.
- **OWN-001 §4** — "Two-reset cycles on Arena and Pool" bullet,
  preserved as a historical record of a closed limitation.
- **OWN-001 §5** — Phase 2 retrofit chronology, closing paragraph
  references OWN-002 as the Arena/Pool migration follow-up.
- **`docs/decision-families.md`** — Category A description ("Closing
  known limitations from earlier entries"). OWN-002 is the canonical
  Category A example.
- **`core/arena.h`** — restamp helper comments updated to describe the
  per-TU counter mechanism. The original XOR-with-constant rationale
  comment was replaced at CI #942.
- **`core/pool.h`** — symmetric update at CI #943.
- **`test/core/arena_test.c`** — regression tests for the no-cycle
  property on Arena.
- **`test/core/pool_test.c`** — regression tests for the no-cycle
  property on Pool.
- **`test/semantics/borrow_test.c`** — substrate evidence stream that
  continues to validate end-to-end borrow behavior across Arena and
  Pool resets under the new restamp mechanism.

  
<!--
  ============================================================================
  OWN-003 — region_end opaque-hook-dispatch verification boundary
  ----------------------------------------------------------------------------
  Cross-references to confirm before pushing:
    - VERIFY-011 (docs/deviations.md) — the proof-side companion; category 1
      records the 19 region_end residuals this decision produces.
    - core/region.h — the region_end verification note (the docblock above
      region_end and the inline comment at the hook call) names VERIFY-011 /
      OWN-003 as the home of this boundary.
    - docs/decision-families.md — Category D (the OWN/VERIFY seam); OWN-003
      is the first shipped Category D example.
  ============================================================================
-->

## OWN-003 — region_end opaque-hook-dispatch verification boundary

This entry records the architectural decision to dispatch region cleanup
hooks through an opaque, caller-supplied function pointer with no ACSL
`calls` clause, accepting the resulting WP residual as region.h's
documented verification boundary rather than redesigning the hook
mechanism to be WP-tractable. It is the first Category D entry per the
Decision Families guide — a decision at the seam between the OWN- and
VERIFY- namespaces, where the call is *what to prove / how to model the
proof* rather than the proof itself.

| Field          | Value                                                             |
| -------------- | ----------------------------------------------------------------- |
| Status         | Shipped (region.h verified report-only at CI #992)               |
| Merged at      | CI #992 (`c9172fc`, region.h 120s/split WP completion)           |
| Scope          | `core/region.h` — region_end hook dispatch                        |
| Category       | D — Boundary decision with the verification layer. See `docs/decision-families.md`, "Category D — Boundary decisions with the verification layer." |
| Cross-refs     | VERIFY-011 (proof-side companion, category 1); `core/region.h` region_end verification note; `docs/decision-families.md` Category D. |

### 1. Context

region_end calls registered cleanup hooks LIFO at region teardown. Each
hook is a caller-supplied `void (*fn)(void* ctx)` dispatched through an
indirect call `h->fn(h->ctx)`. This is the core of region.h's value —
arbitrary cleanup (unlock a mutex, close a file, free a resource) runs
unconditionally at region_end regardless of how the caller reached it.

When region.h was annotated for WP (VERIFY-011), the indirect hook call
became the one obligation WP could not discharge. WP has no `calls`
clause for an arbitrary function pointer, so it must assume the hook
could call region_end itself (modelling region_end as recursive) and
could write through a pointer aliasing the Region (so the call may not
respect region_end's `assigns *r` frame). Frama-C 29 additionally
reports `\valid_function(h->fn)` as not-yet-implemented. The result is
19 residual goals on region_end (VERIFY-011 category 1).

### 2. Decision

Keep the opaque-function-pointer hook design. Accept the 19 region_end
residuals as region.h's documented verification boundary. Structure the
function so that everything *except* the indirect call is provable:

- The attached arena is captured into a loop-immune local (`saved_arena`)
  *before* the hook loop, so arena_reset discharges against the local
  rather than a field the hooks might havoc.
- region_end's structural postconditions (`open == false`,
  `num_hooks == 0`, `arena == null`, `region_invariant`) are
  re-established by unconditional writes *after* the loop, so they
  discharge independently of what the hooks did.
- The loop's own writes (counter, cleanups array) carry a loop
  invariant / loop assigns / loop variant so the array-index RTE and
  loop termination discharge.

The hook contract — documented in the region_register docblock — is the
human-level discharge of the modelled recursion: *a hook must not call
region_end on this region or repoint r's fields*. Under that contract
the modelled recursion is vacuous and the `assigns *r` frame holds; WP
simply has no ACSL mechanism to encode the contract.

> **Correction (2026-10-20, VERIFY-039 G19 and G20).** The decision to keep
> the opaque hook stands; the reading of its residuals does not. No clause
> stated the hook contract, `region_register` requiring only `fn != \null`,
> and the `assigns *r` frame did not hold under it: a hook that keeps the
> contract may write another object, as the header's `release_lock` writes its
> mutex, and `arena_reset` writes the saved `Arena` whatever the hooks do. Of
> the 19 goals, three came from two plain omissions, false for every call of a
> kind, the frame without the `Arena` and the loop's frame without `h`; eleven
> claimed, for every hook, what only some hooks give: termination, no exit,
> the hook's writes within the frame, a valid function pointer, and facts the
> code needs after a hook that one which frees the `Region`'s storage or the
> `Arena` breaks; five were true. Nor do the saved local and the writes after
> the loop keep what the bullets say: a hook can free the `Arena` or write its
> members out of `arena_invariant`, and with no hook called, a `Region` that
> overlaps its `Arena`, which nothing excluded, makes the store to the count
> reach it.
>
> Since 642ad8a `region_end` requires each hook below the count to be a valid
> function and to keep `region_hook_rule`, a predicate with no definition
> whose meaning is its comment in `core/region.h`: a hook leaves the
> `Region`'s storage in place and the attached `Arena` meeting
> `arena_invariant`, leaves the slots below its own as they were or with a
> null `fn`, and does not call `region_end` on its `Region`. `region_end`
> claims termination, no exit and its frame, which names the saved `Arena`,
> only where no hook is called, and `region_invariant` separates a `Region`
> from its `Arena`. Seventeen of the 23 own goals closed. region.h's own
> residuals are six, each true for every admitted call: the three that need
> the rule, filed under VERIFY-039's block on what a hook keeps,
> specification-bound; two where WP loses the loop counter across the call;
> and `region_begin`'s invariant. The postconditions after the loop are
> proved, and where a hook is called they rest on the rule, as VERIFY-039's
> proved-goal block on the goals a hook's writes could reach files them. The
> block retires by either of two changes, as the record states: a clause that
> can state, of the function behind a pointer, what it writes and frees, which
> ACSL has not; or a closed mechanism of the kind the first alternative below
> weighs, hooks listed, as the priority queue's comparators are, so that a
> `calls` clause names them and the rule becomes their contracts.

### 3. Alternatives considered

**Redesign hooks as a closed enum of cleanup kinds.** Rejected. Replacing
the function pointer with a tagged enum (`REGION_CLEANUP_ARENA_RESET`,
`REGION_CLEANUP_MUTEX_UNLOCK`, ...) plus a WP-visible dispatch `switch`
would let WP reason about every branch and close the 19 residuals. But it
would cripple the hook mechanism's entire purpose: arbitrary
caller-supplied cleanup. Every new cleanup kind any consumer needed would
require a new enum member and a new dispatch arm in region.h itself —
turning an open extension point into a closed, region.h-owned list. The
generality of the hook API is the feature; trading it for proof
convenience on a defensive teardown path is the wrong trade. The honest
boundary (19 documented residuals on one function, with a written manual
argument and a runtime-tested contract) costs less than the API
regression.

**Statement-level `assigns` contract on the hook call.** Rejected — it
does not work. WP reports "Statement specifications not yet supported
(skipped)" for a statement contract at the indirect call, so it provides
no discharge. This is noted inline in region.h at the hook call.

### 4. Verification posture

region.h is verified report-only at CI #992 (VERIFY-011); the 19
region_end residuals are the subject of this decision. The boundary is
backed by three evidence streams: the manual proof argument in
VERIFY-011 category 1, the documented hook contract in region.h, and
runtime testing (`test/core/region_test.c` exercises LIFO dispatch,
arena auto-reset after hooks, and the hook-table-full path) plus ASan +
UBSan in the builds of `1 · Build & test`. The residuals are pinned by name
since CI #1022.

> **Note (2026-10-20, VERIFY-039).** Enforced since CI #1022 (VERIFY-011).
> Since 9d35881, the ratchet for G19's and G20's repair (642ad8a), the job
> pins 3691 / 3730 with 39 unproved, region.h's six own among them, each named
> in its roll-call; see the correction under §2.

> **Note (2026-11-03).** Since the VERIFY-008 overlap fix (6fb8442, held at
> CI #1380) the job pins 3685 / 3724, with the same 39.

> **Note (2027-01-01).** region.h's own residuals are three now, one in
> `region_begin` and two in `region_end` (`docs/verification.md`). And the
> priority queue's comparators are no longer listed, since VERIFY-427: a `calls`
> clause names one function without a body, whose contract each comparator has
> to keep.

### 5. Cross-references

- **VERIFY-011** — the proof-side companion. Category 1 enumerates the
  19 region_end residuals this decision produces and gives the manual
  proof argument.
- **`core/region.h`** — the region_end docblock and the inline comment
  at the hook call describe this boundary and name VERIFY-011 / OWN-003.
- **`docs/decision-families.md`** — Category D ("Boundary decisions with
  the verification layer"). OWN-003 is the first shipped Category D
  example.

<!--
  ============================================================================
  OWN-004 — One ID for each lifetime, and a limit the default build states
  ----------------------------------------------------------------------------
  Cross-references to confirm before pushing:
    - VERIFY-384 (docs/deviations.md) — the record of the change and its runs.
    - core/primitives/lifetime.h (region_id_t) and core/region.h ("ID
      design") state what this entry decides.
    - OWN-001 §3 (the ID derivation column), §4 and §5, OWN-002 §2, and
      docs/thread-safety.md §3 point here.
  ============================================================================
-->

## OWN-004 — One ID for each lifetime, and a limit the default build states

This entry records how the IDs of OWN-001's substrate came to be given once
each, a `Region`'s among them, in a build with `CANON_LIFETIME=debug`; and
why a `Region` keeps its address as its ID in every other build, with the
stale borrow this lets pass stated in its header.

| Field          | Value                                                             |
| -------------- | ----------------------------------------------------------------- |
| Status         | Shipped with VERIFY-384                                           |
| Found          | 2026-12-29: the first of §1's three by an outside review of `master`, which opened one `Region` twice; the other two while its repair was being chosen |
| Scope          | `core/region.h` (`region_begin`), `core/primitives/lifetime.h` (the generator) and the eleven modules that call it |
| Build knob     | Inherits `CANON_LIFETIME=off/debug` from OWN-001; no new knob added |
| Category       | A — Closing a known limitation from an earlier OWN-NNN entry: OWN-001 §3 says how each ID is made, and nothing said what that lets pass. See `docs/decision-families.md`, "Category A — Closing known limitations from earlier entries." |
| Cross-refs     | OWN-001 §3, §4 and §5; OWN-002 §2; `docs/thread-safety.md` §3; VERIFY-384 |

### 1. Context

A borrow is stale when the lifetime it was stamped with is over. The check
compares IDs, so it can tell only what the IDs tell apart. Three stale
borrows could pass:

- **Of a `Region` opened again, in every build.** A `Region`'s ID was its
  address, the same each time it was opened. A borrow stamped before
  `region_end` failed `region_assert_borrow_valid` while the `Region` was
  closed, and passed again once it was open again, or once another stood
  open at its address, as a local `Region` of a function called twice often
  does. The header said that "a reused address on a closed region correctly
  fails the open check", which is true, and says nothing of an open one.
- **Of an owner in another translation unit, with the flag.** Every other
  owner's ID was a count XOR the owner's address. Each unit has a counter
  of its own, and each starts at 1: the first owner of one unit and the
  first of another had one ID if they stood at one address, as the locals
  of two functions often do.
- **Of another owner in the same unit, with the flag.** Two IDs were equal
  whenever the two counts differed as the two addresses did. Of two `Arena`s
  side by side, one of them initialized again and again came to have the
  other's ID after 48 to 80 rounds, both of them live.

Comments in five headers called the second "vanishingly unlikely", and
`docs/thread-safety.md` said of both that they "are not defects". Neither had
been tried.

### 2. Decision

**With the flag, every owner, `Region` included, draws its ID from one
generator, which gives none twice.** `canon_lifetime_next_id_` counts its
draws. An ID's lower half is the count, and its upper half the address of the
counter itself, so that two units' counters never give one ID, though each
starts at 1. No owner's address is in it.

**Without the flag, a `Region`'s ID stays its address**, and `core/region.h`
says what that cannot catch, and what to do: let no borrow, and no saved
`region_id()`, outlive `region_end`, and take `region_id()` anew after each
`region_begin`.

The second half follows the README's "Design Philosophy": no forced global
state, everything explicit, and behaviour that can be understood from its
header. A counter in every build would be global state in every program that
opens a `Region`, for a check it may not use. It would also not be free of
races where a `Region` is today: a 64-bit atomic increment does not link on a
Cortex-M0+ or a Cortex-M4 (README, "`CANON_LIFETIME_DEBUG` without 64-bit
atomics"), and a plain one is a data race between two threads that each open
a `Region` of their own.

### 3. Honesty boundary

- **Without the flag**, a borrow of an earlier opening passes once the
  `Region` is open again. No check can tell: `region_begin` may be given
  memory that was never written, so it cannot count openings there.
- **With the flag, the count has bounds.** Within a unit no ID comes twice
  before 2^63 draws, and between two units none does before one of them has
  drawn 2^32. (CBMC, given the formula alone, finds no repeat within either
  bound, and one just past each.) The upper half is the low 32 bits of an
  address, which two counters a multiple of 4 GiB apart would share: not two
  units of one program, but two shared libraries of a 64-bit process could
  stand so.
- **At the generator's level 4**, the plain counter, two threads that draw at
  the same time can still be given one ID, and now that no owner's address is
  in it, nothing else tells the two apart. Construction must be serialized
  there, as before (`docs/thread-safety.md` §3).

### 4. Alternatives considered

**The generator in every build.** It is what the review recommended first,
with a stated limit as its second choice. Rejected for §2's reasons.

**A count of openings kept in the `Region`.** Rejected: `region_begin`
initializes, so the count it would read may be indeterminate, and a `Region`
that another function's frame puts at the same address would start over.

**One counter for the whole program**, defined where
`CANON_CONTRACT_IMPL` is. Two units would then draw from one count, and an
ID would need no address. Rejected: the counter's type and its increment
follow the atomic ladder's level, which each unit chooses for itself, by its
language version and its compiler. Two units of one program may choose
differently, and one object incremented atomically in one and plainly in the
other is a data race again. A counter that a unit has to itself has one level.

### 5. Verification posture

- **Tests**, with the flag and without it, on every platform that runs the
  suite: `test/core/region_test.c`, an ID kept from an earlier opening of the
  same `Region`, reopened, and reopened after its memory held something
  else, and a `Region` open beside a thousand others;
  `test/semantics/borrow_test.c`, `region_assert_borrow_valid` firing after
  the reopening; `test/core/primitives/lifetime_test.c`, 64 IDs all
  different and the first not among 10000 more; and
  `test/integration/separate_compilation_test.c`, the IDs of two units,
  which nothing had compared.
- **CBMC**: `tools/cbmc/lifetime.c`, for every value of the counter, two
  draws in a row give two IDs, the lower half one more and the upper half
  the same, but where the count carries; `pool.c` and `region.c`, each ID
  drawn is the generator's next. CPAchecker reads the same harnesses, and
  since this change it can refute `lifetime.c`'s false claim too.
- **WP**: the generator's one postcondition, never `REGION_ID_STATIC`, at
  level 4, as before. `region_begin`'s contract without the flag is as it
  was, and so are its goals. With the flag it has another, which no proof
  job reads; CBMC's `debug` path checks what it says.
- **MISRA**: one more finding of rule 11.4, the counter's address converted
  to an integer, argued in MISRA-DEV-023.

### 6. Cross-references

- **`core/primitives/lifetime.h`** — `region_id_t` says what an ID is made
  of and what bounds it.
- **`core/region.h`** — "ID design" says what each build catches.
- **OWN-001 §3, §4, §5** and **OWN-002 §2** — the table's column, the
  boundary's bullet, and the notes on what the address had not done.
- **`docs/thread-safety.md` §3** — the generator under threads.
- **`docs/decision-families.md`** — Category A, and Shape 6, whose guard is
  the generator's.
- **`SECURITY.md`** — the limit of the default build, beside the check it
  belongs to.
- **VERIFY-384** (`docs/deviations.md`) — the record, with the measurements
  and the predictions.

## API-001 — Read-only accessors return read-only views

This entry records the const-correctness convention for container byte
accessors, and the defect that prompted it: ten accessors across five
headers accepted a `const` pointer and returned mutable access to the
object's storage, so the `const` qualifier on their parameters was
unenforceable decoration.

| Field          | Value                                                             |
| -------------- | ----------------------------------------------------------------- |
| Status         | Shipped (Commit 16; rule 11.8 cleared by fix, not deviation)      |
| Scope          | `core/arena.h`, `core/pool.h`, `data/bitset.h`, `data/priority_queue.h`, `data/stringbuf.h` |
| Category       | A — Public API shape. See `docs/decision-families.md`.            |
| Cross-refs     | MISRA rule 11.8 (the finding that exposed it); `core/slice.h` `slice_T_as_cbytes` and `data/array.h` (the pre-existing correct pattern); `test/integration/const_correctness_test.c`. |

### The defect

`arena_as_bytes(const Arena*)` returned `bytes_t`, whose `ptr` member is
`u8*`. A caller holding only a `const Arena*` could therefore obtain a
writable view of the arena's buffer and mutate it. Demonstrated before the
fix, compiling cleanly under `-Wall -Wextra -Wpedantic`:

```c
static void reader_that_should_not_write(const Arena* a) {
    bytes_t view = arena_as_bytes(a);
    view.ptr[0] = 0xEE;              /* writes through a const parameter */
}
/* before: 0x11    after: 0xEE */
```

Ten sites shared the shape. `pool_get(const Pool*, usize)` was the starkest:
it returned a raw mutable `void*` from a const pool, even though
`pool_get_const` already existed as the read-only element accessor.

The findings were reported by MISRA C:2012 rule 11.8 (*a cast shall not
remove any const qualification*). They were not style noise: the rule
identified a genuine hole in a library whose central claim is
proof-carrying correctness.

### The convention

Already in use in `core/slice.h` (`slice_T_as_cbytes`) and `data/array.h`,
now applied uniformly:

```
X_as_bytes (X*)        -> bytes_t     mutable in, mutable out
X_as_cbytes(const X*)  -> cbytes_t    const in,   read-only out
```

Nine `_cbytes` twins were added (arena x3, pool x2, bitset x1,
priority_queue x1, stringbuf x2), each carrying the same ACSL contract as
its mutable counterpart. The mutable accessors dropped `const` from their
parameters; because every backing member is already a non-const pointer
(`u8* buffer`, `u64* words`, `char* data`, `void* data`), the qualifier
cast disappears entirely and rule 11.8 clears **without any suppression**.

### Compatibility

No caller broke. Every call site in the tree passed a non-const object and
assigned to `bytes_t`, so the mutable half continued to resolve unchanged.
One internal caller — the `pq_##type##_as_bytes` wrapper in the typed
priority-queue macro — did pass a const pointer, and was split into
mutable and `_cbytes` forms; the compiler found it immediately once the
hole was closed.

Const access is not lost: it moves to the correctly typed `_cbytes`
variants, which is the access those callers should have had.

### Guard

`test/integration/const_correctness_test.c` calls every `_cbytes` accessor
through a genuinely `const`-qualified pointer. Reintroducing a mutable
return on a const parameter breaks the build rather than silently
restoring the hole.

## API-002 — One error vocabulary, grown where a recurring case has none

This entry records how the library's error codes grow (issue #11): every
module returns `semantics/error.h`'s one `Error`, and a case that recurs
with no precise code gets one, in the gap of its range. `error.h`'s guide
had offered a domain enum per subsystem instead.

| Field          | Value                                                             |
| -------------- | ----------------------------------------------------------------- |
| Status         | Shipped (VERIFY-173)                                              |
| Scope          | `semantics/error.h`; the pops of `data/vec`, `data/deque`, `data/stack.h` and `data/queue.h`; `util/file.h` |
| Category       | A — Public API shape. See `docs/decision-families.md`.            |
| Cross-refs     | Issue #11; VERIFY-172, which found it open; VERIFY-173, the change and its pins; `RELEASES.md`, "Since v1.3.0". |

### The question

`error.h`'s extension guide gave two ways to grow: a code added before
`ERR_COUNT`, or a domain-specific enum (`ErrorJson`, say) for a
subsystem. No module of the library defines such an enum; each `Result`
it returns is at `Error`. Two cases had no precise code and took a vague
one: a pop from an empty container returned `ERR_INVALID_STATE`, and
`util/file.h` returned `ERR_IO_FAILED` for every failure to open or move a
file, where `ERR_NOT_FOUND` and `ERR_PERMISSION` exist.

### The decision

Decided by the author, 2026-12-02: the one shared set grows (issue #11,
path (a)).

- **A recurring case with no precise code gets one**, in the gap of its
  range, before the next range begins: a code keeps its number, and a
  range its meaning. `ERR_EMPTY` (104, in the resources' range) is the
  first: a container holds no element to take or read.
- **No domain enum.** A second error type would need a `Result` for each
  pair of types and a conversion at each boundary between modules; the
  guide's third step is gone.
- **A module returns the most precise code it can know.** The pops return
  `ERR_EMPTY`. `util/file.h` reads `errno` after a failed `fopen` or
  `rename`: `ENOENT` gives `ERR_NOT_FOUND`, `EACCES` and `EPERM`
  `ERR_PERMISSION`, and anything else, or a C library that sets none,
  `ERR_IO_FAILED`, as before. C99 names none of the three, so each is
  read where it is defined; Windows' `MoveFileExA` reports through
  `GetLastError`, not `errno`, and its failure stays `ERR_IO_FAILED`.

### Compatibility

A caller that compared a pop's error with `ERR_INVALID_STATE` compares it
with `ERR_EMPTY`; one that took `util/file.h`'s `ERR_IO_FAILED` for every
failure may now be given `ERR_NOT_FOUND` or `ERR_PERMISSION`. Both are
changes since v1.3.0, which is not changed (`RELEASES.md`). No code's
number changes: 104 was a gap value, for which `error_message` gave
"Unknown error".

### Verification

`error_message` gains a case, a path more to its return: in each unit
that proves it, its postcondition and its frame gain a part on that path,
both proved (VERIFY-173). The pops' contracts state `ERR_EMPTY` where they
stated `ERR_INVALID_STATE`, with no goal added. `test/util/file_test.c`
writes into a directory that does not exist, and expects what `file.h`
makes of the `errno` the C library's own `fopen` gives for that path.

## API-003 — util/ takes and gives texts with their length, and says why it failed

This entry records the review of `util/`'s functions before v2.0.0, the
first release that would hold them to their names and types: what a text
is, what a prefix means, and what a function gives back when it fails.

| Field          | Value                                                             |
| -------------- | ----------------------------------------------------------------- |
| Status         | Shipped (VERIFY-329)                                              |
| Scope          | `util/str/`'s five headers, `util/file.h`, `util/parse.h`, `util/log/` |
| Category       | A — Public API shape. See `docs/decision-families.md`.            |
| Cross-refs     | API-002, one error vocabulary; VERIFY-328, the defects of these headers fixed before their review; VERIFY-329, the change and its pins; `RELEASES.md`, "Since v1.3.0". |

### The question

Each function did what its comment said. What the headers did not do was
agree, with each other or with `core/`:

- **Two types for one thing.** `core/slice.h` has `str_t`, a pointer to a
  text and its length; `util/str/str_view.h`, three days younger, had
  `str_view_t`, the same two members, and most of its 21 functions did what
  one of `slice.h`'s does. No record says why. And no text went from one
  header of `util/` to another with its length: what `file.h` read,
  `str_split.h` measured again, and what that split, `intern.h`.
- **One prefix for two kinds of text.** `str_equal` compared two `str_t`s
  and `str_equals` two C strings; `str_len`, `str_join` and nine more took
  C strings, `str_take` and nine more of `slice.h`'s a `str_t`.
- **Parts without their length.** `str_split` gave a pointer to where each
  part starts: printed as a C string, the first part was the whole line. And
  it left out, silently, the parts there was no room for.
- **No reason given.** A file that is missing, one that may not be read and
  one longer than the arena were the same `None`, and so were, in
  `intern.h`, a full table and a full arena.
- **A file cut at its first zero byte**, since what was read had no length.
- **Numbers read as C source.** `parse_i64("010")` was eight and "08:30"
  zero, a leading zero being octal in C; and a number too large was the
  same error as a text that is none.
- **A name of POSIX's.** `log_level`'s `LOG_INFO` is also a macro of
  `<syslog.h>`: after that header `log.h` did not compile, and before it a
  level given to `log_msg` was `syslog`'s number.

### The decision

Decided by the author, 2026-12-22.

- **One view, `str_t`.** `str_view_t` is gone, and what `slice.h` already
  has with it. `str_view.h` keeps what it had more, on `str_t`
  (`str_compare`, `str_find_char`, `str_to_cstr`), and gains
  `str_trim_whitespace`. `intern.h` takes and gives `str_t`; `file.h` gives
  one and writes one.
- **The prefix says the kind of text.** `cstr_` is a function on a C string,
  `str_` one on `str_t`. The 14 functions on C strings are renamed, and
  `cstr_equal` ends as `str_equal` does.
- **A split gives parts, or an error.** `str_split` and
  `str_split_keep_empty` give `str_t` parts and their number, or
  `ERR_CAPACITY_EXCEEDED` where there are more than the array holds.
- **What two functions do together needs no third.** `str_split_to_parts`
  and `str_rejoin` are gone: a split, then a copy or a join, does their
  work, and `str_join` takes the parts a split gives. So is
  `file_read_all`, which read into an arena and copied to the heap: the
  library reads a file into the caller's memory, and `cstr_alloc_copy`
  copies.
- **A failure with several causes says which.** `file_read_all_arena` and
  `intern_string` return a `Result` with an `Error` of API-002's one
  vocabulary. A failure with one cause stays a `bool` or an `Option`:
  `cstr_copy_into`'s, `str_find_char`'s, `cstr_alloc_copy`'s.
- **Integers are read as people write them**: in decimal, and in hex after
  `0x`. One too large for its type is `ERR_OVERFLOW`.
- **`log_level`'s members are `LOG_LEVEL_INFO`, `LOG_LEVEL_WARN` and
  `LOG_LEVEL_ERROR`.** The macros of `log_macros.h` keep the short names,
  so that header and `<syslog.h>` do not go into one file, as its comment
  says; `LOG_INFO_MSG` and its two likes, the same as `LOG_INFO`, are gone.

### Compatibility

These are changes since v1.3.0, which is not changed; `RELEASES.md` has each
name with what to write instead. A program that is not changed does not
build: a name that is gone is not declared, and a function that kept its
name takes or gives another type. The integers are the exception: a call of
`parse_i64` compiles as before, and reads "010" as ten.

`option_usize`, `result_usize_Error` and `result_str_t_Error` are each made
by the first header that needs it, under a guard
(`CANON_OPTION_USIZE_DEFINED`, `CANON_RESULT_USIZE_ERROR_DEFINED`,
`CANON_RESULT_STR_T_ERROR_DEFINED`), so that the headers go together in any
order. A program that made one itself defines the guard too.

### Verification

`util/` was tested and not proved when this was decided. 81 of its 98 functions
have a contract since, which WP proves but for the goals that are pinned
(VERIFY-390, VERIFY-406), and CBMC checks all 98 (VERIFY-389). The tests of the
headers above state the new
behaviour, and each decision has one that fails without it: a line of more
parts than room, a file with zero bytes in it, a file that is missing and
one too long for the arena, a full table and a full arena, "010" and
"08:30", a number past each type's end, and `log.h` after a macro named
`LOG_INFO`. `test/integration/header_combination_test.c` includes the
headers that share a `Result` or an `Option` together (VERIFY-329).

## API-004 — algo/ passes the caller's context everywhere, and says "none" as an Option

This entry records the review of `algo/`'s functions before v2.0.0, the
first release that would hold them to their names and types: what a
function given to them receives, what an empty or a short array means, and
what a search returns that found nothing.

| Field          | Value                                                             |
| -------------- | ----------------------------------------------------------------- |
| Status         | Shipped (VERIFY-330, VERIFY-339, VERIFY-340, VERIFY-342)          |
| Scope          | `algo/`'s nine modules                                            |
| Category       | A — Public API shape. See `docs/decision-families.md`.            |
| Cross-refs     | API-003, the same review of `util/`; VERIFY-330, the change and its pins; `RELEASES.md`, "Since v1.3.0". |

### The question

The nine modules have one design: a generic function on `void*`, a macro
that gives it the element's size, and functions made for a slice of one
type. They did not keep it everywhere:

- **Map's functions had no context.** A comparator, a predicate and a
  fold's function receive the caller's `void* ctx`; a map's did not, so a
  scale or an offset had to be a global variable.
- **One macro made two functions.** `DEFINE_ALGO_MAP(int, double)` made a
  map from `int` into `double` and a map in place on `int`. A second map
  from `int` made the second one twice, an error, and so needed another
  macro, and a map in place alone a third.
- **A map cut short in silence.** Where the output slice was shorter than
  the input, as many elements were mapped as it had room for, and nothing
  said so.
- **"Not found" as a number.** `algo_find_index_slice_T` and
  `algo_find_sorted` returned `CANON_USIZE_MAX`, an index like another to
  the compiler, where `algo_find_slice_T` beside them returned an
  `Option`.
- **A macro with two forms.** `ALGO_FOLD_RESULT` was an expression in GNU
  C, and under `CANON_NO_GNU_EXTENSIONS` a statement with a seventh
  argument: a program written for one did not compile with the other. No
  test called it; the test had a copy of its loop.
- **An empty array that was refused.** The slice functions took an empty
  slice whose pointer is NULL. The generic functions failed their contract
  for the same array, which is what a `dynvec` has before its first push.
- **A cast that hid a wrong function.** Each typed macro cast the function
  it was given: one of another type, with a `const int*` for the
  `const void*`, compiled, and C does not define what calling it does.

### The decision

Decided by the author, 2026-12-22.

- **Every function given to `algo/` receives the context**, map's too, last,
  and may ignore it.
- **One macro, one function.** `DEFINE_ALGO_MAP(in_type, out_type)` makes
  the map from one slice into another, whose types may be the same;
  `DEFINE_ALGO_MAP_INPLACE(type)` the map of a slice in place.
- **An output shorter than the input is a failed contract**, as it is for
  `mem_copy_bytes`; with the checks off nothing is written. To map a part,
  pass a part: `slice_T_take(sv, n)`.
- **An index that may not be there is an `option_usize`**, as in `util/`.
  The bound searches keep their `usize`: a bound is always there.
- **`ALGO_FOLD_RESULT` and `ALGO_FOLD_RESULT_VEC` have one form**, a
  statement whose last argument receives the result, with every compiler
  and every setting.
- **NULL with the length 0 is an empty array**, at each level, and NULL with
  a length a failed contract.
- **No macro casts the function it is given**: the compiler checks its type.

The rest stays as it was: any and all, filter, reverse, sort, unique and the
bound searches do what they did, and take what they took.

### Compatibility

These are changes since v1.3.0, which is not changed; `RELEASES.md` has each
name with what to write instead. A program that is not changed does not
build where a decision above changes a type, a name or a number of
arguments. What builds and behaves otherwise: an output slice shorter than
the input, and a NULL array, as above.

`option_usize` is made by the first header that needs it, under
`CANON_OPTION_USIZE_DEFINED` (API-003): `algo/find/find.h` and
`algo/search/search.h` are two of them now.

### Verification

`algo/` was tested and not proved when this was decided. Each of its functions has
a contract since, which WP proves but for the goals that are pinned (VERIFY-370,
VERIFY-374). Each decision but the last has a test that
fails without it: the context at each of map's six forms, two maps from one
type in one file, a shorter and a longer output, a search that finds
nothing, a fold that stops as the body of an `if`, and a NULL array of
length 0 at every generic function. The last is the compiler's to hold:
given a function of another type, GCC 14 and Clang 18 refuse the program,
and GCC 13 and TinyCC warn. `test/integration/separate_compilation_test.c`
calls `algo/`'s functions through their declarations alone, for the first
time, and `header_combination_test.c` includes the nine modules together
(VERIFY-330).

### Added on 2026-12-24 (VERIFY-339)

The nine modules were read function by function against what their comments
promise. Three answers of the author's came of it:

- **A typed macro checks the type it is told.** It was only given to
  `sizeof`: `ALGO_SORT_TYPED(longs, n, int, cmp, NULL)` compiled, and sorted
  by the size of an `int`. The size it passes has `0u * sizeof((array) ==
  (Type*)NULL)` in it now: 0, with nothing evaluated, and a comparison that
  C++ refuses, and C diagnoses, where the two pointers' types differ. A
  `void*` passes. `1 ? (array) : (Type*)NULL` would do the same, but TI's
  `cl6x` warns of a constant condition. The macros have the comparison in two
  pairs of parentheses, `sizeof(((array) == (Type*)NULL))`: in one, Visual
  C++'s `/analyze` warns of the operator inside `sizeof`, wherever a macro
  is used (C6334, measured by VERIFY-340; VERIFY-342).
  `test/cpp/cpp_elements.cpp` holds the check for each module, where every
  compiler refuses.
- **An element may have any size.** `algo_sort` and `algo_reverse` refused
  one over 256 bytes, the first only where two had to be swapped. They swap
  with `core/memory.h`'s `mem_swap`, which takes two regions of any size since
  VERIFY-428: through a buffer of 64 bytes on the stack, and byte by byte where
  they are larger. Until then the buffer had 256, whatever was swapped.
- **A sequence can be filtered in place**, at each level: the generic
  function's contract failed at the first element that stays where it is.

---

## API-005 — C++ programs use the same headers, and there is no C++ library

This entry records how far Canon-C goes with C++: a C++17 program includes
the headers a C program does, and that is all there is.

| Field          | Value                                                             |
| -------------- | ----------------------------------------------------------------- |
| Status         | Shipped (VERIFY-335)                                              |
| Scope          | Every public header                                               |
| Category       | A — Public API shape. See `docs/decision-families.md`.            |
| Cross-refs     | VERIFY-335, the change, its tests and what they found; the README, "From C++"; `core/primitives/types.h`, "C++"; `21 · C++`. |

### The question

Canon-C is written in C99 and said nothing of C++. A C++ program that
included it met four things:

- **It mostly worked.** Of the 63 tests, 49 compiled as C++17 with GCC, and
  passed. The other 14 failed for one word: `_Bool`, which is no type of
  C++, and which names types of the library, `result__Bool_Error` for one.
- **It was not C++17.** Eight headers made values in ways that GCC and
  Clang take in C++ as extensions of their own, and Visual C++ does not.
- **It let through what is wrong.** With `_Bool` supplied, a vector of
  `std::string` compiled, copied the strings' bytes, and stopped with
  `free(): invalid pointer`.
- **Its functions had C++ names.** A C file could not link to a container
  that a C++ file defines, nor the other way round.

Three answers were possible: C only, and said so; the headers usable from
C++ and tested there; or a C++ library of its own, with wrappers whose
destructors free, and operators.

### The decision

Decided by the author, 2026-12-23: "Usable from C++, no C++ library".

- **One text for both languages.** The words in which C and C++ differ are
  in one section of `core/primitives/types.h`, whose names the headers use,
  but for the few places where a header tests `__cplusplus` itself. A C
  compiler reads what it read before.
- **C++17 and later**, each function doing what it does in C, and CI
  compiling the tests as C++ to show it.
- **What cannot be right does not compile.** A container and a Result check
  that their values may be copied byte for byte.
- **The names other files see are C's**, whichever language defines them.
- **No wrappers.** C++ has `std::optional`, `std::span` and `std::expected`.
  The provers read C, so that such a layer would be the one part of the
  library nothing proves; and an operator that can fail would hide what
  Canon-C is there to show. The question is open again if C++ users ask for
  them after v2.0.0.

### Compatibility

Nothing changes for a C program, but that `RANGE_FOR` compiles at
`-std=c99`, where it did not with GCC and Clang (`RELEASES.md`).

### Verification

The tests, compiled as C++, are the evidence for C++; the proofs, the MISRA
check and CompCert read the headers as C and say nothing of it. That C's
reading did not move was checked before the change was made: the same object
file for each of the tests at fourteen settings of GCC and Clang, and the
same program for Frama-C at each of its proved units (VERIFY-335).
