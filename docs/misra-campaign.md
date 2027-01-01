# MISRA C:2012 — Campaign Record

This document exists because the per-record files (`deviations.md`,
`verification.md`, `traceability.md`) answer *"what is the status of finding
X?"* but not *"what happened here, and what is it worth?"* Sixteen commits
moved the advisory count from 1672 to 53, and a reader arriving cold cannot
reconstruct from the records alone what that number means. (The count is
**66** today, 67 as a 32-bit platform: 54 from VERIFY-031, 55 from
VERIFY-044, 60 and 66 from VERIFY-054, unmoved by VERIFY-055, 57 from
VERIFY-068, which fixed ten and classified every other finding, 58 from
VERIFY-163, 62 from VERIFY-177, 63 from VERIFY-178, 66 from VERIFY-330,
69 from VERIFY-334, which told Cppcheck the platform, 68 from
VERIFY-339, 69 from VERIFY-356, 70 from VERIFY-384, 68 from VERIFY-385
and 66 from VERIFY-414; see "Current count" below and the dated notes at the end.
Every "53" below describes the campaign's close.)

It is written to be read by someone deciding whether to trust this work.

---

## The headline, stated honestly

**The campaign's value was two real defects and a complete classification of
everything else. The count going down is mostly the classification becoming
explicit, not code becoming correct.**

That is a less impressive sentence than "we eliminated 1619 violations," and
it is the accurate one. A qualified assessor will ask exactly this question,
and the answer should not have to be extracted.

---

## Why the raw number cannot be read as a defect count

Four separate effects sit between "1672" and "53", and they do not decompose
into a clean arithmetic.

### 1. The two figures were measured with different instruments

On 2026-07-25 (Commit 12, `MISRA-SCAN-001`) the scan surface changed from
114 headers to 86. `*_impl.h` and `*_mangle.h` are internal template
fragments: they are never compiled alone and depend on macros their including
entry point supplies. Handed to cppcheck as standalone translation units,
they produced findings that described the scan rather than the code.

Excluding them cost 10 findings and **zero analysis coverage** — every
fragment is still reached through an entry point that is scanned, verified by
include-graph reachability (28 fragments, 0 unreached). But it means the
pre- and post-2026-07-25 numbers are **not comparable**, and the ledger is
kept in two segments for that reason:

```
pre-2026-07-25 surface (114 headers):  1672 → 108
corrected surface       (86 headers):    98 →  53 → 54 → 55 → 60 → 66 → 57 → 58 → 62 → 63 → 66 → 69 → 68 → 69 → 70 → 68 → 66
```

The steps after 53 are not part of the campaign. The first is VERIFY-031's
`__FRAMAC__`-only `vsnprintf` declaration, the third rule-21.2 site of the
same shape as diag.h's two (see "2026-10-02 — 53 → 54" below); the others
are listed under "Current count" below.

Anyone quoting "1672 → 53" as a single reduction is quoting across an
instrument change.

### 2. Counts are lower bounds, and can rise after genuine cleanup

cppcheck reports at most **one MISRA violation per source line**. A line
violating three rules shows one until that one is fixed or suppressed, then
the next surfaces. This is measured, not theoretical: suppressing the 892
findings covered by the initial deviation records took the count from 1672 to
1004 — a drop of 668, not 892, because **224 previously shadowed findings
appeared on the same lines**.

A count that *rises* after cleanup is therefore surfacing, not regression.
Every count in this project is a count of visible findings under the
then-active suppression set.

### 3. A large share of the reduction is classification, not change

The current suppression set is 12 project-wide command-line rules
(`MISRA-DEV-001..010`) plus **207 inline per-site suppressions** (153 at
the campaign's close; counted 2026-12-29 for VERIFY-385, every
`cppcheck-suppress misra-c2012-*` comment in the library's headers and
`integrations/`'s, a count `8 · Records` holds this table to):

| rule | sites | at the close | record | what it is |
|---|---|---|---|---|
| 20.7 | 139 | 117 | MISRA-DEV-012 | macro parameter parenthesisation in template machinery |
| 19.2 | 23 | 13 | MISRA-DEV-014 | unions — the tagged union *is* the Result type |
| 21.3 | 15 | 9 | MISRA-DEV-015 | `mem_alloc`/`mem_free` wrappers and dynstring's allocation |
| 21.6 | 6 | 6 | MISRA-DEV-016 | `<stdio.h>` at the two documented entry points |
| 2.4 | 13 | 0 | MISRA-DEV-017 | `static_require` at C99, a struct with a tag since VERIFY-385 — being declared *is* the assertion |
| 2.3 | 5 | 5 | MISRA-DEV-017 | the same with an array type, in the two headers `static_require`'s own includes |
| 21.1 | 3 | 3 | MISRA-DEV-011 | the `_POSIX_C_SOURCE` feature-test protocol in `util/stopwatch.h` |
| 1.2 | 3 | 0 | MISRA-DEV-018 | compiler atomic intrinsics for lifetime tokens, under `CANON_LIFETIME_DEBUG` |

> **Note (2026-11-03): the table was stale.** Until today it gave the
> close's 153 as current, and its 21.1 row cited no record. The twelve
> added since, each a new site of an existing kind, found by reading the
> history of every suppression:
> - 1.2 ×2, MISRA-DEV-018, `lifetime.h` (5b45aeb, 2026-08-17);
> - 19.2 ×4, one each at `bitset.h` (19febec), `priority_queue.h`
>   (ce9c73b), `range.h` (c9138f4, VERIFY-028) and `fold_impl.h`
>   (21506e4, VERIFY-044);
> - 20.7 ×2, `option_defn.h`'s aggregate variants (98b5283, VERIFY-038);
> - 21.3 ×4, `dynstring.h`'s growth paths (fd9664f, VERIFY-053).
>
> Suppressed findings are not counted, so none of the twelve is among the
> 66; each is a new site of a kind its record already deviated. The records' own scope lines (MISRA-DEV-012, 014
> and 015 in `deviations.md`) carry the same note.

> **Note (2026-12-29, VERIFY-381): 36 more since,** each beside a record's name
> that argues its kind. 2.3 ×10 are the static assertions of the AUTOSAR
> adapter, one a type it checks (VERIFY-075); 19.2 ×6, 20.7 ×19 and 1.2 ×1 are
> new instances of `Option` and `Result`, new macros and one more atomic level.
> The table said 165 until today.

> **Note (2026-12-29, VERIFY-385): 6 more.** 2.3 ×3, `sizes.h` refusing a limit
> of 0 and an alignment that is no power of two; and 21.3 ×2, `dynstring.h`
> asking for less where the heap has no room for the double; and 20.7 ×1, the
> macro of an Option's None, which names its type alone. `static_require`
> is a struct at C99 now, no array type, and its 13 sites are rule 2.4's.

None of these changed code. They record *why the code is the way it is*.
That has real value — it is the difference between an unknown and a known,
justified decision — but it is not defect removal, and this record does not
present it as such.

### 4. The rest were mechanical transforms of modest value

Rules 10.4, 15.6, 12.1, 14.4, 17.7, 20.7, 17.8, 10.7, 13.3, 12.3, 14.2 and
10.8 were driven to zero by changing code. Honestly assessed:

- **Some genuinely improved clarity.** Rule 10.8 ("name the composite, then
  cast the name") made several pointer-arithmetic expressions easier to read
  and reason about, and one of its sites exposed a contract that had been
  silently weakened by an earlier edit — caught by assembly diff.
- **Some were close to neutral.** Splitting `T x = A, y = B;` into two
  declarations (12.3) satisfies the rule and changes nothing a reader cares
  about. Several transforms were verified assembly-identical.
- **All of them cost verification effort.** Each sweep required a five-gate
  check: ctest, assembly equivalence, WP token proof, MC/DC A/B, and a local
  rescan. That effort was worth spending on the ones that found something and
  was overhead on the ones that did not.

---

## What the campaign actually found

Three defects, none of which the test suite caught by passing.

### Rule 5.7 → eleven public header pairs that could not be compiled together

Analysing rule 5.7 revealed that `fold_decl.h`, `fold_impl.h` and
`hashmap_decl.h` each instantiated `CANON_RESULT(bool, Error)` without
joining the `CANON_RESULT_BOOL_ERROR_DEFINED` guard protocol, and that
`log.h` carried a private variant aliased to the same tag — mutually
exclusive with any other instantiating header. A pairwise compile matrix
found **53 failing header pairs, 42 after the fix** — eleven pairs of public
headers that a user combining them could not compile.

Fixed in Commit 15, guarded by `test/integration/header_combination_test.c`,
which fails to build on the parent commit.

### Rule 11.8 → a const hole in a formally verified library

Ten accessors across `arena`, `pool`, `bitset`, `priority_queue` and
`stringbuf` accepted a `const` pointer and returned mutable access to the
object's storage. A caller holding only a `const Arena*` could obtain a
writable `bytes_t` and mutate the arena. Demonstrated under
`-Wall -Wextra -Wpedantic`, compiling cleanly:

```
before: 0x11
after : 0xEE      ← written through a const parameter
```

`pool_get` was the starkest case, returning a raw `void*` from a `const
Pool*` although `pool_get_const` already existed. The `const` was decoration.

Fixed in Commit 16 by following the convention `slice.h` and `array.h`
already used, which removed the qualifier cast entirely — so **rule 11.8
cleared by fix, with zero suppressions**. Recorded as API-001 in
`design-decisions.md`, guarded by
`test/integration/const_correctness_test.c`.

### CompCert → an alignment assumption that would have disabled an MC/DC closure

Not a MISRA finding, but from the same programme of adding instruments. The
CompCert portability job's first run rejected one translation unit and failed
one test. The second was `pool_test`'s `test_init_arena_alloc_fails_after_guard`,
which assumed a `static u8[65]` would be 16-byte aligned. C99 guarantees only
`alignof(unsigned char) == 1`; GCC and Clang over-align, CompCert does not.

The consequence was worse than a failed assertion: without the over-alignment
the setup allocation lands at `pad + 1` instead of `1`, `pool_init` returns
false at the *early guard* rather than at the line the test exists to reach,
and `EXPECT(!ok)` still passes. **The MC/DC gap-closure would have silently
stopped closing anything.** The test's own `EXPECT(arena_used == 1)` caught
it — that assertion is the canary and is documented as such.

---

## Two measurement-surface corrections

Twice the campaign found that the *instruments* were misreporting, and both
are recorded because a project whose product is evidence has to treat wrong
evidence as a defect.

**MCDC-001 — min/max ternaries are branchless.** GCC gimplifies a
min/max-shaped ternary to `MIN_EXPR` at every optimisation level including
`-O0`, emitting neither a branch nor a condition record. Commit 9's clamp
folds therefore moved the MC/DC aggregate from 1679/1900 to 1671/1892 with
**zero coverage lost** — every removed outcome was fully covered before the
fold and every missed-set was byte-identical. Found by a docs-versus-run
audit after the documented figures stopped matching the job output. The
standing rule: a min/max-shaped fold is a measurement-surface change, not a
coverage change, and must be verified with a pre/post per-line condition
diff.

**The max-per-file aggregation artifact.** The MC/DC report takes the maximum
condition total per file across translation units, so a broad-but-shallow
integration test displaces a narrow-but-thorough one as the maximum and
lowers the reported percentage for files nobody touched. Commit 15's
`header_combination_test` triggered this and it went unnoticed because the
coverage job is report-only. Both `test/integration/` compile-time guards are
now excluded from the coverage *run*, and untouched files stop moving.

---

## What this campaign does *not* claim

- **Not MISRA compliance.** cppcheck's MISRA addon covers roughly 60–70% of
  the rules and is not a qualified checker. For certification, a qualified
  tool (Polyspace, LDRA, PC-lint, Parasoft) is required. The workflow says
  this at the job that produces the number.
- **Not a defect-free library.** It claims that 66 findings remain, and a
  67th as a 32-bit platform (53 at the campaign's close; 54 with
  VERIFY-031's axiom declaration; 55 since VERIFY-044; 66 since VERIFY-054;
  57 since VERIFY-068; 58 since VERIFY-163; 62 since VERIFY-177; 63 since
  VERIFY-178; 66 since VERIFY-330; 69 since VERIFY-334; 68 since
  VERIFY-339; 69 since VERIFY-356; 70 since VERIFY-384; 68 since VERIFY-385;
  66 since VERIFY-414, see the note under the next heading), each one classified, and that the instrument producing
  that number is itself tested
  — the `canary/misra_canary.h` carries three intentional violations and the
  job fails if they are not detected, because a silently-broken addon
  otherwise reports a fake-green zero.
- **Not that the remaining 66 are a backlog.** See below.

---

## The remaining 53, and why they are not a to-do list

**Current count: 66**, and 67 as a 32-bit platform (since 2026-12-31; the
`misra` job's annotations read `real 66` and `real 67`). The steps from the
53 described here:
- 54 (2026-10-02, VERIFY-031): one more 21.2, so the `21.2 x2` block below
  is `x3`.
- 55 (2026-10-29, VERIFY-044): `CANON_RESULT(_Bool, Error)` replaced
  `bool` at eight instantiations. cppcheck does not read system headers, so
  before it pasted `bool` as written; now it sees the compiler's names. The
  two 5.5 went (the `5.5 x2` block below is gone), two 5.7 came at the same
  lines (so `5.7 x12`), and one 2.3
  came at `fold.h:164`. A 19.2 that appeared at `fold_impl.h` was deviated
  inline (MISRA-DEV-014), as at every other instantiation.
- 60 (2026-11-02, VERIFY-054): one 11.4 at `hashmap_init`'s alignment
  test (the pointer as `uintptr_t` is the test), and four 5.7: hashmap's
  declarations and definitions now give the option and result tags one
  name, as they must, and the standalone scan sees each twice.
- 66 (2026-11-02, VERIFY-054 run 2): `hashmap_range.h`'s push macro was
  rewritten so that cppcheck's preprocessor expands it; before, it failed
  silently and the header's two functions were never read. Six findings
  were real (unbraced `if`s) and are fixed; six remain, two 17.3 and four
  `misra-config`, at loops whose iterator and types come from `hashmap.h`,
  which a standalone scan of the header does not include.
- Still 66 (2026-11-03, VERIFY-055): hashmap's contracts are comments to
  cppcheck, and the typed loop that replaced `memset` in `init` and `clear`
  added no finding. Predicted (Q7), measured locally with the job's command
  (the same composition), and read from the job's annotation at 173b7a2,
  978e4de and f855a66: `real 66; canary 3; total 69`.
- 57 (2026-11-11, VERIFY-068 run 1): each of the 66 read at its site. Ten
  fixed (8.4, 20.9 ×2, 15.7 ×2, 20.1, 22.8, 17.2 ×2, 8.14), and one 22.9
  surfaced where `parse_f64` now resets `errno`. The 57 are 19 deviations
  (MISRA-DEV-019 to 027) and 38 findings that are not violations
  (MISRA-TOOL-001 to 007). Predicted from a local scan, and CI's set at
  7ecd37c is the same 57, rule, file and line.
- 58 (2026-12-01, VERIFY-163): every contract now calls the handler
  through `contract_fail_`, which calls `abort` if the handler returns: a
  second 21.8 in `contract.h`, deviated with the first (MISRA-DEV-025).
  The 58 are 20 deviations and the same 38 findings that are not
  violations. Predicted from a local scan.
- 62 (2026-12-03, VERIFY-177): `CANON_FREESTANDING`, a build without a
  C library. `core/primitives/memops.h` declares the four functions such
  a build takes from its environment, `memcpy`, `memmove`, `memset` and
  `memcmp`, and Cppcheck reads them under the macro: four 21.2, deviated
  (MISRA-DEV-028). The 62 are 24 deviations and the same 38 findings
  that are not violations. Predicted from a local scan.
- 63 (2026-12-04, VERIFY-178): such a build takes `strlen` from its
  environment too, and `memops.h` declares it with the four: a fifth
  21.2, deviated with them (MISRA-DEV-028). Leaving out the heap under
  the macro moved no finding. The 63 are 25 deviations and the same 38
  findings that are not violations. Predicted from a local scan.
- Still 63, of which six are others (2026-12-23, VERIFY-329): `file.h`'s
  five 15.1 and `str_split.h`'s 15.4 go, with the `goto`s and the loop they
  were at. Six 5.7 come: `option_usize`, `result_usize_Error` and
  `result_str_t_Error` are each made in two headers under one guard, and
  the standalone scan sees each twice (MISRA-TOOL-006). The 63 are 19
  deviations and 44 findings that are not violations. Predicted from a
  local scan.
- 66 (2026-12-23, VERIFY-330): `algo/`'s searches return `option_usize`,
  and three of its headers make it under its guard: three more 5.7. The 66
  are the same 19 deviations and 47 findings that are not violations.
  Predicted from a local scan.
- 69, and 70 as a 32-bit platform (2026-12-23, VERIFY-334): no code
  changed. The job had left the platform to Cppcheck, which takes its
  host's, 64-bit Linux, where plain `char` is signed; MISRA's essential
  types keep plain `char` apart from both signs. Told `unix64`, the addon
  also reports rule 21.16 at the three functions of `core/slice.h` that
  compare text with `memcmp` (MISRA-DEV-024). The job now reads the library
  a second time, as `unix32`, the size of most embedded targets, and there
  finds one 10.8, in hashmap's `hm_home`, where `usize` is narrower than
  `u64` (MISRA-DEV-029). The 70 are 23 deviations and the same 47 findings
  that are not violations. Predicted from local scans.
- 68, and 69 as a 32-bit platform (2026-12-24, VERIFY-339): `fold_impl.h`
  made `Result<_Bool, Error>` a second time beside `fold_decl.h`, which it
  includes now: one 5.7 fewer. The 2.3 at that type's other name goes with
  the name from `fold.h` to `fold_decl.h`. The 69 are 23 deviations and 46
  findings that are not violations. Predicted from local scans.
- 69, and 70 as a 32-bit platform (2026-12-25, VERIFY-356): hashmap's
  `insert` calls `get_or_null` where the map is at its load limit, so the
  scan of the library alone sees a public function used, and only in its
  own file: a fourth 8.7 there (MISRA-TOOL-007). The 70 are 23 deviations
  and 47 findings that are not violations. Predicted from local scans.
- 70, and 71 as a 32-bit platform (2026-12-29, VERIFY-384): a lifetime id
  says which counter it was drawn from by that counter's address (OWN-004),
  an integer made of an object's address in `lifetime.h`: a third 11.4
  (MISRA-DEV-023). It took the owner's address before, a `const void *`'s,
  which is rule 11.6's and suppressed for the project (MISRA-DEV-010). The
  71 are 24 deviations and the same 47 findings that are not violations.
  Predicted from local scans.
- 68, and 69 as a 32-bit platform (2026-12-29, VERIFY-385): the two 17.3 at
  `dynstring.h`'s `__builtin_expect` go, for `CANON_NO_GNU_EXTENSIONS` leaves it
  out now, as this page's record said it did (MISRA-TOOL-005); `file.h`'s 22.8
  goes with the call it was at. One 17.3 comes at `hashmap_fmt.h`, which a
  standalone scan reads now that the header can be included once for each map,
  as it reads `hashmap_range.h` (MISRA-TOOL-004); the seven `if`s it found
  there without braces have them. The 69 are 23 deviations and 46 findings
  that are not violations. Predicted from local scans.
- 66, and 67 as a 32-bit platform (2026-12-31, VERIFY-414): the hash map's
  search for a key is one loop with one exit, where `remove`'s had three: its
  15.4 goes, the last site of MISRA-DEV-020. `insert` calls `get_or_null` no
  more, and the fourth 8.7 goes with the call. The 67 are 22 deviations and 45
  findings that are not violations. Predicted from local scans.

The blocks below, and the rest of this section, describe the 53 at the
campaign's close; VERIFY-068's table gives each of the 57, VERIFY-163
the 58th, VERIFY-177 the 59th to the 62nd, and VERIFY-178 the 63rd.
`tools/misra/pins.txt` has the 67 of today, each with its record.

The largest blocks, from the CI #1202 report:

```
5.7  x10    8.7  x5    15.1 x5    11.9 x4
17.2 x2    21.16 x2    22.8 x2    21.2 x2    5.5 x2    15.4 x2
```

That is the top of the distribution — 36 of the 53 — not the whole of it.
The remaining 17 are spread across rules with one to three sites each. The
complete per-rule, per-site breakdown is the `misra-report` artifact attached
to every CI run; it is deliberately not transcribed here, because a hand-copied
list is a second copy that will drift out of step with the one the tool
produces.


**The largest block, rule 5.7 ×10, has nothing left in it.** The real defect
5.7 pointed at — the eleven uncompilable header pairs — was found and fixed
in Commit 15. What remains is the *guard protocol itself* being visible to
the tool: `result_bool_Error` is textually declared across eighteen headers,
each guarded so that exactly one definition is active per translation unit,
with a test that fails on the parent commit if the protocol is broken.
cppcheck scanning each header standalone sees a repeated tag and reports 5.7.
It is the mechanism working, not a problem.

Two things could move that number, and neither is required:

1. **Write a deviation record.** Honest bookkeeping — the mechanism is now
   provably sound and worth documenting. Costs an afternoon, changes no code,
   moves 10 findings from "unexplained" to "explained."
2. **Refactor to a single canonical instantiation header.** Arguably better
   architecture — one source of truth for the shared type. But it is an
   API and layering change with real risk, and it should be judged as a
   design decision on its own merits, **not adopted because a rule counts
   the current arrangement.**

The same test applies to the rest. `11.9` is a null-pointer-constant
convention. `15.1` is `goto` in `file.h`'s cleanup paths — which the README
explicitly recommends as the right tool for error-handled functions. `8.7`
is linkage visible only to a standalone-TU scan. **These are findings, not
faults.**

The governing rule for this project: **a finding is worth acting on when
acting on it makes the code better, not when it makes the count smaller.**
Two of the seventeen rules driven to zero were worth it because they exposed
defects. Most of the others were worth it because the transform was cheap and
the result marginally clearer. Some were neither, and were classified rather
than changed — which is the correct outcome and should not be read as
avoidance.

---

## Instrument integrity

Three properties make the number above meaningful rather than decorative, and
each was established after a specific failure:

- **The canary.** `canary/misra_canary.h` carries three intentional
  violations and the job fails if they are not all detected. They are
  observed as rules 10.1, 14.4 and 21.6; per-line masking means the second
  can also surface as 15.1, which is why the workflow records it as
  "14.4/15.1" rather than pinning one spelling. This exists because the job once reported "0 violations" while
  cppcheck was silently discarding the addon's style-severity findings.
  Rule 21.6 appears in the canary, which is why the `MISRA-DEV-016` stdio
  deviation is applied per-site and never globally — a global suppression
  would blind the self-test.
- **The runner is pinned.** `ubuntu-24.04`, not `ubuntu-latest`, because the
  finding set is a function of the cppcheck version that comes from the
  runner image. During an image migration the count flipped between 780 and
  1004 across pushes. Pinning the image pins the tool pins the baseline.
- **The count is pinned and echoed, and since VERIFY-068 enforced.** The
  expected real count is written into the job. Until VERIFY-068 it was
  advisory — real violations did not fail the build — and a change in it
  was visible in the log rather than silent. Since its third run, each real
  finding is pinned by file and rule with its record
  (`tools/misra/pins.txt`), and a difference fails the job.

  **This earned its keep at CI #1262.** The bitset arc's VERIFY-020 F1
  guard, `require_msg(capacity <= CANON_USIZE_MAX - 63u, ...)`, tripped
  rule 12.1 (explicit operator precedence) and moved the count 53 → 54.
  Nothing failed — advisory findings do not fail the build — and the
  commit that introduced it had claimed to be pin-neutral, having
  measured MC/DC and reasoned about WP while never considering MISRA at
  all. The echoed count is the only reason it was noticed. Parenthesised
  at fad155a to match `core/memory.h:343`/`:381`, which already wrote the
  bracketed form; back to 53 at CI #1263 and unmoved since.

  The general lesson is not about parentheses. A claim that a change is
  "pin-neutral" has to **enumerate** the pins — this project has four
  gating analysis surfaces (WP, MC/DC, MISRA, clang-tidy) across 21 of
  its 29 CI jobs, and naming a number from memory instead of reading the
  workflow got it wrong twice in consecutive commits.

---

## Where the records live

| question | file |
|---|---|
| Why is finding X acceptable? | `deviations.md` — MISRA-DEV-001..029, MISRA-TOOL-001..007, MISRA-SCAN-001, MISRA-CFG-001 |
| What does WP prove, and what does it not? | `verification.md`, and the VERIFY records of `deviations.md` |
| What is the coverage, and when did it move? | `traceability.md`; `history.md` has what was done, and when |
| Why is the API shaped this way? | `design-decisions.md` — API-001..005, OWN-001..004 |
| What happened across the campaign? | this file |

There is no CHANGELOG. What a program written for v1.3.0 has to change is in
`RELEASES.md`, "Since v1.3.0". The rest of the change record is the CI history:
every landed commit has an Actions run carrying its verification, coverage and
MISRA results, and the records above cite those runs by number.

---

## 2026-10-02 — 53 → 54 (VERIFY-031)

One finding added, rule 21.2, at `data/stringbuf.h`'s `__FRAMAC__`-only
extern redeclaration of `vsnprintf`. That redeclaration is the trusted
axiom VERIFY-031 design item 5 specifies, and it has the same shape as
`semantics/diag.h`'s two (`snprintf`, `fprintf`), already among the 53.
Cppcheck analyses every configuration, including `__FRAMAC__`, so it
cannot be avoided without moving the axiom out of the header it specifies.
First seen at CI #1319 (f6e54ca), reproduced locally with Cppcheck 2.13.0,
and pinned in the job's ledger from the next commit. `21.2 x2` in the table
above is now `x3`.

## 2026-10-29 to 2026-11-03 — 54 → 66 (VERIFY-044, VERIFY-054), held at VERIFY-055

Three steps, each predicted from a local scan with the job's command
before the push, except the last, which run 2 of VERIFY-054 showed:
54 → 55 (VERIFY-044, `_Bool` in `CANON_RESULT`), 55 → 60 (VERIFY-054,
hashmap's alignment test and shared tag names) and 60 → 66 (VERIFY-054 run
2, `hashmap_range.h` read for the first time). Each is described under
"Current count" above, and in the job's log. VERIFY-055 moved nothing: 66
at f855a66.

## 2026-11-11 — 66 → 57 (VERIFY-068), every finding classified

The first part of the project's item 2 (AUTOSAR Classic). Every one of
the 66 was read at its site: ten fixed, two of them by the author's
decision (merge sort without recursion; `mem_copy` without `restrict`), 19
deviated with a record each, 38 shown not to be violations, from cppcheck's
dump or its addon's source. Run 1 matched all eleven predictions
(`real 57; canary 3; total 60` at 7ecd37c). Runs 2 and 3 pin the 57 by
file and rule and make a difference fail the job: the count stops being
read by hand.

## 2026-11-13 — held at 57 (VERIFY-077), four rule-21.2 violations the addon missed

clang-tidy's `cert-dcl37-c`, CERT's DCL37-C, found four functions at file
scope whose names began with an underscore, which C reserves there, as
rule 21.2 forbids: `_hm_home`, `_hm_wrap` and `_hm_normalize_hash` in
`data/hashmap/hashmap_impl.h`, and `_stringbuf_append_bytes` in
`data/stringbuf.h`. A search of the headers found a fifth,
`_hm_lifetime_next_id_`, under `CANON_LIFETIME_DEBUG`. Cppcheck's addon
reported none of them: its rule 21.2 check (`misra_21_2` in 2.13's
`misra.py`) flags a function named as one of the standard library's, and a
macro named like `__BUILTIN_`, not other reserved names. Each was renamed
without its underscore, so the count stays 57; `docs/cert-cwe.md` lists
the CERT checks that found them.

## 2026-12-23 — the ThreadX adapter, read in its own workflow (VERIFY-332)

`integrations/threadx/canon_threadx.h` needs ThreadX's headers, which the
`misra` job does not have, so it was not in any count above, and is not now.
Each adapter job of `20 · ThreadX` reads it with the same addon against the
headers of the port it has built (`tools/threadx/analysis.py`), but for the
Windows ones (VERIFY-345), which have Visual C++'s `/analyze`, and a finding
fails the job. Every rule the addon knows is on but two advisory ones, 15.5
and 2.5 (MISRA-DEV-001, MISRA-DEV-002), where the `misra` job suppresses
twelve for the library; no comment in the header can turn one off. The
canary's idea is kept, inside the file under test: each scan is repeated on
a copy with a violation planted in each of the header's functions, and every
one must be found.
