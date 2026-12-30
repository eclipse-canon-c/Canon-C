# Requirements Traceability Matrix

## Coverage Record

### Baseline (Branch Coverage)

| Field              | Value                                                        |
|--------------------|--------------------------------------------------------------|
| **Date**           | 2026-04-07                                                   |
| **Version**        | v1.3.0                                                       |
| **Commit**         | 669d6a7                                                      |
| **CI run**         | Canon-C CI #668                                              |
| **CI job**         | coverage                                                     |
| **Branch**         | master                                                       |
| **Compiler**       | GCC 13.3.0                                                   |
| **Build type**     | Debug                                                        |
| **Flags**          | `--coverage -fprofile-arcs -ftest-coverage`                  |
| **Tool**           | gcov (GCC 13.3.0) + lcov                                    |
| **Runner**         | ubuntu-latest (GitHub Actions)                               |
| **Scope**          | Library headers only — test files excluded                   |
| **Test binaries**  | 51                                                           |

### First MC/DC Measurement

| Field              | Value                                                        |
|--------------------|--------------------------------------------------------------|
| **Date**           | 2026-04-07                                                   |
| **Version**        | v1.3.0                                                       |
| **Commit**         | 0a22f76                                                      |
| **CI run**         | Canon-C CI #677                                              |
| **CI job**         | coverage                                                     |
| **Branch**         | master                                                       |
| **Compiler**       | GCC 14.2.0                                                   |
| **Build type**     | Debug                                                        |
| **Flags**          | `--coverage -fcondition-coverage`                            |
| **Tool**           | gcov-14 --conditions (MC/DC) + lcov (branch)                |
| **Runner**         | ubuntu-latest (GitHub Actions)                               |
| **Scope**          | Library headers only — test files excluded                   |
| **Test binaries**  | 51                                                           |

### Current Measurement

| Field              | Value                                                        |
|--------------------|--------------------------------------------------------------|
| **Date**           | 2026-12-29                                                   |
| **Version**        | v1.3.0                                                       |
| **Commit**         | VERIFY-382's change                                          |
| **CI run**         | `3 · Static analysis & coverage` on that push, which VERIFY-382's close names; the figures were measured with the job's steps before it |
| **CI job**         | `coverage` in `.github/workflows/analysis.yml`               |
| **Branch**         | master                                                       |
| **Compiler**       | GCC 14.2.0                                                   |
| **Build type**     | Debug                                                        |
| **Flags**          | `--coverage -fcondition-coverage -DCANON_CHECKED_FORCE_FALLBACK -DCANON_BITS_FORCE_FALLBACK -DCANON_NO_REQUIRE` |
| **Tool**           | gcov-14 --conditions (MC/DC) + lcov (branch)                |
| **Runner**         | ubuntu-24.04 (GitHub Actions), pinned since 25133fe          |
| **Scope**          | Library headers + Shape-B cover TUs — test files excluded    |
| **Test binaries**  | ctest registers 63 tests, and the coverage run leaves out four, so runs 59: `contract_test`, the two integration guards and `hashmap_multi_test`; 14 cover TUs run beside them: `option_cover`, `result_cover`, `vec_cover`, `deque_cover`, `vec_range_cover`, `vec_fmt_cover`, `stack_cover`, `array_cover`, since VERIFY-374 `fold_cover` and `algo_typed_cover`, and since VERIFY-382 `dynvec_cover`, `smallvec_cover`, `typed_cover` and `callsite_cover` |
| **Results**        | MC/DC 2814 / 2884 (97.6%), lines 3998 / 4028, functions 1032 / 1035, branches 2303 / 2363: the table under "Results", below |

> **Note (2026-12-29, VERIFY-382): what had no measure has one.** Until now the
> table by file said nothing of the conditions of seven macros that make
> functions, dynvec.h's and smallvec.h's the longest of them, nor of the macros
> that expand where they are used: GCC counts a macro's conditions in the file
> that uses it, and the table leaves the tests out. Four cover TUs more give
> them rows, 340 outcomes, all covered. And dynstring.h's tests reach the 29
> outcomes they had missed. `3` #210, run on 245c2455, measured MC/DC 2428 /
> 2530, lines 3431 / 3471, functions 875 / 879 and branches 2152 / 2241;
> nothing else moved. Since this record `tools/coverage/pins.txt` holds each
> file's row.
>
> **Note (2026-12-29, VERIFY-381).** Until today this card described `3` #152
> (df04e9e, 2026-12-03): MC/DC 2091 / 2238, and eight cover TUs. The notes
> under "Results" say what each change since then measured here and left to its
> next run. #210 reads their sum.
>
> **Note (2026-11-01).** Until today this card described CI #1317
> (9f7a9d0, 2026-09-29), and the notes below brought it forward one run at
> a time. It now describes the latest run, and the notes below are history.
> At CI #1317 it read: the CI job "coverage + frama-c", runner
> `ubuntu-latest`, and 55 instrumented binaries (`Found 55 data files`), of
> which 4 were cover TUs (`option_cover`, `result_cover`, `vec_cover`,
> `deque_cover`), ctest registering 54.
>
> **Note (2026-10-21, VERIFY-040 round 2).** The latest measurement is
> CI #1375's (73a7b86), read from the coverage job's log by the maintainer:
> MC/DC 1870/2030 (92.1%), branches 1666/1818 (91.6%), lines 2727/2814
> (96.9%) and functions 672/675 (99.6%). `bitset_assign`'s early return
> (ebe7b05) added a decision whose four branches and four condition outcomes
> are all covered, so `data/bitset.h` is at 134/138 outcomes (MCDC-012).
> Lines do not move: gcov counts the new line and no longer the function's
> closing brace. No other executable line changed.
>
> **Note (2026-10-20, VERIFY-040 round 1).** The latest measurement is
> CI #1374's (62ce2a0), read from the coverage job's log by the maintainer,
> and every figure is CI #1373's: MC/DC 1866/2026 (92.1%), branches 1662/1814
> (91.6%), lines 2727/2814 (96.9%) and functions 672/675 (99.6%). The round
> changed no executable line.
>
> **Note (2026-10-20, VERIFY-039).** The card above describes CI #1317
> (9f7a9d0, 2026-09-29). The latest measurement is CI #1373's (140a6ac,
> 2026-10-19), whose figures are in the results table below and in the note
> that follows; since 25133fe (2026-10-09) the coverage job runs on
> `ubuntu-24.04`, pinned, where the card says `ubuntu-latest`. The card's
> other fields were not read again at CI #1373.
>
> **Coverage moved by VERIFY-039 G17 (2026-10-20; first measured at CI #1368,
> 2026-10-17).** MC/DC is now **1866/2026 (92.10%)**; branches 1662/1814
> (91.6%); lines 2727/2814 (96.9%) and functions 672/675 (99.6%), as before.
> The whole move is slice.h: 50/54 → 54/58 (+4 hit, +4 outcomes), the
> zero-length returns G17 added to `bytes_equal` and `str_equal` before
> memcmp, all four covered; MCDC-002's four are still the ones missed. No
> other file moved. CI #1373 reads the same, its figures read from the
> coverage job's log by the maintainer.
>
> **Coverage moved by MCDC-016 (2026-10-03).** MC/DC is now
> **1862/2022 (92.09%)**; lines 2727/2814 (96.9%), functions 672/675
> (99.6%), branches 1658/1810 (91.6%). The whole move is stringbuf.h:
> 101/136 → 136/138 (+35 hit, +2 outcomes) across the VERIFY-031..035 arc.
> That covers the zero state, NULL/empty arguments, the `%ls` measure
> failure, six out-of-domain guards driven by fabricated inputs, and four
> functions that `stringbuf_test` had never called and so were never in the
> denominator. Two justification rows (J1, J2: the write pass's failure
> outcomes, environmental). No other file moved.
>
> **Coverage moved by MCDC-015 (2026-09-29).** MC/DC is now
> **1827/2020 (90.45%)**; lines 2712/2797 (97.0%), functions 665/668
> (99.6%), branches 1622/1808 (89.7%). The whole move is range.h: 49/60 →
> 61/62 (+12 hit, +2 outcomes) across the VERIFY-028/029/030 arc — F1/F2
> regression tests over ranges wider than `ISIZE_MAX`, the all-negative case
> for the rewritten `range_len` decision, and two guard gaps (G1, G2). One
> justification row (J1, `step == 0`, dead by construction). No other file
> moved.
>
> **Coverage moved by MCDC-014 (2026-09-05), twice.** MC/DC was then
> **1815/2018 (89.94%)**. The priority_queue coverage arc took the aggregate
> 1796/2014 → 1816/2018 by tests (twelve gaps closed, including a swap path
> that had zero executions), then 1816 → 1815 when PQ-A made the self-swap leg
> dead by construction. The second step is a rename making a branch
> unreachable, and the measurement following the code — see MCDC-014.
>
> **Coverage moved by VERIFY-021 (2026-09-02), and DOWNWARD.** MC/DC was then
> **1796/2014 (89.176%)**, from 1795/2012 (89.215%). `lifetime_test.c` defines
> `CANON_LIFETIME_DEBUG` itself, so `canon_lifetime_next_id_` compiles in the
> coverage build — which does not set `CANON_LIFETIME` — and brings 2 condition
> outcomes into the denominator with 1 covered. The percentage falls by 0.04
> because the measurement got more honest, not less complete: the branch was
> always there and always uncovered, merely compiled out of every measured TU.
> Recorded explicitly so nobody later "fixes" the regression by deleting the
> test. Lines 5/5 in the header. The enforced gate is BRANCH coverage at 80%
> and is untouched; MC/DC remains report-only. See MCDC-013.
>
> **Coverage vs. proof provenance (2026-08-27).** This card describes the
> **coverage** measurement, last moved by the bitset arc at CI #1266
> (MC/DC 1795/2012, branches 1592/1800, lines 2671/2769, functions
> 660/663). The bitset arc moved it twice: MCDC-012's gap closure at
> CI #1253 (1774/2004 → 1787/2004, thirteen outcomes driven, denominator
> unchanged) and VERIFY-020 F2's guard widening at CI #1265
> (1787/2004 → 1795/2012, +8 outcomes and +8 hit). The earlier note read:
> last moved by the deque arc at CI #1240
> (dbf31c3). The **WP** pins have since advanced to CI #1247 (43a46b1) via
> the vec F4 ratchet, which changed no coverage surface: `vec_verify.h` is
> a WP driver and is not part of the coverage build. Neither did CI
> #1243–#1245's `lifetime.h` consolidation, whose one function sits inside
> `CANON_LIFETIME_DEBUG` and is not translated under the coverage flag set.
> The two provenances are therefore allowed to differ here; where a figure
> is a proof figure, the master table's #1247 provenance governs.

> Note: this baseline advances from CI #1072 to CI #1089, where the
> second Shape-B cover TU (`vmacros/coverage/result_cover.c`) entered the
> coverage build. The cover TU takes its `CANON_RESULT(int, VErr)`
> instantiation from the WP driver it `#include`s
> (`vmacros/vdrivers/result_verify.h`), so the module's 22 generated
> condition outcomes are attributed to the **driver header** — the file
> containing the `DEFINE_RESULT_FUNCTIONS` expansion site — and the TU's
> own 6 scaffolding outcomes to `result_cover.c`; both paths survive the
> `*/test/*` filter (see MCDC-007, finding 2, including the flagged
> re-audit of option's attribution wording). result's per-module
> attribution check confirmed the Shape-B pattern (result_test.c owns all
> 256 test-measured outcomes; result_impl.h none) before these numbers
> were baselined. All 28 new outcomes are covered — result has no
> MCDC-006-style ceiling (its `require_msg`-only panic surface vanishes
> under `-DCANON_NO_REQUIRE`; MCDC-007 is a clean audit). The aggregate
> moved accordingly: MC/DC 86.2% → 86.4% (1471/1702), branches 86.7%
> (1469/1694), lines 95.8% (2323/2426), functions 99.5% (572/575) — the
> cover TU's scaffolding is fully executed, so unlike option_cover there
> is no never-executed helper and the function percentage does not dip.
>
> This baseline advances again from CI #1089 to CI #1106, where three
> `#ifdef CANON_NO_REQUIRE`-gated tests entered `borrow_test.c` to
> exercise the `_get(NULL)` defensive branches — real, documented
> release-mode behavior ("NULL → safe empty") that survives
> `-DCANON_NO_REQUIRE` and is therefore reachable by design in exactly
> the coverage build. borrow.h's file-level MC/DC moved 35/40 → 38/40
> (87.5% → 95.0%), its documented ceiling under MCDC-008 (the two
> remaining outcomes are the one-NULL guard in `borrowed_bytes_eq`,
> type-invariant-unreachable and WP-discharged dead at CI #1110). The
> aggregate moved accordingly: MC/DC 86.4% → 86.6% (1474/1702),
> branches 86.7% → 86.9% (1472/1694); lines and functions unchanged.
> A per-line MC/DC debug step for borrow.h entered the coverage job in
> the same change as the measurement stream's regression detector.
>
> This baseline advances again from CI #1106 to CI #1122 (197ef8e),
> capturing diag.h's render gap-closure arc (CI #1118–#1120) and the
> per-line diag.h debug step that entered the coverage job alongside
> the `frama-c-diag` WP job at #1122. diag.h's file-level MC/DC moved
> 73.91% (34/46) → 97.67% (84/86): the denominator grew 46 → 86
> because `diag_render` and `diag_render_frame` were entirely uncalled
> before the pass — uncalled `static inline` functions are invisible
> to gcov, so the render pair had been silently excluded rather than
> counted as missed. The gap-closure pass surfaced two
> pre-verification defects on the newly exercised path (a
> contract-violating NULL guard permitting a `snprintf(NULL, >0, …)`
> UB call, and a `-Werror=format-truncation` break on the documented
> truncation path), both fixed before the ceiling was pinned at
> CI #1120 (93fa22c). The two remaining outcomes are diag.h's
> documented ceiling under MCDC-009 — one invariant-dead (the
> diag_push overflow clamp, later WP-discharged via the named
> `dead_by_invariant_clamp` assertion) and one libc-environmental
> (diag_render's `n < 0` encoding-error skip, permanently open by
> design). The aggregate moved accordingly: MC/DC 86.6% → 87.5%
> (1524/1742), branches 86.9% → 87.7% (1520/1734), lines 95.8% →
> 96.1% (2366/2461), functions 572/575 → 574/577 (the render pair
> entering both function denominator and covered set).
>
> This baseline advances again from CI #1122 to CI #1154 (e663e2c),
> capturing the third Shape-B cover TU
> (`vmacros/coverage/vec_cover.c`, landed at 5bfde5b/CI #1146) and
> vec's driver verification arc through enforcement (VERIFY-018,
> enforced at #1154). Unlike result_cover, vec_cover instantiates
> `DEFINE_VEC(static inline, int)` **directly** rather than including
> its WP driver, so the module's generated condition outcomes are
> attributed to **the cover TU itself** — the third attribution
> variant (see MCDC-010). vec_cover.c measures 155/158 (98.10%) from
> its first run, its documented ceiling: the three open outcomes (two
> guard-redundancy-infeasible `!checked_mul` true legs, WP-corroborated
> by branch-complete constructor proofs, plus one heap-environmental
> `!buf` leg) were written down with dispositions before the first
> measurement and confirmed exactly at block level. vec's Shape-B
> attribution check confirmed the pattern (vec_test.c owns all 640
> test-measured outcomes; vec_impl.h shows the
> functions-but-no-conditions fingerprint). The aggregate moved
> accordingly: MC/DC 87.5% → 88.4% (1679/1900), branches 87.7% →
> 87.8% (1542/1756), lines 96.1% → 96.4% (2515/2610), functions
> 574/577 → 621/624 — vec_cover's 47 scaffolding-and-generated
> functions are all executed, so the function percentage holds at
> 99.5%.

> **2026-07-24 (Commit 9c, post-CI #1187/#1188).** The Commit-9
> rule-17.8 sweep replaced six `if`-clamps with ternary initializers;
> the three of min/max shape — bytes_slice (slice.h L470), str_slice
> (L721), the borrow.h L1059 clamp, and pq_heapify's capacity clamp —
> are gimplified by GCC to branchless `MIN_EXPR` at every optimization
> level and therefore leave both the branch and the condition
> instrumentation surfaces. Net: −8 condition outcomes (1900 → 1892)
> and −8 branches (1756 → 1748), every removed outcome fully covered
> (2/2) before the fold; the aggregate percentage moves 88.4% → 88.3%
> by denominator arithmetic alone. Zero coverage was lost and every
> missed-set is byte-identical (MCDC-002's four, MCDC-008's two,
> priority_queue's fifteen). Mechanism identified by four-snapshot
> local replication with gcov-14 per-line condition JSON diffs;
> methodology hazard recorded in MCDC-001. Lines 2515/2610 →
> 2524/2619 reflect the sweep's net instrumented-line delta.

> **2026-07-30 (Commit 16/16b, CI #1202).** API-001 added nine `_cbytes`
> accessors across arena, pool, bitset, priority_queue and stringbuf, each
> carrying NULL / empty-state guards. Those guards are new conditions and new
> branches: **MC/DC 1671/1892 → 1692/1922** and **branches 1534/1748 →
> 1557/1778**, both deltas (+30 total, +21 and +23 hit) fully attributable to
> the five changed files — no untouched file moved, which was the check that
> the coverage-run exclusion of the two `test/integration/` compile-time
> guards had taken effect. Per-file: arena 58/64 → 59/66, pool 62/68 → 68/78,
> bitset 106/122 → 109/126, priority_queue 57/72 → 62/78, stringbuf 95/128 →
> 101/136. The aggregate percentage falls 88.3% → 88.0% because the new
> guards' unreachable halves enter the denominator; see the MCDC-003 and
> MCDC-004 notes of the same date for which outcomes and why.
>
> The **line** figures (2524/2619 → 2566/2665) are NOT solely from this
> commit: this table was last measured at Commit 9c (2026-07-25) and has
> since accumulated the instrumented-line effects of Commits 10–15 as well —
> compare.h's declarator splits (+12), log.h's removed `canon_bool_` wrappers
> (−10), str_split's loop restructure (+4) and others. The MC/DC and branch
> columns are unaffected by those commits, which is why they reconcile
> exactly to this commit while the line column does not.

### Results

| Metric     | Percentage | Covered    | Total      |
|------------|------------|------------|------------|
| Lines      | 99.3%      | 3998       | 4028       |
| Functions  | 99.7%      | 1032       | 1035       |
| Branches   | 97.5%      | 2303       | 2363       |
| MC/DC      | 97.6%      | 2814       | 2884       |

> **Brought up to VERIFY-400's change, 2026-12-31.** One row moves, `slice.h`
> 54 / 58 → 72 / 72: the five functions of a read-only view bring 14 outcomes,
> all covered, and the four that were left are covered too. They wanted a view of
> nothing, which a program may well cut, and which no test had cut (MCDC-002,
> retired). Measured with the job's steps; its next run confirms it.

> **Brought up to VERIFY-399's change, 2026-12-31.** One row moves, `checked.h`
> 96 / 96 → 92 / 92: the portable code of `isize`'s three functions asks one
> question for each case of signs, and has fewer conditions than the five
> functions at `i64` bring. Measured with the job's steps; its next run confirms
> it.

> **Brought up to VERIFY-386's change, 2026-12-30.** One row moves: `region.h`
> 21 / 22 → 23 / 24. Its test calls `lifetime_assert_valid`, with a static
> borrow and with a live one; until now only `borrow.h`'s checks did, with
> `CANON_LIFETIME_DEBUG`, which this build has not.

> **Brought up to VERIFY-385's change, 2026-12-29.** What an audit of the
> library found, repaired. Measured with the job's steps, eight rows move:
> `file.h` 51 / 54 → 42 / 44, which asks a file for no size any more;
> `str.h` 44 / 44 → 49 / 50 and `str_join.h` 45 / 46 → 43 / 46, whose
> allocations refuse a length that passes `usize`, at 64 bits none that a
> text can have; `pool.h` 68 / 78 → 66 / 76, whose reset allocates no more;
> `dynstring.h` 120 / 120 → 124 / 124, `dynvec_cover.c` 118 / 118 →
> 120 / 120 and `typed_cover.c` 72 / 72 → 74 / 74; and `contract.h` 1 / 4 →
> 2 / 4, since a test calls an Option's `expect` on None. The card above
> names this change; its next run confirms them.

> **Brought up to VERIFY-374's change, 2026-12-26.** Two cover TUs more, for
> `algo/`'s macro-body conditions: `fold_cover.c` 14 / 14 (MCDC-023) and
> `algo_typed_cover.c` 56 / 56 (MCDC-022). No other row moves. Measured with
> the job's steps.

> **Brought up to VERIFY-372's change, 2026-12-26.** Tests for what
> `util/` does when memory or a stream fails. Measured with the job's
> steps, four rows move, by tests alone: `log.h` 15 / 20 → 20 / 20,
> `intern.h` 21 / 24 → 24 / 24, `str.h` 41 / 44 → 44 / 44 and `str_join.h`
> 44 / 46 → 45 / 46. The six outcomes `util/` still misses are explained
> below. Twelve lines more are counted since VERIFY-370, which names an
> element's address before its callback is called. The card above names this
> change; its next run confirms them.

> **Brought up to VERIFY-356's change, 2026-12-25.** At its load limit
> `hashmap_insert` looks the key up, and gives one the map has its new
> value. Measured with the job's steps, one row moves, `hashmap_impl.h`
> 90 / 92 → 94 / 96: the key found and not found, and the two outcomes of
> its Option's `unwrap_or`, which a test calls now. Four lines and four
> branches more, and one function, all covered; the two misses are the
> same. The card above names this change; its next run confirms them.

> **Brought up to VERIFY-339's change, 2026-12-24.** `algo/` read against
> its comments, and what did not hold changed. Measured with the job's
> steps, three rows move, each covered whole as before: `filter_impl.h` 10 /
> 10 → 12 / 12, `reverse_impl.h` 10 / 10 → 12 / 12 and `sort_impl.h` 38 / 38
> → 40 / 40. Eight lines and six branches more, all covered. The card above
> names this change; its next run confirms them.

> **Brought up to VERIFY-330's change, 2026-12-23.** VERIFY-330 gives
> `algo/` its functions of v2.0.0 (API-004) and their tests. Measured with
> the job's steps, no row of the MC/DC table moves: the job builds with the
> contracts off, and what `algo/`'s functions decide beside them is what
> they decided. Five lines more, all covered, and `Option<usize>`'s functions
> counted at three headers more, one of them called nowhere at
> `search_decl.h`.

> **Brought up to VERIFY-329's change, 2026-12-23.** VERIFY-329 gives
> `util/` its functions of v2.0.0 (API-003) and their tests. Measured with
> the job's steps, six rows move: `file.h` 45 / 54 → 51 / 54, whose failed
> `rename`, and the `errno` it leaves, are tested now, `parse.h` 44 / 50 →
> 64 / 64, `intern.h` 23 / 26 → 21 / 24, `str_join.h` 50 / 54 → 44 / 46,
> `str_split.h` 49 / 52 → 46 / 48, and `str_view.h` 36 / 36 → 22 / 22. The
> other rows are as they were. The card above names this change; its next
> run confirms them.

> **Brought up to VERIFY-328's change, 2026-12-22.** VERIFY-328 fixes
> defects in `util/` and adds their tests. Measured with the job's steps,
> three rows move: `file.h` 23 / 48 → 45 / 54, whose stream reader no test
> had reached, `intern.h` 18 / 22 → 23 / 26, and `str.h` 43 / 46 → 41 / 44,
> `str_alloc_sub`'s decision, both outcomes covered, being now one GCC
> computes as a minimum, without a branch; and `stopwatch.h` gains a
> function of three lines, covered. The other rows are as they were. The
> card above names this change; its next run confirms them.

> **Brought up to VERIFY-317's change, 2026-12-21.** At ff91de2a, 3 ·
> Static analysis #182's coverage job read lines 3221 / 3295, functions
> 790 / 794, branches 2025 / 2159 and MC/DC 2280 / 2426, this table's
> figures at VERIFY-311. VERIFY-317 adds `util/crc.h` and its test;
> measured with the job's steps, one row more, `crc.h` with every one of
> its 99 lines, 31 functions, 30 branches and 30 MC/DC condition
> outcomes covered, the other rows as they were. The card above names
> this change; its next run confirms them.

> **Brought up to VERIFY-311's change, 2026-12-20.** At a767de2f, 3 ·
> Static analysis #179's coverage job read lines 2996 / 3070, functions
> 760 / 764, branches 1835 / 1969 and MC/DC 2090 / 2236, the line column
> one more than this table had, and the job's steps run here on that tree
> give the same. VERIFY-311 adds `saturating.h` and its test; measured
> with the job's steps, one row more, `saturating.h` with every one of
> its 225 lines, 30 functions, 190 branches and 190 MC/DC condition
> outcomes covered, the other rows as they were. The card above names this
> change; its next run confirms them.

> **Brought up to VERIFY-175's change, 2026-12-03.** At df04e9e, #152's
> coverage job read MCDC-021's figures, as it predicted: lines 2996 / 3070,
> functions 760 / 764, branches 1836 / 1971 and MC/DC 2091 / 2238.
> VERIFY-175 removes `hashmap_insert`'s `is_new_key`, never false, and
> with it a line, its declaration, and a decision, its test, whose false
> outcome no test could take. Measured with the job's steps, one row
> moves, `hashmap_impl.h` 91 / 94 → 90 / 92: lines −1, branches −2 and
> MC/DC −2 in total, one outcome covered and one not, the functions as
> they were. The card above names #152 and this change; its next run
> confirms them.

> **Brought up to MCDC-021's change, 2026-12-03.** The table read
> VERIFY-062's figures until now. At def4fa5, #151's coverage job read
> lines 2986 / 3070, functions 760 / 764, branches 1816 / 1971 and MC/DC
> 2071 / 2238, and the job's steps run here on its tree give the same.
> MCDC-021's tests, measured with those steps, move two rows,
> `hashmap_impl.h` 72 / 94 → 91 / 94 and `hashmap_fmt.h` 17 / 18 → 18 / 18:
> lines +10, branches +20 and MC/DC +20, the functions as they were. The
> card above names #151 and this change; its next run confirms them.

> **Brought up to 366832e, ba39dea and 12ee338 (VERIFY-062), 2026-11-08.**
> The coverage job's logs read the same at all three: lines 2933 / 3014,
> functions 753 / 756, branches 1777 / 1932 and MC/DC 2032 / 2200.
> `vec_init`'s new test of the capacity adds two outcomes, both taken by
> `vec_cover.c`'s calls with a buffer and with NULL: `vec_cover.c` 157 /
> 160, from 155 / 158. The new test in `vec_test.c` is under test/, which
> the job does not count.

> **Brought up to afabc7d and db4509d (VERIFY-059), 2026-11-05.** The
> coverage job's logs read the same at both: lines 2933 / 3014, functions
> 753 / 756, branches 1777 / 1932 and MC/DC 2030 / 2198. The push changed
> the code of ptr.h's two bounds checks, which keep as many conditions as
> before, and added a test of the cases the old code got wrong: one line
> more, covered; ptr.h's MC/DC 42 / 42 as before.

> **Re-read at a32639e and 6102084 (VERIFY-058), 2026-11-04.** The
> coverage job's logs read the same at both: lines 2932 / 3013, functions
> 753 / 756, branches 1777 / 1932 and MC/DC 2030 / 2198. The push changed
> ptr.h's contracts and documentation only, no code and no test.

> **Brought up to 2bad3cd (VERIFY-056), 2026-11-03.** MC/DC is CI's,
> 2030 / 2198, from the coverage job's annotation; lines, functions and
> branches from the job's steps run here on the same tree, whose MC/DC
> matches CI's. The row that moved is `hashmap_impl.h`, 65 / 92 → 72 / 94:
> the fix's guard adds two outcomes, its false one dead, and the new test
> at capacities 1 and 2 covers the shift's loop exit and its end-of-run
> test, `insert`'s key test and its swap test. Lines +9, functions +1 and
> branches +6 covered.

> **Brought up to 978e4de (VERIFY-055), 2026-11-03.** MC/DC is CI's,
> 2023 / 2196, from the coverage job's annotation; lines, functions and
> branches from the job's log at f855a66 (the step "Print branch coverage
> summary", read by the maintainer): 2923 / 3013, 752 / 755 and
> 1771 / 1930. The job's steps run on 978e4de's tree in this session gave
> the same three figures, and the same MC/DC. The one row that moved is `hashmap_impl.h`, 63 / 90 → 65 / 92: the
> typed loop that empties the slots, both outcomes covered. Lines +6,
> functions +2 and branches +2, all covered; the new helper is their likely
> source, not traced line by line.

> **Brought up to 5f0387d (VERIFY-054), 2026-11-02.** MC/DC is CI's,
> 2021 / 2194, from the coverage job's annotation; lines, functions and
> branches from the job's steps run on the same tree. The rows that moved:
> `hashmap_impl.h` 61 / 88 → 63 / 90 (the alignment test), and two new rows,
> `hashmap_range.h` 16 / 16 and `hashmap_fmt.h` 17 / 18 (the one miss,
> `capacity > 0` false, unreachable after a successful init). No test
> included either header before VERIFY-054.

> **Brought up to fd9664f (VERIFY-053), 2026-11-02.** MC/DC is CI's, from
> the coverage job's annotation: 1986 / 2158. Lines, functions and
> branches were measured by running the job's steps on the same tree, as in
> the note below. The one row that moved is `data/convenience/dynstring.h`,
> 84 / 110 → 91 / 120: the growth paths VERIFY-053 added, with three new
> misses that cannot be reached (the growth arithmetic's wrap, both
> conditions, and an allocation failure).

> **Brought up to 23bad5e (VERIFY-052 run 1), 2026-11-01.** The MC/DC row
> is CI's, read from the coverage job's annotation: 1979 / 2148, with
> `array_cover.c` 42/46 (MCDC-020) and `stack_cover.c` 5/6 (MCDC-019).
> The lines, functions and branches rows were measured in this session by
> running the coverage job's own steps (gcov-14 and lcov on Ubuntu 24.04,
> the job's flags) on 23bad5e's tree. That reproduction gives CI's MC/DC
> exactly, at the baseline (1937 / 2102) and here, and its percentages
> equal the History rows' since VERIFY-041 (97.0%, 99.6%, 91.7%); its counts
> were not compared with a CI log. Since CI #1375's transcription below the
> table has gained vec_range.h (MCDC-017), vec_fmt.h (MCDC-018), stack.h
> (MCDC-019) and array.h (MCDC-020), each through a cover TU.

> **Transcribed from CI #1375's coverage job (run 2026-10-21), 2026-10-21.**
> All four rows are that run's own figures, read from its log by the
> maintainer. Deltas from the CI #1373 transcription below: branches
> 1662/1814 → 1666/1818 and MC/DC 1866/2026 → 1870/2030, `data/bitset.h`'s
> new decision at `bitset_assign` (VERIFY-040 round 2); lines and functions
> unchanged.
>
> **Transcribed from CI #1373's coverage job (run 2026-10-19), 2026-10-20.**
> All four rows are that run's own figures, read from its log by the
> maintainer; they equal CI #1368's. Deltas from the CI #1290 transcription
> below: lines 2693/2785 → 2727/2814, functions 665/668 → 672/675, branches
> 1612/1806 → 1662/1814, MC/DC 1815/2018 → 1866/2026. The files that moved are
> range.h (MCDC-015), stringbuf.h (MCDC-016) and, in MC/DC and branches,
> slice.h (VERIFY-039 G17), as the notes above record.
>
> **Transcribed from CI #1290's coverage job, 2026-09-07.** All four rows are
> that run's own figures, unchanged since CI #1280 (the pq coverage arc); the
> intervening runs changed only proof state. Deltas from the CI #1240
> measurement, for the record: lines 2669/2768 → 2693/2785 (+24), functions
> 655/658 → 665/668 (+10), branches 1571/1792 → 1612/1806 (+41), MC/DC
> 1774/2004 → 1815/2018 (+41). The MC/DC path between them: 1795/2012 at
> #1266 (bitset, MCDC-012), 1796/2014 at #1275 (lifetime.h, MCDC-013, the
> denominator growing by a platform-dead outcome), 1816/2018 then 1815/2018 at
> #1280 (priority_queue, MCDC-014). Lines, functions and branches were not
> tracked run-by-run over that span; only the endpoints are recorded.
>
> The previous entry in this table read, transcribed from CI #1240 on
> 2026-08-21: lines 2669/2768, functions 655/658, branches 1571/1792, MC/DC
> 1774/2004 — and before that, from CI #1202: lines 2566/2665, functions
> 621/624, branches 1557/1778, MC/DC 1692/1922.
> **Every delta is fully covered on both sides** — the only measured surface
> added between the two runs is `vmacros/coverage/deque_cover.c`, which reaches
> 100% with zero justification rows, and no pre-existing file moved. The MC/DC
> row was derived ahead of the transcription (1692 + 82 / 1922 + 82, a clean
> cover TU adding equally to numerator and denominator) and confirmed exactly;
> the other three were not derivable that way and are transcribed.

arena.h's MC/DC contribution at 89.4% (59/66 post-API-001; 90.6% (58/64)
when this was written) is the achievable
ceiling under the documented MCDC-003 unreachability — see the
"Headers at their documented MC/DC ceiling" prose below. The
contribution increased from 57/64 (89.1%) to 58/64 (90.6%) at the
arena.h baseline because CI #962 closed the previously-missing
`arena_try_alloc_aligned` line 510 outcome (the compound-return
`out != NULL && p != NULL` false branch) by adding
`test_try_alloc_aligned_failure` to `test/core/arena_test.c`,
mirroring the non-aligned `arena_try_alloc` test that already
covered line 485. The 6 remaining missed outcomes
on arena.h are documented in MCDC-003: 4 overflow-guard subconditions
that are structurally unreachable under `arena_invariant +
CANON_ARENA_MAX_SIZE = CANON_GB`, plus 2 release-build macro no-op
artifacts on `arena_debug_update_` calls (the same gcov-14
instrumentation behavior documented in MCDC-001's `contract.h 0/2`
pattern).

memory.h's MC/DC contribution rose from 82.0% (105/128) at the
pre-Phase-1 baseline to 88.3% (113/128) at the Phase-1+ACSL baseline.
The 8-outcome improvement comes from the `mem_alloc_array_checked`
refactor — extracting the previously-inlined arithmetic into a
verified primitive function exposes the overflow-detection branches
(via `checked_mul`) directly to the test suite, where 3 dedicated
overflow tests in `test_mem_alloc_array_*` exercise the
fallback-and-error paths that were previously dead-coded inside the
macro expansion. The 15 remaining missed outcomes are defensive
`require_msg` checks under `-DCANON_NO_REQUIRE`, the same coverage
methodology pattern documented in MCDC-001.

pool.h's MC/DC contribution reached 62/68 (91.2%) at its baseline (68/78 =
87.2% post-API-001, see the 2026-07-30 note above), the
achievable ceiling under MCDC-004. The four wave-1 gap-closure tests
(b2644ba / CI #972) moved pool.h from 55/68 to 61/68, and
`test_init_arena_alloc_fails_after_guard` (98de378 / CI #974) closed the
line-309 reachable gap to reach 62/68 — the gcov dump confirms line 309 at
2/2 condition outcomes. The 6 remaining missed outcomes on pool.h are the
`!pool->arena` defensive subconditions documented in MCDC-004, unreachable
under `pool_invariant`.

option_cover.c's MC/DC contribution is 96.7% (29/30) at this baseline, the
achievable ceiling under MCDC-006 and the first Shape-B (macro-templated)
module to enter the per-file table. option's combinator conditions live in
`IMPL_OPTION_*` macro bodies; measured through `option_test.c` they are
attributed to a `/test/` path and filtered out, so
`vmacros/coverage/option_cover.c` re-instantiates `CANON_OPTION(int)` outside
`test/` to give them a surviving home (see `docs/vmacros.md`). Of
option_cover.c's 30 condition outcomes, 26 are the generated `option_int_*`
combinator conditions and 4 are the cover driver's own scaffolding
(`half_if_even`'s even-check and `observe_opt`'s `get`-result branch, both
covered); the single miss is the FALSE side of `option_int_expect`'s
`has_value` guard — the panic-on-absent contract-violation branch, not
exercised under `-DCANON_NO_REQUIRE` and cross-confirmed unreachable by WP
(VERIFY-014). Adding the cover TU to the coverage build also brings its
scaffolding functions and lines into the project denominators: function
coverage moves to 99.5% (546/549) — the one new uncovered function is the
`is_positive` helper, reachable only via the `filter` F&&_ short-circuit so
its body never runs — and the project MC/DC aggregate to 86.2% (1443/1674).

The result module's MC/DC contribution is 100% (28/28) at this
baseline — the first Shape-B module with a **clean audit** (MCDC-007;
no unreachable outcome exists, because result's `require_msg`-only
panic surface vanishes under `-DCANON_NO_REQUIRE`, unlike option's
handler-invoking `expect`). The 28 outcomes split across two surviving
files: 22 generated `result_int_VErr_*` conditions attributed to
`vmacros/vdrivers/result_verify.h` (the driver header containing the
`DEFINE_RESULT_FUNCTIONS` expansion site the cover TU includes) and 6
cover-driver scaffolding conditions in
`vmacros/coverage/result_cover.c` (`checked_double`'s threshold and
`observe_res`'s two `get_*`-result branches), all covered. result's
per-module attribution check re-confirmed the Shape-B pattern before
baselining: `result_test.c` owns all 256 of the module's test-measured
outcomes, `result_impl.h` none. Unlike option_cover, result_cover adds
no never-executed function to the denominator, so the function
percentage holds.

vec_cover.c's MC/DC contribution is 98.1% (155/158) at this baseline,
the achievable ceiling under MCDC-010 and the third Shape-B module in
the per-file table. vec's conditions live in `IMPL_VEC_*` macro
bodies; measured through `vec_test.c` they are attributed to a
`/test/` path and filtered out, so `vmacros/coverage/vec_cover.c`
re-instantiates `DEFINE_VEC(static inline, int)` outside `test/` —
directly, rather than by including the WP driver, so the generated
conditions attribute to the cover TU itself (the third attribution
variant; see MCDC-010). Of vec_cover.c's 158 condition outcomes, 152
are generated (140 `DEFINE_VEC` conditions + 12 `DEFINE_VEC_SLICE`
facade-view conditions — as_slice/as_slice_full/as_bytes, measured
here rather than lost to the test filter) and 6 are cover-driver
scaffolding (three fill-to-capacity/iterate `while` loops), all
scaffolding covered. The three misses are U1/U2 (the `!checked_mul`
true outcomes in alloc/arena_alloc — guard-redundancy-infeasible,
WP-corroborated by branch-complete constructor proofs, VERIFY-018)
and U3 (heap `!buf` — environmental; the arena analogue IS covered
via deterministic exhaustion, demonstrating the exclusion is
heap-specific). All three were predicted with dispositions before
the first run. vec_cover adds no never-executed function, so the
function percentage holds.

borrow.h's MC/DC contribution reached 38/40 (95.0%) at this baseline,
its achievable ceiling under MCDC-008. The three-outcome improvement
from 35/40 comes from the `CANON_NO_REQUIRE`-gated `_get(NULL)` tests
(post-Commit-9 surface: 36/38 = 94.7%, the covered clamp condition
having left instrumentation — see the 2026-07-24 note above; the
missed pair is unchanged)
(the defensive branches are the shipped release-mode contract and are
reachable only where `require_msg` compiles away — exactly the
coverage build, keeping the measured set aligned with the `null_b`
behaviors the ACSL contracts verify). The 2 remaining missed outcomes
are the NULL-true sides of the one-NULL guard in `borrowed_bytes_eq`
(line 758 at this baseline), unreachable under `cbytes_invariant` and
formally discharged dead by the named WP assertion `dead_by_invariant`
at CI #1110 — the first closure carried as a single named proof goal
(MCDC-008, VERIFY-016).

diag.h's MC/DC contribution reached 84/86 (97.67%) at this baseline,
its achievable ceiling under MCDC-009. The 50-outcome improvement from
34/46 (73.91%) comes from the render gap-closure pass (CI #1118–#1120):
`diag_render` and `diag_render_frame` were entirely uncalled before it
and therefore invisible to gcov, so the denominator grew 46 → 86 as
the pair entered measurement, and the pass surfaced (and fixed) two
pre-verification defects on the newly exercised path. The 2 remaining
missed outcomes have **distinct dispositions** — a first for the
ceiling family: the true side of diag_push's overflow clamp
(invariant-dead under `diag_invariant`, later formally discharged by
the named WP assertion `dead_by_invariant_clamp` at CI #1132) and the
true side of diag_render's `n < 0` encoding-error skip
(libc-environmental: unreachable because these formats with valid
arguments cannot provoke a snprintf encoding error on a hosted libc —
permanently open by design, with no WP goal to retire it, sharing its
assumption with VERIFY-017's trusted snprintf axiom). The sibling
encoding-error ternary in `diag_render_frame` is gimplified as value
selection and emits no condition row — confirmed absent from the
denominator, matching prediction (MCDC-009).


### Methodology changes since baseline

**CANON_CHECKED_FORCE_FALLBACK** (added 2026-04-14): Forces the portable
fallback path in checked.h instead of compiler builtins.

**CANON_BITS_FORCE_FALLBACK** (added 2026-04-17): Same rationale for
bits.h — forces the portable fallback paths for popcount, clz, ctz,
and bswap instead of compiler builtins.

**CANON_NO_REQUIRE** (added 2026-04-14): Compiles `require_msg()` to
`((void)0)`, removing NULL-check branches that ACSL `requires \valid(result)`
has already proved unreachable under Frama-C. contract_test is excluded
from the coverage build for the same reason.

**Shape-B cover TUs** (added 2026-06-27; second TU 2026-07-03, the last four
2026-12-29): The coverage build compiles the macro modules' cover translation
units under `vmacros/coverage/` (`option_cover.c`, `result_cover.c`) so the
macro-generated condition outcomes — otherwise attributed to `/test/`
paths and filtered out — are measured against surviving non-test files.
When the cover TU takes its instantiation from the driver `#include`
(result's form), gcov attributes the generated conditions to the
**driver header** (`vmacros/vdrivers/<module>_verify.h`) and only the
scaffolding to the `.c`; both survive the filter (MCDC-007, finding 2).
The cover TUs are compiled with the same `-DCANON_NO_REQUIRE -DNDEBUG`
as the WP run so the measured condition set equals the proof's goal set, but
`callsite_cover.c`, without `NDEBUG`, for the log macros have their condition
in a debug build alone; and `typed_cover.c` defines `CANON_LIFETIME_DEBUG` too.
See `docs/vmacros.md`, MCDC-006, and MCDC-007.

### Notes on per-test column attribution

Headers in this table report MC/DC measured at their own source-line
attribution after gcov merges across translation units. When a header
is included transitively — `checked.h` reaches every test that
includes `ptr.h`, `memory.h`, or `slice.h` — gcov attributes
inlined-expanded conditions to each call site in the including TU.
This produces a "50% of N" pattern visible in many per-test columns
of the raw gcov output: at each inlined call site, the success
branch is reachable from typical test inputs but the
overflow/underflow branches require pathological inputs (arrays of
2^62 elements, capacity calculations near `USIZE_MAX`) that unit
tests don't construct.

A notable instance: `priority_queue_test` reports 33.93% of 56 for
`core/primitives/checked.h`. checked.h itself has 96 condition
outcomes total (visible in `checked_test`'s column as 100% of 96).
priority_queue.h's transitive include graph pulls in a subset of
checked.h's functions, contributing 56 of those condition outcomes
to pq_test's TU; pq_test inputs reach 19 of them (the success
branches at the inlined call sites), leaving 37 uncovered (the
overflow/underflow/zero-input branches that require pathological
inputs unit tests don't construct). The aggregate measurement at
the top of the table correctly merges across TUs (checked.h itself
is at 100% via `checked_test`); per-call-site uncovered branches at
transitive call sites are call-site-unreachable defensive code,
analogous to MCDC-002's disposition for slice.h's `!ptr` branches
at the per-function level.

The aggregate MC/DC figures in the "Results" table reflect the
post-merge coverage and are the authoritative numbers. Per-test
column figures in the raw gcov output reflect what each test
reaches in isolation, including transitive inlined-expanded
conditions, and should not be read as per-header coverage gaps.

### MC/DC by file

Every file that has a condition the coverage build compiles, as
`tools/coverage/pins.txt` holds them (VERIFY-382): 57 files, 35 of them with
every outcome covered. A macro's conditions are in the file that uses it, a
cover TU of `vmacros/coverage/` or, for result, its driver.

| file | covered | outcomes | missed |
|------|--------:|---------:|-------:|
| `core/primitives/contract.h` | 2 | 4 | 2 |
| `core/primitives/lifetime.h` | 1 | 2 | 1 |
| `vmacros/coverage/stack_cover.c` | 5 | 6 | 1 |
| `core/pool.h` | 66 | 76 | 10 |
| `core/memory.h` | 111 | 126 | 15 |
| `core/arena.h` | 59 | 66 | 7 |
| `vmacros/coverage/vec_range_cover.c` | 38 | 42 | 4 |
| `vmacros/coverage/array_cover.c` | 43 | 46 | 3 |
| `util/str/str_join.h` | 43 | 46 | 3 |
| `semantics/borrow.h` | 36 | 38 | 2 |
| `util/file.h` | 42 | 44 | 2 |
| `core/region.h` | 23 | 24 | 1 |
| `util/str/str_split.h` | 46 | 48 | 2 |
| `vmacros/coverage/option_cover.c` | 29 | 30 | 1 |
| `data/bitset.h` | 134 | 138 | 4 |
| `semantics/diag.h` | 86 | 88 | 2 |
| `util/str/str.h` | 49 | 50 | 1 |
| `data/hashmap/hashmap_impl.h` | 94 | 96 | 2 |
| `vmacros/coverage/vec_cover.c` | 157 | 160 | 3 |
| `data/range.h` | 61 | 62 | 1 |
| `data/stringbuf.h` | 136 | 138 | 2 |
| `data/priority_queue.h` | 81 | 82 | 1 |

Covered whole: `algo/any_all/any_all_impl.h` (8), `algo/filter/filter_impl.h`
(12), `algo/find/find_impl.h` (10), `algo/map/map_impl.h` (4),
`algo/reverse/reverse_impl.h` (12), `algo/search/search_impl.h` (20),
`algo/sort/sort_impl.h` (40), `algo/unique/unique_impl.h` (8),
`core/primitives/bits.h` (52), `core/primitives/checked.h` (92),
`core/primitives/compare.h` (8), `core/primitives/ptr.h` (42),
`core/primitives/saturating.h` (190), `core/slice.h` (72),
`data/convenience/dynstring.h` (124),
`data/hashmap/hashmap_fmt.h` (18), `data/hashmap/hashmap_range.h` (16),
`semantics/error.h` (4), `util/crc.h` (30), `util/log/log.h` (20),
`util/parse.h` (64), `util/random.h` (28), `util/stopwatch.h` (2),
`util/str/intern.h` (24), `util/str/str_view.h` (22),
`vmacros/coverage/algo_typed_cover.c` (56), `vmacros/coverage/callsite_cover.c`
(50), `vmacros/coverage/deque_cover.c` (82), `vmacros/coverage/dynvec_cover.c`
(120), `vmacros/coverage/fold_cover.c` (14), `vmacros/coverage/result_cover.c`
(6), `vmacros/coverage/smallvec_cover.c` (100),
`vmacros/coverage/typed_cover.c` (74), `vmacros/coverage/vec_fmt_cover.c` (26),
`vmacros/vdrivers/result_verify.h` (22).

Each miss of the table is argued in the record that the pins name beside it,
and most of them below. Not counted: the checks themselves, `require`'s and
`ensure`'s, which this build compiles out and `contract_test.c` tests; and the
alignment macros', which the compiler decides.

### Notable per-header results

Headers at 100% MC/DC:

`bits.h`, `checked.h`, `saturating.h` (VERIFY-311), `crc.h` (VERIFY-317), `compare.h`, `ptr.h`, `error.h`, `str_view.h`,
`parse.h` (VERIFY-329),
`stopwatch.h` (`time.h` until VERIFY-143), `map_impl.h`, `filter_impl.h`, `find_impl.h`, `reverse_impl.h`,
`search_impl.h`, `any_all_impl.h`, `unique_impl.h`, `sort_impl.h`,
`random.h`, `log.h` and `intern.h` (VERIFY-372), `dynstring.h`
(VERIFY-382), and `slice.h` (VERIFY-400)

The `checked.h` 100% MC/DC result holds at the new 96/96 condition-outcome
denominator (up from 64/64) following the addition of 12 division and
modulo functions. Each new function adds exactly one zero-check branch
plus, for the signed `_isize` variants, an additional `&&` short-circuit
pair for the `ISIZE_MIN / -1` overflow guard. All new conditions are
exercised by the dedicated `checked_div_*_op`, `checked_mod_*_op`,
`checked_div_isize_mcdc`, and `checked_mod_isize_mcdc` test groups in
`test/core/primitives/checked_test.c`. It is 92/92 since VERIFY-399: the five
functions at `i64` bring conditions, all covered, and the portable code of the
three at `isize` has fewer.

Headers at their documented MC/DC ceiling (below 100% by design or
by methodology):


- **file.h: 95.5% (42/44), str_split.h: 95.8% (46/48), str_join.h: 93.5%
  (43/46), str.h: 98.0% (49/50)** (VERIFY-372, VERIFY-385) — eight outcomes
  no call can take on the runner. In `file_read_stream_` two allocations
  cannot fail: each asks for what the same arena was just seen to have, after
  a reset to the same mark. In the two trims of `str_split.h` the loop that
  takes characters off the end never meets the start, for the loop before it
  stopped at one that stays. In `cstr_alloc_concat` and `cstr_alloc_join` a
  sum of lengths cannot pass `usize` where it has 64 bits, for no memory holds
  such texts; at 32 bits `str_join_test.c` takes both of the second's
  (`alloc_join_lengths_that_wrap`). In `cstr_alloc_join` the buffer has the
  size computed for it, so the join into it fits.

- **memory.h: 88.1% (111/126; 88.3%, 113/128, at its baseline)** — the
  ceiling under the
  `-DCANON_NO_REQUIRE` methodology documented in MCDC-001. The 15
  missed outcomes are defensive `require_msg` checks at the entry of
  alignment, allocation, and copy functions; ACSL `requires` clauses
  provide the static guarantee these checks enforce at runtime, so
  the coverage build removes them and the WP proof discharges the
  same precondition obligations statically. memory.h does not add a
  new MCDC-002-style deviation — its bytes_t/cbytes_t variants
  inherit slice.h's `bytes_invariant`, so the analogous `!ptr`
  branches are discharged by the inherited type invariant rather
  than re-introducing public-API-unreachable code.

- **arena.h: 89.4% (59/66 post-API-001; 90.6% (58/64) before)** — the
  ceiling under MCDC-003 plus one un-closed new outcome. The 6
  missed outcomes split into two categories: 4 structurally
  unreachable overflow-guard subconditions in `arena_alloc` (line
  346) and `arena_alloc_aligned` (line 401), and 2 release-build
  macro no-op artifacts on `arena_debug_update_` calls (lines 356
  and 411). The overflow-guard cond 0 (`offset > CANON_USIZE_MAX -
  pad`) is unreachable because `arena_invariant` bounds `capacity`
  by `CANON_ARENA_MAX_SIZE = CANON_GB = 2^30` (from sizes.h) and
  `pad <= 15`; cond 1 (`offset + pad > CANON_USIZE_MAX - size`) is
  mathematically unreachable while cond 2 (the only reachable
  subcondition) is false, regardless of the constant. WP discharges
  arena_invariant preservation across all alloc paths, providing the
  substrate fact that establishes cond 0's unreachability — the
  cross-stream evidence pattern follows MCDC-002. The 2 macro-artifact
  outcomes are gcov-14 instrumentation behavior on no-op
  preprocessor expansion (same pattern as the `contract.h 0/2`
  entry visible in every test row); not real conditions, not closeable
  by tests. The new `test_try_alloc_aligned_failure` test added at
  CI #962 closed the previous 7th outcome — a real test gap on
  `arena_try_alloc_aligned` line 510 — by exercising the compound
  return when `p == NULL` but `out != NULL`. arena.h's MC/DC
  contribution moved from 89.1% (57/64) to 90.6% (58/64) at this
  baseline; the 6 remaining outcomes are the documented ceiling and
  not counted as a coverage regression.

- **pool.h: 86.8% (66/76 since VERIFY-385, whose `pool_reset` allocates no
  more; 87.2% (68/78) post-API-001; 91.2% (62/68) before)** — the
  ceiling under MCDC-004 plus four un-audited new outcomes. The 6
  missed outcomes are all the same shape: the `!pool->arena` middle
  subcondition of the defensive `if (!pool || !pool->arena || ...)`
  early return in `pool_get` (line 435), `pool_get_const` (464),
  `pool_as_bytes` (541), `pool_reserved_bytes` (557), `pool_reset`
  (597), and `pool_reset_secure` (644). Each is unreachable under
  `pool_invariant`, which entails `arena_invariant(pool->arena)` — a
  valid pool always has a valid arena, and no public path constructs a
  pool with `pool != \null && pool->arena == \null`, so the
  `!pool->arena`-true outcome cannot fire. WP discharges these
  branches as unreachable (placing them in its `Unreachable` count,
  not the residual list); gcov measures 62/68 because it instruments
  the source rather than the proof — the two evidence streams
  complement each other, the same cross-stream pattern as MCDC-002 and
  MCDC-003. pool.h's contribution rose from 61/68 (89.7%) at the
  four-test b2644ba baseline to 62/68 (91.2%) at CI #974 (98de378),
  which added `test_init_arena_alloc_fails_after_guard` to close the
  line-309 reachable gap — a genuine test gap (arena_alloc can fail
  after pool_init's coarse `arena_remaining` guard passes, because
  arena_remaining returns raw `capacity - offset` without the
  alignment pad), not an unreachability. The 6 remaining outcomes are
  the documented ceiling and not counted as a coverage regression.

- **region.h: 95.8% (23/24; 95.5% (21/22) before VERIFY-386)** — the ceiling under MCDC-005. The single
  missed outcome is the `!h->fn` FALSE branch of the hook guard in
  `region_end` (line 496), unreachable because `region_register`
  enforces `fn != NULL` and the dispatch loop visits only filled slots,
  so every dispatched hook has a non-NULL `fn`. WP discharges the
  no-NULL-hook property; gcov measures 21/22 because it instruments the
  source rather than the proof — the same cross-stream pattern as
  MCDC-002/003/004. region.h's WP run (VERIFY-011, enforced) carries
  112 residuals, 19 of them on `region_end`'s opaque-hook dispatch
  (the verification boundary documented in OWN-003), distinct from this
  guard branch. The 1 missed outcome is the documented ceiling and not
  counted as a coverage regression.

  **Corrected 2026-10-20 (VERIFY-039 G19 and G20).** No clause states that
  every slot below the count holds a hook, nor the no-NULL-hook property, so
  WP discharges nothing here, and a hook may leave a slot below its own with a
  null `fn`, as one that re-opens its own `Region` does. Calls that each meet
  their contracts reach the guard's false side
  (`tools/probes/verify-039/p_region_arena.c`, its fifth and sixth cases), and
  both stay within the contracts since G20's repair: 21/22 is the tests'
  ceiling, not the API's. region.h's WP run carries 39 residuals since
  642ad8a (37 since VERIFY-385, 4 of them its own), 6 of them its own, and its 23 own goals before it were not all a
  verification boundary: seventeen did not hold for every admitted call,
  fourteen of `region_end`'s 19 and three of category 2's four, as the note on
  region.h's baseline below says.

- **borrow.h: 94.7% (36/38)** — the ceiling under MCDC-008. The 2
  missed outcomes are the NULL-true sides of the one-NULL guard in
  `borrowed_bytes_eq` (`a.bytes.ptr == NULL || b.bytes.ptr == NULL`),
  each requiring a `{NULL, len>0}` cbytes_t — the exact malformed
  value `cbytes_invariant` forbids and `cbytes_from` refuses to
  construct; the guard sits behind three earlier exits (length
  mismatch, zero length, same pointer), so no API path reaches it. WP
  discharges the named in-body assertion `dead_by_invariant` under the
  invariant preconditions (VERIFY-016), the first cross-stream closure
  stated as a single named goal — checked by name in the proof stream
  (frama-c-borrow wrapper) while the coverage stream's per-line debug
  step watches the gcov side; gcov measures 38/40 because it
  instruments the source rather than the proof, the same
  complementary-evidence pattern as MCDC-002 through MCDC-005. The
  three `_get(NULL)` defensive outcomes closed at CI #1106 by
  `CANON_NO_REQUIRE`-gated tests were reachable by design in the
  coverage build (the inverse disposition — a test closure, not a
  deviation; see MCDC-008's description).

- **diag.h: 97.7% (86/88; 84/86 before VERIFY-073, whose shift loop's
  condition is covered both ways)** — the ceiling under MCDC-009, and the
  first ceiling entry whose two outcomes carry **different
  dispositions**. The clamp outcome (diag_push's
  `d->depth >= DIAG_MAX_FRAMES` true side) is the familiar
  invariant-dead shape — unreachable because the overflow branch above
  it already holds depth at `DIAG_MAX_FRAMES - 1` under
  `diag_invariant` — and is WP-discharged via the named in-body
  assertion `dead_by_invariant_clamp` (proved at CI #1132; the second
  named-assert closure after MCDC-008, with detectors in both streams:
  the coverage job's per-line diag.h debug step and the frama-c-diag
  wrapper's proved-set check, enforced as of #1135). The skip outcome
  (diag_render's `n < 0` true side) is **libc-environmental** — a new
  disposition: unreachable because of the stdio implementation's
  behavior, not any diag invariant, so no WP goal can retire it and it
  is a permanent documented residual rather than a deviation that
  later closes. It is the measurement-stream citation of the same
  hosted-libc assumption VERIFY-017's trusted snprintf axiom makes in
  the proof stream. gcov counts both as missed because it instruments the
  source rather than the proof or the platform — the
  complementary-evidence pattern, now spanning three kinds of
  unreachability argument.

- **option_cover.c: 96.7% (29/30)** — the ceiling under MCDC-006, and
  the first Shape-B (macro-templated) module to appear in the per-file
  table. option's combinator conditions live in `IMPL_OPTION_*` macro
  bodies; measured through `option_test.c` they are attributed to a
  `/test/` path and filtered out, so `vmacros/coverage/option_cover.c`
  re-instantiates `CANON_OPTION(int)` outside `test/` to give them a
  surviving home (see `docs/vmacros.md`). The 30 outcomes are 26
  generated `option_int_*` combinator conditions plus 4 cover-driver
  scaffolding conditions (`half_if_even`'s even-check and `observe_opt`'s
  `get`-result branch, both covered); the single miss is the FALSE side
  of `option_int_expect`'s `has_value` guard — the panic-on-absent
  contract-violation branch, not exercised under `-DCANON_NO_REQUIRE`
  and cross-confirmed unreachable by WP, which reports `expect`'s handler
  call as a non-terminating recursive call that "must be unreachable"
  (VERIFY-014). Unlike MCDC-002/003/004/005, the unreachability source
  is the panic handler's non-termination, not a type or construction
  invariant — the same family as the `contract.h 0/2` artifact
  (MCDC-001). The 1 missed outcome is the documented ceiling and not
  counted as a coverage regression.

- **result (via `result_cover`): 100% (28/28)** — the first Shape-B
  module with a clean audit (MCDC-007): no unreachable outcome exists.
  result's panic surface (`unwrap`/`unwrap_err`/`expect`/`get_*` NULL
  guards) is `require_msg`-only and vanishes under
  `-DCANON_NO_REQUIRE`, so there is no analogue of option's
  handler-invoking `expect` branch — the same fact that leaves result's
  WP run with no handler-call goals of its own (VERIFY-015): the two
  evidence streams agree the surface is absent from the
  measured/verified configuration. The 28 outcomes are attributed 22 to
  `vmacros/vdrivers/result_verify.h` (the generated
  `result_int_VErr_*` conditions — the expansion site is the driver
  header the cover TU includes) and 6 to
  `vmacros/coverage/result_cover.c` (scaffolding), all covered. Not a
  ceiling claim: 28/28 is full coverage of the full measured set.

- **vec (via `vec_cover`): 98.1% (157/160 since VERIFY-062, whose two new
  outcomes are covered; 155/158 before)** — the ceiling under
  MCDC-010, the third Shape-B entry, and a new disposition mix: no
  panic branch survives into the measured set (vec's
  `require_msg`/`ensure_msg` surface vanishes under
  `-DCANON_NO_REQUIRE`, like result's), yet the audit is not clean —
  the three open outcomes are infeasibility and environment. U1/U2
  (the `!checked_mul` true outcomes in `vec_int_alloc` /
  `vec_int_arena_alloc`) are dead because the preceding
  `capacity <= CANON_VEC_MAX_CAPACITY / sizeof(int)` guard already
  bounds the multiplication; WP corroborates from the proof side —
  both constructors prove branch-complete in the VERIFY-018 baseline,
  so the justification rows carry formal discharges. U3 (heap `!buf`)
  is environmental: heap OOM is not deterministically forcible from a
  portable cover TU, while the arena sibling's `!buf` TRUE leg **is**
  covered (deterministic 64-byte-arena exhaustion), demonstrating the
  exclusion is heap-specific rather than structural. All three were
  written down with dispositions before the first measurement (CI
  #1146) and confirmed exactly at block level. The 158 outcomes are
  attributed 152 to `vmacros/coverage/vec_cover.c` itself (140
  generated `DEFINE_VEC` conditions + 12 `DEFINE_VEC_SLICE`
  facade-view conditions — vec_cover instantiates the macro directly,
  the third attribution variant) and 6 scaffolding loops, all
  scaffolding covered. gcov measures 155/158 because it instruments
  the source rather than the proof or the heap — the
  complementary-evidence pattern. The known F2 exclusion
  (`slice_init` on an items==NULL vec with `[0,0)`, pedantic UB) is
  deliberately unexercised pending the upstream guard fix; its
  condition legs are covered through other inputs, and the
  denominator is expected to move when the F2 PR lands (a planned
  closure, not a regression). The 3 missed outcomes are the
  documented ceiling and not counted as a coverage regression.

- **bitset.h: 97.1% (134/138)** since VERIFY-040 round 2's early return in
  `bitset_assign`, whose four outcomes are covered; 97.0% (130/134) before
  it — the ceiling under MCDC-012. The 4
  remaining outcomes are the justification rows recorded there; the
  prover-load-bearing `bitset_pad` disjunct (VERIFY-020) means that file
  must not be "simplified" to move this figure.

- **lifetime.h: 50.0% (1/2)** — the ceiling under MCDC-013. The single
  uncovered outcome is the `REGION_ID_STATIC` guard's TRUE leg in the token
  generator, platform-dead on the CI runner, and since OWN-004 past 2^32 calls
  on any. A justification row, not a backlog item; it is what made VERIFY-021
  the first entry to move the aggregate downward.

- **priority_queue.h: 98.8% (81/82)** — the ceiling under MCDC-014. The
  single uncovered outcome is J1, `pq_swap_`'s `a == b` guard, dead by
  construction since PQ-A made the heap helpers internal: no internal caller
  passes equal indices. Reaching it would mean calling an internal symbol
  from a test to move a number. This file reached 82/82 by tests first; the
  rename then made one leg unreachable and the measurement followed the
  code.

- **range.h: 98.4% (61/62)** — the ceiling under MCDC-015. The single
  uncovered outcome is J1, `range_is_empty`'s `step < 0` FALSE leg, i.e.
  `step == 0`, which `range_make` never produces. The suite that reached
  81.7% at baseline passed on source with three wide-range defects (F1, F2a,
  F2b) and a downstream buffer overflow (F5): MC/DC measures outcomes
  reached, not input regions sampled, and both questions had to be asked.

- **vec_fmt.h: 100% (26/26)**, measured from `vmacros/coverage/vec_fmt_cover.c`
  (MCDC-018), as predicted before the TU was written. The tests in
  `test/data/vec_fmt_test.c` are filtered out of the table, like every test
  file; the cover TU stamps the conditions outside `test/`.

- **stack.h: 5/6**, measured from `vmacros/coverage/stack_cover.c`
  (MCDC-019, VERIFY-049). The six outcomes are `peek`'s two decisions and
  `peek_option`'s one; the miss is `peek`'s `!last` true, dead (a
  non-empty stack has a top element). The rest of stack.h is calls to vec.

- **fold.h: 100% (14/14)**, measured from `vmacros/coverage/fold_cover.c`
  (MCDC-023, VERIFY-374; numbered 021 until VERIFY-381, a number the
  hashmap's audit has): the loops and the stops of `ALGO_FOLD_RESULT` and
  of the two typed folds.

- **algo/'s other typed functions: 100% (56/56)**, measured from
  `vmacros/coverage/algo_typed_cover.c` (MCDC-022, VERIFY-374): the seventeen
  that `DEFINE_ALGO_ANY_ALL` to `DEFINE_ALGO_UNIQUE` make, at `int`. The
  generic functions they call are at 100% in their own `*_impl.h` rows.

- **dynstring.h: 100% (124/124; 120/120 before VERIFY-385)**, measured in place from
  `test/data/convenience/dynstring_test.c` (MCDC-024, VERIFY-382; 91/120 before
  it). The 29 were what each function does without memory, with no string or no
  buffer, where vsnprintf fails at either of its passes, where a shrink gives
  another block, and at a capacity whose double passes `usize`. The test gives
  the header its own malloc, realloc and vsnprintf
  (`test/support/memory_failures.h`), so that each happens when it says.

- **dynvec.h: 100% (120/120)** and **smallvec.h: 100% (100/100)**, measured
  from `vmacros/coverage/dynvec_cover.c` and `smallvec_cover.c` (MCDC-025,
  MCDC-026, VERIFY-382): macro bodies, which had no row before. Their tests
  reach most of them; the cover TUs reach each, the failed allocations and the
  wrong counts with it, and check what each call answers.

- **The other macros that make functions at a type: 100% (74/74)**, measured
  from `vmacros/coverage/typed_cover.c` (MCDC-027, VERIFY-382): `DEFINE_SLICE`,
  `DEFINE_BORROWED_SLICE`, `DEFINE_OWNED`, `DEFINE_BORROWED` and
  `DEFINE_PRIORITY_QUEUE`.

- **The macros that expand where they are used: 100% (50/50)**, measured from
  `vmacros/coverage/callsite_cover.c` (MCDC-028, VERIFY-382): the loops over an
  array, a bitset, a range and a hashmap, `DEFER`, the propagation macros of
  Option, Result and Diag, `arena_alloc_array`, `checked_min`, `CANON_DROP_IF`,
  `ALGO_SORT_TYPED` and the checked log macros among them.

- **array.h: 93.5% (43/46)** since VERIFY-087 (the coverage job's
  annotation at 778a730), measured from `vmacros/coverage/array_cover.c`
  (MCDC-020, VERIFY-052). The three misses are `checked_mul`'s failure at
  `size_bytes`, `as_bytes` and `as_cbytes`, dead: the product is the size
  of an object that exists. Until then 91.3% (42/46), as measured locally
  before the TU was pushed: the fourth miss was `checked_mul`'s failure
  at `from_ptr`, which now copies element by element, without it; the
  loop's condition is covered both ways.

- **vec_range.h: 90.5% (38/42)**, measured from
  `vmacros/coverage/vec_range_cover.c` (MCDC-017): `DEFINE_VEC_RANGE` at
  `int` and at `u64`, outside `test/`. Before it, the header had no row: its
  conditions were stamped to `test/data/vec_test.c`, which the coverage job's
  filter removes. The four uncovered outcomes are each dead at a type, in the
  representability check `A || (B && C)`: C true and B true at `int`, and A
  true and C false at `u64`.

- **stringbuf.h: 98.55% (136/138)** — the ceiling under MCDC-016. The two
  uncovered outcomes are J1/J2, both TRUE sides of `_va`'s
  `(written < 0) || ((usize)written != needed)`: a second conversion with
  the same arguments as a successful first one, sized exactly `needed + 1`
  since G2. At baseline the suite reached 74.3% on source with four
  demonstrated defects (G1, G2, G3, G5), and four functions were outside
  the denominator because `stringbuf_test` never called them. The
  coverage job's eighteenth per-line step prints the file on every run.

- **hashmap_impl.h: 97.9% (94/96)** — the ceiling, measured in place from
  `hashmap_test`: 91/94 under MCDC-021 (72/94 before it), 90/92 since
  VERIFY-175, 94/96 since VERIFY-356, whose `insert` looks a key up at the
  load limit. The tests had never made
  two keys meet: a multiplicative hash gave each of their keys a home slot
  of its own, so no probe went past another key, no insert took a slot
  from one, and no lookup stopped early. MCDC-021's tests choose keys by
  their home slot, give two keys one hash, fill a map of capacity 2 and
  look in it for a missing key, and drive the guards that reject a size
  or a map the domain excludes. The two misses are dead: `insert`'s
  probe running out, since an empty slot exists whenever it probes; and
  `remove`'s `len > 0` false, since through the API a key found means
  `len` is at least 1 (VERIFY-056). A third, `insert`'s `is_new_key`
  false, a variable never assigned false, went with the variable
  (VERIFY-175). `hashmap_fmt.h` is at 18/18 with them.

Headers absent from the MC/DC table:

`core/primitives/types.h`, `core/primitives/sizes.h`,
`core/primitives/lifetime.h`, `core/scope.h`, and `core/ownership.h`
do not appear in the per-header MC/DC table because they have no
measurable condition outcomes under the coverage build. Their content
is exclusively typedefs, constants, and macros that expand at call
sites — no `static inline` functions with their own branches for gcov
to attribute. **Updated 2026-08-21:** `lifetime.h` is now an exception
in letter but not in effect — since CI #1243–#1245 it carries one
`static inline` function, `canon_lifetime_next_id_`, consolidated from
eleven private copies. It sits inside `CANON_LIFETIME_DEBUG`, which is
off in the coverage build, so it is not translated and emits no
instrumented lines, branches or conditions; its absence from the table
is unchanged, but the reason is now exclusion by configuration rather
than absence of code. (Since MCDC-013 it is in the table, at 1 of 2: some
tests define the flag for themselves.) Runtime evidence comes from `types_test.c`,
`sizes_test.c`, `scope_test.c`, and `ownership_test.c` respectively,
which lock the headers' documented behavior to regression tests. The
condition outcomes measured by those tests are attributed to the
calling TU's expansion sites, not to the headers themselves; since
VERIFY-382 `callsite_cover.c` and `typed_cover.c` give `DEFER`'s and
`ownership.h`'s rows of their own.

`lifetime.h` has no dedicated test file by the same logic — its
default-configuration content (two typedefs and one constant) makes no
claim that could fail on any conforming C99 target beyond what
`types_test.c` already covers. The `CANON_LIFETIME_DEBUG`-gated
`canon_lifetime_next_id_` added at CI #1243–#1245 does make such a
claim, but only on a path this build never takes; its concurrency
contract is stated in `docs/thread-safety.md` and its atomic-intrinsic
deviation in MISRA-DEV-018. Lifetime substrate behavior is exercised through
`borrow_test.c` and the per-container tests across all 16 CI configs
under both `CANON_LIFETIME` modes. See verification.md's roadmap
table for the matching N/A disposition.

`core/primitives/contract.h` has four outcomes and one is covered (0 of 2 until
the second condition came with VERIFY-163). Two are `contract_set_handler`'s
`handler ? handler : contract_default_handler`: tests that set a handler of
their own are in the coverage build, and the one that gives NULL is not. The
other two are the default handler's `msg != NULL`, before it prints and aborts.
Both are `contract_test.c`'s to test, which the coverage build leaves out: its
assertions violate contracts on purpose, and under this build's
`-DCANON_NO_REQUIRE` they compile to `((void)0)` (MCDC-001). So the three are
out of this build's reach, and not gaps of the tests.

## Formal verification status

Per-header formal verification state (see `docs/verification.md` for
full per-header detail):

As of 2026-06-13 (CI #1022), VERIFY-012 closed 50 enforced goals across
five verified headers by ACSL precondition alone — no executable change —
by stating `\initialized` as an input precondition where WP can discharge
it. This lowered the slice/memory/arena/pool/region residual counts to the
values below (formerly 23/57/103/127/126). As of 2026-06-27 (CI #1067),
option became the first driver-verified Shape-B module (VERIFY-014); its
row is the driver's WP run over `vmacros/vdrivers/option_verify.h`. As
of 2026-07-03 (CI #1090), result followed as the second driver-verified
module and the first union-typed one (VERIFY-015); its row is the WP run
over `vmacros/vdrivers/result_verify.h`. As of 2026-07-05 (CI #1110,
clean run at 262a503; report-only first at CI #1109; enforced as of
#1111), borrow.h became the fourth semantics/ module verified and the
second verified in place — 24 non-macro functions annotated in place
under the default `CANON_LIFETIME`-off configuration (VERIFY-016),
with `DEFINE_BORROWED_SLICE` parked per `docs/vmacros.md` (the
slice.h/DEFINE_SLICE in-place-surface + parked-family structure,
first in semantics/). As of 2026-07-08 (pinning measurement at
bb269f9, CI #1134, actions run 28967245082; enforced as of 1965b23,
CI #1135),
diag.h became the fifth semantics/ module verified and the third
verified in place, completing the semantics/ layer (VERIFY-017) — its
run originated the `Typed+Cast` model from its own byte-view casts,
carried the smallest inherited surface of any residual-carrying header
(the contract.h handler pair alone), and introduced the project's
first documented trusted stdio axioms; its residual *classes* were
predicted before the pinning run, with the inherited surface named
exactly (the contract.h pair, in the report-only job at 197ef8e) and
the own surface predicted at class granularity only (report-only
chronology: d8566d5/#1132 at 300s, 1597a51/#1133 name-stable at 120s).
**Corrected 2026-08-09:** an earlier revision of this sentence claimed
the 10-goal set was "predicted by name … with zero goals outside the
documented set". The committed pre-run artifact does not support that:
its header says "PREDICTED shape (to confirm against the first run, not
to assert)", its OWN_CHECKS array was empty, and VERIFY-017 records
that a predicted class (stdio-intrinsic residuals) produced zero goals.
Of the 10 pinned residuals, 2 were named in advance and 8 were not. As of 2026-07-12 (baseline at
96dd41d, CI #1152, run 3; report-only chronology 1eeb58c/#1150 →
8a3bb1e/#1151; enforced as of e663e2c, CI #1154), vec became the
third driver-verified Shape-B module and the **first data/-layer
module verified** (VERIFY-018) — the first driver on the `Typed+Cast`
model (vec crosses `void*` boundaries through mem_alloc and
mem_copy/mem_move), instantiated via the `DEFINE_VEC_STRUCTS` /
`DEFINE_VEC_FUNCTIONS` split that landed upstream before the driver
was drafted (finding F3); its 196-goal residual set — the largest to
date, on the largest TU to date — was name-stable across three
consecutive runs before enforcement and decomposes exactly into 121
inherited re-emissions (byte-identical to the substrate's pinned
lists — core arm verbatim vs. arena.h, option arm modulo the
typed_→typed_cast_ prefix) plus 75 subject-side goals: 53 vec-own
across four categories, including the new macro-body-loop class
forward-flagged for deque, and 22 on the fresh result(Bool, Error)
instantiation (VERIFY-018 incl. Correction note 2026-07-16).

As of 2026-08-14 (baseline CI #1234 / 5ae441d; set-identical CI #1237 /
08bdf42; enforced at CI #1238 / db0a864; re-confirmed CI #1239 /
06e4cad and CI #1240 / dbf31c3), deque became the fourth
driver-verified Shape-B module, the second data/-layer module, and the
first data/-layer driver on plain `Typed` (VERIFY-019) — 24 generated
functions via the `DEFINE_DEQUE_STRUCTS` / `DEFINE_DEQUE_FUNCTIONS`
split, landed at CI #1225 (1f5549b) with the expansion verified
byte-identical to the pre-split macro *before* the driver was drafted,
executing VERIFY-018 finding F3's standing checklist item. Its
headline result is negative space: **zero core-substrate inheritance**,
making deque the first module whose inherited surface is smaller than
its predecessor's, and so the first confirmation of composability in
the converse direction to every prior one. Its proof is additionally
memory-model invariant — set-identical residuals under `Typed` and
`Typed+Cast` modulo the typed_→typed_cast_ prefix, recorded separately
as VERIFY-019-M because it is a claim about the method rather than
about deque — and that control closed VERIFY-018 finding F4 by
elimination. The confirming fix followed: `vec_verify.h` contracted
`get_ok`/`get_err` at CI #1246 (c427548, a deliberately red run against
the standing 198-goal pin), and the acknowledged ratchet landed at CI
#1247 (43a46b1, 2026-08-18), moving vec 198 → 196 and the pinned
proved line 5231 / 5429 → 5271 / 5467.
As of 2026-08-27 (CI #1266), bitset became the fifth driver-verified
module (VERIFY-020), in-place contracts behind a thin interposition
driver — though its job's gate was not wired until CI #1285, see the
VERIFY-020 reading note. As of 2026-09-02 (CI #1275), `lifetime.h`'s
token generator was verified at ladder level 4 and enforced (VERIFY-021).
As of 2026-09-06 (CI #1285), VERIFY-023 gave ptr.h's four address helpers
a result `ensures`: +6 goals in each of the seven units that include
ptr.h, and 24 residuals in arena, pool, region and vec that had been
recorded as arithmetic or call-site limits closed, their prior
classifications corrected by dated reading notes. As of 2026-09-07 (CI
#1290), priority_queue.h became the first data/-layer module verified in
place with no driver (VERIFY-022), its comparator proved as a verified
configuration over compare.h's 24 built-ins via a `calls` clause; pinned
4513 / 4584 with 71 residuals by name, of which 6 are its own and 5 of
those are memory.h's `regions_overlap` predicate stated by pointer order
(VERIFY-024 candidate). As of 2026-09-29 (CI #1317), range.h is enforced
(VERIFY-028/029/030) — module 18 and the first prospective test of the
argument-base saturation claim: pinned 2611 / 2647 with 36 residuals by
name, all inherited, **none own**, and zero new argument blocks.

As of 2026-10-19 (CI #1373), VERIFY-039's main pass has read every pinned
residual against its code, as VERIFY-036 read four arguments against theirs,
and every pinned name is filed under a block of `docs/deviations.md` that
argues it true for every call the contracts admit, or, for five clauses whose
value C leaves undefined at some of those calls (four since VERIFY-040 round
1, CI #1374, and none since round 2, CI #1375), wherever C defines them (see
the notes under `docs/verification.md`'s summary card); the record coverage
job, a gate since 140a6ac, checks that join on every push that changes the
record, the pins or its script. The reading found goals false for calls the
contracts admitted, each repaired with a committed prediction and scored by
CI, and the rows below moved with those repairs. Dated notes after the table
and after the paragraphs below say where a reading here no longer holds.

| Header     | Functions | Proof obligations | Proved (auto)     | Unproved | Deviation    |
|------------|-----------|-------------------|-------------------|----------|--------------|
| checked.h  | 35        |              768 | 768 (100.00%) | 0        | VERIFY-002/399 |
| bits.h     | 18        |               757 | 745 (98.41%) | 12       | VERIFY-003/4/61 |
| saturating.h | 30      |               963 | 963 (100.00%) | 0        | VERIFY-311/316 |
| compare.h  | 24        |               268 | 268 (100.00%) | 0        | VERIFY-005/362/365 |
| compare.h's order | — |            3156 | 3156 (100.00%) | 0       | VERIFY-084   |
| ptr.h      | 21        |              985 | 981 (99.59%) | 4        | VERIFY-006/23/58/59/399 |
| slice.h    | 27        |               539 | 531 (98.52%) | 8        | VERIFY-007/12/396/400 |
| memory.h   | 27        |              2075 | 2046 (98.60%) | 29       | VERIFY-008/12/23/58/59/376/390/396/399/400 |
| arena.h    | 22        |              2758 | 2727 (98.88%) | 31       | VERIFY-009/12/23/33/58/59/376/390/396/399/400 |
| pool.h     | 21        |              3263 | 3232 (99.05%) | 31       | VERIFY-010/12/23/33/58/59/363/376/385/386/390/396/399/400 |
| region.h   | 12        |              2944 | 2910 (98.85%) | 34       | VERIFY-011/12/23/33/58/59/376/385/386/390/394/396/399/400 |
| error.h    | 4         |                67 | 67 (100.00%) | 0        | VERIFY-013/173 |
| option     | 16        |               228 | 222 (97.37%) | 6        | VERIFY-014   |
| result     | 17        |               213 | 207 (97.18%) | 6        | VERIFY-015   |
| borrow.h   | 24        |              1620 | 1608 (99.26%) | 12       | VERIFY-016/396/399/400 |
| diag.h     | 13        |              3090 | 3090 (100.00%) | 0        | VERIFY-017/73/87/173/195/196/385/386 |
| vec        | 37        |              4786 | 4695 (98.10%) | 91       | VERIFY-018/23/33/40/58/59/62/173/376/390/396/399/400 |
| deque      | 24        |              1667 | 1655 (99.28%) | 12       | VERIFY-019/40/62/173 |
| bitset     | 32        |              4272 | 4200 (98.31%) | 72       | VERIFY-020/23/40/58/59/376/385/386/390/396/399/400 |
| lifetime.h | 1         |                 4 | 4 (100.00%)  | 0        | VERIFY-021   |
| priority_queue.h | 24  |              3968 | 3932 (99.09%) | 36       | VERIFY-022/40/58/59/173/362/365/376/390/396/399/400 |
| range.h    | 15        |              1665 | 1659 (99.64%) | 6        | VERIFY-028/29/30/399 |
| stringbuf.h | 29       |              4064 | 4029 (99.14%) | 35       | VERIFY-031..35, 58, 59, 376, 390, 396, 399, 400 |
| vec_range.h | 1        |              4418 | 4375 (99.03%) | 43       | VERIFY-041/58/59/62/79/173/376/390/396/399/400 |
| vec_fmt.h  | 2         |              4526 | 4481 (99.01%) | 45       | VERIFY-042/58/59/62/173/376/390/396/399/400 |
| stack.h    | 14        |              5001 | 4934 (98.66%) | 67       | VERIFY-049/58/59/62/173/376/390/396/399/400 |
| array.h    | 20        |              2032 | 2012 (99.02%) | 20       | VERIFY-052/87/396/399/400 |
| hashmap    | 19        |              3957 | 3917 (98.99%) | 40       | VERIFY-054/55/56/173/175/176/187/356/396/399/400 |
| **Total**  | **529**   | **64054**         | **63414 (99.00%)**| **640**  |              |

*Brought to the pins again 2026-12-31 (VERIFY-400, as VERIFY-397's probe
measured).* Fifteen rows move, `slice.h`'s and those of the units
that include it, by 121, and by 122 where `borrow.h` is included too: each new
obligation is proved. The total is 64054 obligations, 63414
proved and 640 unproved, from 62235, 61595 and 640.

*Brought to the pins again 2026-12-31 (VERIFY-399, as VERIFY-397's probe
measured).* Seventeen rows move, `checked.h`'s and those of the units that
include it: 987 goals fewer in each, its functions at `i64` new and those at
`isize` in fewer cases, and no goal of `checked.h`'s left, where two were. The total is 62235 obligations, 61595
proved and 640 unproved, from 79014, 78340 and 674.

*Brought to the pins again 2026-12-30 (VERIFY-396, as VERIFY-392's probe
measured).* Fifteen rows move, each new obligation proved: slice.h, and the
units that include it, by 20, what its four comparisons say of the bytes;
those that include memory.h by 18 more, its three; and stringbuf.h and
vec_fmt.h by 29 more, the characters that the appends add. The total is 79014
obligations, 78340 proved and 674 unproved, from 78458, 77784 and
674.

*Brought to the pins again 2026-12-30 (VERIFY-394, as VERIFY-387's probe
measured).* One goal of region.h's, `region_end`'s loop variant, is proved: WP is
asked for it where the contract claims that the call ends. The total is 78458
obligations, 77784 proved and 674 unproved, from 77783 and 675.

*Brought to the pins again 2026-12-30 (VERIFY-390, the pins it predicts).*
Eleven rows move by 4 obligations each, those of memory.h and of the ten
units that include it: `mem_move`'s contract now says that the bytes it leaves
are the source's as they were, as `mem_copy`'s does since VERIFY-376. The total
is 78458 obligations, 77783 proved and 675 unproved, from 78414, 77739
and 675.

The functions that `7 · Proofs: -CC` alone proves, `algo/`'s nine modules, nine
headers of `util/` and two macros of `data/`, each in a family of its own that runs WP on them and
takes what they call by its contract. They are not in the total above:

| Family     | Functions | Proof obligations | Proved (auto)     | Unproved | Deviation    |
|------------|-----------|-------------------|-------------------|----------|--------------|
| -CC, vec_slice | 3 | 84 | 83 (98.81%) | 1 | VERIFY-369 |
| -CC, pq | 17 | 223 | 215 (96.41%) | 8 | VERIFY-369 |
| -CC, any_all | 4 | 100 | 96 (96.00%) | 4 | VERIFY-370/374 |
| -CC, filter | 2 | 146 | 144 (98.63%) | 2 | VERIFY-370/374/379/380 |
| -CC, find | 3 | 159 | 152 (95.60%) | 7 | VERIFY-370/374 |
| -CC, fold | 2 | 51 | 49 (96.08%) | 2 | VERIFY-374/383 |
| -CC, map | 4 | 117 | 113 (96.58%) | 4 | VERIFY-370/374/383 |
| -CC, reverse | 4 | 178 | 177 (99.44%) | 1 | VERIFY-370/374/380/381 |
| -CC, search | 11 | 281 | 278 (98.93%) | 3 | VERIFY-370/374/385/386 |
| -CC, sort | 8 | 848 | 845 (99.65%) | 3 | VERIFY-370/374/388/394 |
| -CC, unique | 2 | 107 | 106 (99.07%) | 1 | VERIFY-370/374/379 |
| -CC, counted | 1 | 16 | 16 (100.00%) | 0 | VERIFY-388/394 |
| -CC, str_view | 5 | 245 | 241 (98.37%) | 4 | VERIFY-390/394 |
| -CC, str | 9 | 270 | 270 (100.00%) | 0 | VERIFY-390/394 |
| -CC, str_split | 5 | 559 | 559 (100.00%) | 0 | VERIFY-390/394 |
| -CC, str_join | 1 | 250 | 250 (100.00%) | 0 | VERIFY-390/394 |
| -CC, cstr_join | 1 | 290 | 289 (99.66%) | 1 | VERIFY-390/394 |
| -CC, intern | 4 | 37 | 37 (100.00%) | 0 | VERIFY-390/394 |
| -CC, crc | 31 | 328 | 327 (99.70%) | 1 | VERIFY-390/394 |
| -CC, parse | 6 | 439 | 436 (99.32%) | 3 | VERIFY-390/394 |
| -CC, random | 8 | 133 | 128 (96.24%) | 5 | VERIFY-390/394/398 |
| -CC, stopwatch | 7 | 59 | 59 (100.00%) | 0 | VERIFY-390/394 |

*Brought to the pins again 2026-12-29 (VERIFY-386, what VERIFY-385's push
measured).* Four rows move: pool.h, 4118 obligations to 4087 and 34 unproved to
33; region.h, 3756 to 3768 and 39 to 37; diag.h, 3077 to 3090, and bitset, 5072
to 5095, each new goal proved. The total was 78397 obligations, 77719 proved
and 678 unproved. In the second table search moves, 279 to 281.

*Brought to the pins again 2026-12-29 (VERIFY-381).* No pin moved. Two units
had no row: saturating.h's, 963 obligations, since VERIFY-316, and the order of
compare.h's comparators, 3156, since VERIFY-084. Three rows' functions were
wrong: compare.h's, 28 and now 24; arena.h's, 25 and now 22, its count in the
build that WP reads; and priority_queue.h's, 41 and now 24, the 17 of its macro
counted with them. The total is 519 functions, lifetime.h's one among them, and
78397 obligations, 77719 proved and 678 unproved, from 513, 74278, 73600 and
678. The second table is new. `tools/doc_tables.py` holds both to the pins, in
`8 · Records`.

*Brought to the pins again 2026-12-27 (VERIFY-376, the pins it predicts).*
Eleven rows move by 12 obligations each, those of memory.h and of the ten
units that include it: `mem_copy`'s contract now says that the copy holds the
source's bytes, and `mem_swap`'s that the two regions hold each other's. The
total is 74278 obligations, 73600 proved and 678 unproved, from 74146, 73468
and 678.

*Brought to the pins again 2026-12-25 (VERIFY-365, the pins it predicts).*
compare.h, 248 to 268, and priority_queue.h, 4760 to 4780, the comparators'
exact results at `f32` and `f64`, each new obligation proved. The total is
74146 obligations, 73468 proved and 678 unproved, from 74106, 73428 and 678.

*Brought to the pins again 2026-12-25 (VERIFY-362 and VERIFY-363, the pins
they predict).* Three rows move, each new obligation proved: compare.h, 208
to 248, and priority_queue.h, 4720 to 4760, the integer comparators' exact
results;
pool.h, 4101 to 4106, `pool_init`'s pool untouched on failure. The total is
74106 obligations, 73428 proved and 678 unproved, from 74021, 73343 and
678.

*Brought to the pins again 2026-12-25 (VERIFY-356, the pins it predicts).*
One row moves, hashmap, 4777 obligations to 4803, each new one proved:
`insert` looks a key up at the load limit, and gives one the map has its
new value (VERIFY-354 counted them in a copy). The total is 74021
obligations, 73343 proved and 678 unproved, from 73995, 73317 and
678.

*Brought to the pins again 2026-12-06 (VERIFY-196, the pin VERIFY-195
measured).* One row moves, diag.h, 3073 obligations to 3077, each proved:
`diag_print` reads the depth once, before its loop, so that its loop is
proved where `size_t` is `unsigned int` too (VERIFY-194, VERIFY-195). The
total is 73995 obligations, 73317 proved and 678 unproved, from 73991,
73313 and 678.

*Brought to the pins again 2026-12-05 (VERIFY-187, the pins it predicts).*
One row moves, hashmap, 4731 proved to 4735 and 46 unproved to 42: each of
its two probe loops counts its frame at the function's entry, and the four
frame goals of `insert` and `remove` are proved; no goal is added. The
total is 73991 obligations, 73313 proved and 678 unproved, from 73991,
73309 and 682.

*Brought to the pins again 2026-12-03 (VERIFY-176, the pin VERIFY-175's
run measured).* One row moves, hashmap, 4786 obligations to 4777 and 4740
proved to 4731, its 46 unproved the same names. `hashmap_insert`'s
`is_new_key`, never false, is removed (VERIFY-175); under `-wp-split` its
test had split each goal past it in two, and the false side's parts,
nine, each proved, go with it: VERIFY-175 predicted eight, the default
exits clause's part not in its count. The total is 73991 obligations,
73309 proved and 682 unproved, from 74000, 73318 and 682.

*Brought to the pins again 2026-12-03 (VERIFY-173, the pins it
predicts).* Nine rows move, +2 obligations and +2 proved each: error.h,
diag.h, vec, deque, priority_queue.h, vec_range.h, vec_fmt.h, stack.h and
hashmap, each unit whose closure includes `error.h`. `error.h` gains
`ERR_EMPTY` (issue #11), and `error_message` a case for it; on that path
its postcondition and its frame each gain a part, both proved. The total is
74000 obligations, 73318 proved and 682 unproved, from 73982, 73300 and
682.

*Brought to the pins again 2026-11-18 (VERIFY-087, run 3).* Two rows
move: array.h, 2887 obligations to 2878, 2863 proved to 2856, 24
unproved to 22; and diag.h, 3074 to 3071, 3073 proved to 3071, 1
unproved to 0. `array_<T>_<N>_zero`, `array_<T>_<N>_from_ptr` and
`diag_init` store values of their types where they called `memset` on a
local object, and `from_ptr` copies element by element where it called
`memcpy`; the three `memset` preconditions, false in WP's typed model,
went with the calls, and with them what WP proved past them of nothing
(VERIFY-087 run 1). The total is 73982 obligations, 73300 proved and 682
unproved, from 73994, 73309 and 685.

*Brought to the pins again 2026-11-16 (VERIFY-084's close).* One row
moves: vec_range.h, 5224 obligations to 5228 and 5179 proved to 5183, its
45 unproved as before. VERIFY-079 gave its loop an assertion, `kept`,
whose four parts are proved (14782ad), and this table had not taken them
in. The total is 73994 obligations, 73309 proved and 685 unproved, from
73990, 73305 and 685. The order of compare.h's comparators (VERIFY-084),
3156 / 3156, is a driver's 72 functions, not a header's:
`docs/verification.md`'s card counts it, this table does not.

*Brought to the pins again 2026-11-13 (VERIFY-073, run 2).* One row
moves: diag.h, 3058 obligations to 3074, 3050 proved to 3073, 8 unproved to
1. diag_push's shift of a full chain is a loop of frame copies, not a
memmove, and its contract states the earlier frames kept whole; the
memmove's seven goals are gone or proved, as the change's probe measured
(VERIFY-073 run 1c). The total is 73990 obligations, 73305 proved and 685
unproved, from 73974, 73282 and 692.

*Brought to the pins again 2026-11-08 (VERIFY-062, phase A).* Two rows
move, +8 each. vec's and deque's contracts say that a container's pointer is
NULL exactly when its capacity is 0, and `vec_init(buffer, 0)` gives NULL,
which the units that define `vec_init` prove: vec and stack.h, and -CC's
vec and vec_struct outside this table. deque, vec_range.h and vec_fmt.h's
contracts change with no goal added. Every added goal is proved, and no
unproved goal is added or closed. Runs 2 and 3 (ba39dea, 12ee338) gave the
same lines and names; enforced from run 4. The total is 73974 obligations,
73282 proved and 692 unproved, from 73958, 73266 and 692.

*No row moves 2026-11-07 (VERIFY-061).* The table counts what the
automatic provers prove. bits.h's twelve unproved goals are proved in Coq,
as WP states them, at x86_64 and the nine machine models (`12 · Coq:
bits.h`, enforced): with them, bits.h's goals are proved 757 / 757. The
twelve's copies in bitset and hashmap, under WP's Typed+Cast model, stay
among those units' unproved goals.

*Brought to the pins again 2026-11-05 (VERIFY-059).* Twelve rows move,
+12 each: ptr.h's `ptr_in_range` and `ptr_range_in_range` compare
`uintptr_t` addresses and their contracts state their result, which every
unit that includes ptr.h proves; every added goal proved, no unproved goal
added or closed. Runs 1 and 2 (afabc7d, db4509d) gave the same lines and
names; enforced from run 3. The total is 73958 obligations, 73266 proved
and 692 unproved, from 73814, 73122 and 692.

*Brought to the pins again 2026-11-04 (VERIFY-058).* Twelve rows move:
ptr.h's `ptr_offset`, `ptr_offset_const` and `ptr_retreat` require their
result in its object, and `ptr_elem` and `ptr_elem_const` the same of
theirs; every call in these units proves it. ptr.h, memory.h and bitset +2;
arena.h, region.h, vec, stringbuf.h, vec_range.h, vec_fmt.h and stack.h +8;
pool.h +19; priority_queue.h +23; every added goal proved, no unproved goal
added or closed. Runs 1 and 2 (a32639e, 6102084) gave the same lines and
names; enforced from run 3. The total is 73814 obligations, 73122 proved
and 692 unproved, from 73710, 73018 and 692.

*Brought to the pins again 2026-11-03 (VERIFY-056).* hashmap's row reads
`frama-c-hashmap`'s new pin, the same line and names at runs 1 and 2
(8152928, 2bad3cd), enforced from run 3: 4738 / 4784 with 46 unproved, 40
inherited and 6 own. The total is 73710 obligations, 73018 proved and 692
unproved, from 73566, 72865 and 701. The note below is resolved: the defect
is repaired, and none of the 46 is false as filed.

*Note (2026-11-03, the docs sweep).* hashmap's row counts what WP proves,
and its pin stands. Six of its 55 unproved goals are false for a call the
contracts admit, not true as filed: `hashmap_remove` on a map with every
slot occupied, possible at capacities 1 and 2 only, leaves its last slot
occupied (`docs/deviations.md`, VERIFY-055, "Correction (2026-11-03)").
VERIFY-056 is the repair.

*Brought to the pins again 2026-11-03 (VERIFY-055).* hashmap's row is new:
`frama-c-hashmap`, the same line and names at runs 1 and 2 (173b7a2,
978e4de), enforced from run 3, 4585 / 4640 with 55 unproved, 40 inherited
and 15 own, filed by name. The total is 73566 obligations, 72865 proved and
701 unproved, from 68926, 68280 and 646.

*Brought to the pins again 2026-11-01 (VERIFY-052).* array.h's row is new:
`frama-c-array`, the same line and names at runs 1 and 2 (23bad5e,
0ae029f), enforced from run 3, 2863 / 2887 with 24 unproved, 16 inherited
and 8 own, filed by name. The total is 68926 obligations, 68280 proved and
646 unproved, from 66039, 65417 and 622.

*Brought to the pins again 2026-10-31 (VERIFY-049; Frama-C stack #2).* stack.h's
row is new: `frama-c-stack`, pinned at run 2 and enforced from run 3, 5714 /
5783 with 69 unproved, all inherited (cc-vec's) and none own. The total is
66039 obligations, 65417 proved and 622 unproved, from 60256, 59703 and 553.

*Brought to the pins again 2026-10-28 (VERIFY-042; CI #1389).* vec_fmt.h's
row is new: `frama-c-vec-fmt`, enforced at 270494a, 5239 / 5286 with 47
unproved, 43 inherited or fresh and 4 own. The total is 60256 obligations,
59703 proved and 553 unproved, from 54970, 54464 and 506.

*Brought to the pins again 2026-10-27 (VERIFY-041; CI #1386).* vec_range.h's
row is new: `frama-c-vec-range`, enforced at 101b4a2, 5159 / 5204 with 45
unproved, all inherited or fresh and none own. The total is 54970
obligations, 54464 proved and 506 unproved, from 49766, 49305 and 461.

*Brought to the pins again 2026-10-25 (VERIFY-008, the overlap fix; held
at CI #1380).* `mem_regions_overlap` compares addresses as `uintptr_t` values,
not pointers with `<`; its goals go from 37 to 31, all proved, in the eight
rows that verify memory.h's functions, so the total is 49766 obligations,
49305 proved and 461 unproved, from 49814, 49353 and 461. Notes below give
the pins of their dates.

*Brought to the pins again 2026-10-21 (VERIFY-040 round 2's score).* The
vec, bitset and priority_queue.h rows read their jobs' pins at CI #1375,
vec's at the line that run measured, and the total is their sum again: 49814
obligations, 49353 proved and 461 unproved, from the 49799, 49332 and 467 of
CI #1374 that the note below gives. `docs/verification.md`'s summary card is
recomputed from the same pins.

*Brought to the pins again 2026-10-20 (VERIFY-040 round 1's score).* The vec,
deque and bitset rows read their jobs' pins at CI #1374, since 62ce2a0, and
the total is their sum again: 49799 obligations, 49332 proved and 467
unproved, from the 49805, 49330 and 475 of CI #1373 that the note below gives.
`docs/verification.md`'s summary card is recomputed from the same pins.

*Brought to the enforced pins 2026-10-20 (VERIFY-039, the main pass's
docs-only sweep).* Every row reads its job's pin at CI #1373, and the total is
their sum: 49805 obligations, 49330 proved and 475 unproved, from 49684, 48608
and 1076. The movements are VERIFY-036's and VERIFY-039's, each step in its
job's pin comment; `docs/verification.md`'s summary card is recomputed from
the same pins. The paragraphs below are as written at the rows' earlier pins,
with dated notes where VERIFY-039 changed what they say.

*Brought to the enforced pins 2026-10-03 (VERIFY-035).* The ptr.h, memory.h,
arena.h, pool.h, region.h, vec, bitset and priority_queue.h rows still showed
figures from before VERIFY-026/027 and VERIFY-033/034; every row now reads the
pin its job enforces, and the total is their sum.

`stringbuf.h` is enforced from the commit carrying VERIFY-035 (pinned from
#1322 and #1324, name-identical). Its 81 residuals are all inherited:
arena.h's 79 pinned names verbatim and borrow.h's two memcmp-danglingness
goals. It has **no own residuals**: own counts ran 22 → 5 → 3 → 0. The last
step was arena.h's own fix (VERIFY-033), which stated the frame its three
reset functions already state and added 20 proved goals to every unit that
includes it.

> **Note (2026-10-20, VERIFY-039).** 37 at CI #1373, all inherited: arena.h's
> 33 and borrow.h's 4, the two at `borrowed_bytes_eq`'s memcmp and the two at
> `borrowed_str_eq`'s call to `str_equal` that G13 added, true for every
> admitted call since that repair. stringbuf.h still has no own residual.

`range.h` is enforced as of CI #1317 (name-identical to #1315 and #1316; the
third run changed comments only; VERIFY-030). Its 36 residuals are all
inherited — 32 from the contracted `option_isize` instantiation (the same
function-pointer-dispatch class bitset pins for `option_usize`), 2 from the
contract handler, 2 from checked.h (VERIFY-002). It has **no own residuals**:
own counts ran 12 → 11 → 0 over three runs, the last after a no-wraparound
rewrite and two lemmas WP proves as goals of their own.

> **Correction (2026-10-20, VERIFY-039 G11 and G14).** 8 at CI #1373, all
> inherited: option's six run-time checks at `isize` and checked.h's two. G11
> closed 26 of option's that did not hold for every callback the contracts
> admitted, and G14 the handler's pair, false as written. range.h still has no
> own residual.

`priority_queue.h` is enforced as of CI #1290 (name-identical to #1289 with no
header change; VERIFY-022). Its 71 residuals are 43 inherited from memory.h,
22 from the fresh `result(bool, Error)` instantiation, and 6 own — one
`\valid_function` limit and five `regions_overlap` goals that belong to
memory.h's contract shape (VERIFY-024 candidate). Its comparator claim is a
**verified configuration**, not a universal one: `pq->cmp` must be one of
compare.h's 24 built-ins for the proof to apply. The row's 41 functions include
`pq_cmp_`, the single point at which the queue calls the comparator.

> **Correction (2026-10-20, VERIFY-039 batch 2, G11, G12 and G21).** Two of
> the five `regions_overlap` goals are not memory.h's pointer order:
> `pq_swap_`'s call to `mem_swap` and `pq_remove_at_result`'s to `mem_copy`
> compare two slots of one buffer, where WP's order is defined and compares
> offsets. What the provers did not find was the step with the element size,
> which G21 states as assertions before the two calls; both goals are proved
> since CI #1370. At CI #1373 the queue pins 41: memory.h's 31; result's six
> run-time checks, G12 having removed the `get_ok`/`get_err` pair and G11 the
> arm's 14 termination, exit and frame goals; and 4 own, the comparator's
> check and three copies between a caller's memory and the buffer,
> `regions_overlap` stated by pointer order across objects.

Seven other rows moved at CI #1285 (VERIFY-023): every TU including `ptr.h`
gained 6 goals, and 24 residuals that had been recorded as arithmetic or
call-site limits in arena, pool, region and vec closed when `ptr_offset` and
`ptr_elem` stated their result. Those entries were misattributed; reading notes
in deviations.md say so.

`lifetime.h` is enforced as of CI #1275 (name-identical at #1271, #1273,
#1274), so it now belongs in the enforced-pin claim below. Its scope is still
narrower than every other row and the row must not be read as equivalent to
them: ladder **level 4 only**, one `ensures` clause, no `assigns` (VERIFY-021
F1), and instrument integrity rather than a module. Zero residuals here means
zero goals left over from four, not a module cleared.

All figures are the enforced CI pins at CI #1375 (73a7b86, vec's line as
the score's ratchet pins it), the vec, bitset and priority_queue.h rows
having moved there from CI #1374 (62ce2a0), and the vec, deque and bitset
rows there from CI #1373 (140a6ac); this sentence
named, before the sweep of 2026-10-20, HEAD 16d0f0b and CI #1266, post the
deque arc of CI #1225–#1240 and the vec F4 ratchet of CI #1246–#1247.
`ptr.h`'s row
is its full-TU figure; its module-own baseline before checked.h gained the
division/modulo families was 1739/1729, with the same 10 named residuals.
Function counts for arena.h and pool.h include the `_cbytes` accessors added
by API-001.

The option row is the driver-verified Shape-B module: WP runs over
`vmacros/vdrivers/option_verify.h`, which instantiates the real shipped
`IMPL_OPTION_*` macros at `CANON_OPTION(int)`. Its 223 obligations are
option's own generated-function goals plus the 2 contract.h handler goals
it reaches transitively through `expect`; option does not pull in the
core/ substrate stack. See VERIFY-014. The result row is likewise
driver-verified: WP runs over `vmacros/vdrivers/result_verify.h`,
instantiating `CANON_RESULT(int, VErr)`. Its 215 obligations are
result's own generated-function goals plus the 2 contract.h handler
goals present via the transitive include (definition-presence only —
result's `require_msg`-only panic surface contains no handler call
under `-DCANON_NO_REQUIRE`); result does not pull in the core/
substrate stack. See VERIFY-015. The vec row is the third
driver-verified module: WP runs over `vmacros/vdrivers/vec_verify.h`,
instantiating `DEFINE_VEC(static inline, int)` via the
STRUCTS/FUNCTIONS split. Unlike option/result, vec's TU **does** pull
in the substrate stack — the facade includes slice.h, ptr.h, and
arena.h → memory.h, plus the option and result instantiations the
driver composes — so its 5467 obligations are the largest full-run
figure in the table. Its 123 inherited goals re-emerge
**byte-identically** from seven already-documented families (arena.h
48, option 32, memory.h 20, slice.h-libc 13, ptr.h 6, checked.h 2,
contract.h 2) — the core arm equal to arena.h's pinned list verbatim
(48, not the 46 of the pre-API-001 baseline: arena.h's two `_cbytes`
const twins re-emit here), the option arm equal modulo the
typed_→typed_cast_ prefix — and its remaining 20 non-own goals belong
to the fresh result(Bool, Error) instantiation, a new verification
subject (VERIFY-015 verifies (int, VErr)). That arm read 22 until
2026-08-18: the pair removed was the `get_ok`/`get_err` union-read
obligation of VERIFY-018 finding F4 — **removable, not residual** —
eliminated by contracting the two functions in the driver (measured
c427548 / CI #1246, ratcheted 43a46b1 / CI #1247). See VERIFY-018 incl.
Correction note 2026-07-16 and DEMONSTRATED note 2026-08-17.

> **Note (2026-10-20, VERIFY-039).** At CI #1373 option's row counts 228
> obligations and result's 213, the handler's goals among them all proved
> since G14 (c9ac146), which removed its invariant's two goals and proved its
> termination. vec's counts 5569, and its 95 unproved are memory.h's 31 and
> arena.h's 2, the six run-time checks of option's arm and the six of result's
> at (`Bool`, `Error`), and 50 own, each filed by name (VERIFY-039's batch 1).

> **Note (2026-10-20, VERIFY-040 round 1).** At CI #1374 vec's unproved are 94
> and its own 49: `swap`'s first postcondition is proved since 49d38d7.

> **Note (2026-10-21, VERIFY-040 round 2).** At CI #1375 vec's unproved are 93
> and its own 48: `extend`'s `ok` frame and its goal are gone since ec88871.

**Prover setup**: Alt-Ergo 2.6.3 + Z3 4.15.2 + CVC5 1.2.1 (triple-prover,
`-wp-timeout 120`). Of the 765 unproved goals, the 438 in-place-header
goals (including borrow.h's 19 — 17 inherited re-emissions plus 2
memcmp-danglingness goals, VERIFY-016 — and diag.h's 10 — the
contract.h handler pair plus 8 libc byte-view goals at its
memset/memmove sites, VERIFY-017) are demonstrated
triple-prover-resistant and carry written
manual-proof arguments or documented WP feature-gap rationale in
`docs/deviations.md`. The 64 option/result driver-module goals
(option's 34 + result's 30) are a distinct class —
function-pointer-dispatch feature-gap residuals (no `calls` clause
for an arbitrary callee; `\valid_function` unimplemented in Frama-C
29), the same class as region_end's opaque-hook dispatch (VERIFY-011
cat 1), plus each driver's 2 inherited contract.h handler goals —
documented in VERIFY-014 and VERIFY-015. vec's 196 driver-module
goals (VERIFY-018 incl. Correction note 2026-07-16) are 121
byte-identical re-emissions of already-documented families (its
mega-TU pulls the substrate stack *and* the verified option
instantiation; the core arm matches arena.h's pinned list verbatim,
the option arm modulo the typed_→typed_cast_ prefix), 22 goals on the
fresh result(Bool, Error) instantiation (the family's home profile
reproduced 20/20 at a new type pair; 8 assigns goals never emitted
under the driver's lighter contracts; 2 new union get_* mem-access
goals, attribution open — F4), plus 53 vec-own across four categories — 2
allocation-model, 5 element-transfer (frame-only memcopy/memmove
specs), 24 fill macro-body-loop goals (unprovable by construction —
ACSL loop annotations cannot survive macro definition; the first
class where MC/DC is the primary evidence, MCDC-010), and 22
Typed+Cast int↔char bridging goals; notably **zero** vec-own
function-pointer-dispatch goals — the first module without the
OWN-003 class of its own. Two of those goals — the `get_ok`/`get_err`
pair on the fresh result(Bool, Error) arm — were removed rather than
reclassified at CI #1247, VERIFY-018 finding F4 having been shown to be
a precondition the driver could have stated and did not; the arm reads
20, not 22, from 2026-08-18 onward. deque's 67 driver-module goals
(VERIFY-019) are 2 inherited contract.h handler goals, 32 option-arm
inheritance goals, 28 on a fresh result(Bool, Error) instantiation
carrying the full home contract set, and 5 deque-own (the swap cluster
only) — with **zero core-substrate goals**, deque's include closure
containing none of memory.h, ptr.h, slice.h, arena.h or checked.h.
Class arithmetic: 438 + 64 + 196 + 67 = 765. **Updated 2026-09-07:** the
total is now 951 — 765 + 163 (bitset, VERIFY-020) − 48 (VERIFY-023 closed 8
in arena and 16 more in pool, and the arena 8 were inherited by pool, region
and vec: 8 + 24 + 8 + 8) + 71 (priority_queue, VERIFY-022: 43 inherited + 22
result + 6 own). **Updated 2026-09-29:** 987 = 951 + 36 (range.h,
VERIFY-030: 32 option + 2 handler + 2 checked, all inherited). The per-class split in this paragraph was not recomputed;
the per-module entries are the authoritative record. result additionally
carries the union-model standing hypothesis (no goals; all
union-member postconditions proved under a WP union model the tool
itself flags — see VERIFY-015).

> **Correction (2026-10-20, VERIFY-039).** This paragraph's class account is
> as of the rows it names, and its readings do not all hold. Option's and
> result's combinator goals were not a feature gap: the contracts claimed
> termination, no exit, an empty frame and a valid pointer for every callback
> they admitted, and a callback that loops, exits, writes or is not a valid
> function falsified them (G11). Since G11's repair each family keeps six
> run-time checks that the pointer is a valid function, true and unproved
> because WP 29 does not implement `\valid_function`. The handler's pair was
> false as written (G14). borrow.h's two memcmp-danglingness goals, and
> slice.h's and memory.h's, were false for admitted calls until G13's repair.
> And vec's 24 fill goals are not unprovable by construction: the loop carries
> no annotation, which under `-C` could not attach and under `-CC` could
> (VERIFY-025); they are true, filed under VERIFY-039's block on a loop
> without annotations in a macro body. At CI #1373 every pinned name is filed
> under one of the record's 22 blocks in force, 17 of them verifier-bound and
> 5 specification-bound, and the record coverage job fails a push that leaves
> a pinned name unfiled.

> **Note (2026-10-20, VERIFY-040 round 1).** Since CI #1374 the blocks in
> force are 19, 15 of them verifier-bound and 4 specification-bound:
> VERIFY-040's round 1 retired three.

> **Note (2026-10-21, VERIFY-040 round 2).** Since CI #1375 the blocks in
> force are 17, 14 of them verifier-bound and 3 specification-bound:
> VERIFY-040's round 2 retired two.

> **Note (2026-10-22, VERIFY-040 round 3).** Since a95276e `fill`'s loop
> carries its invariants, frame and variant. `frama-c-vec`'s preprocessing
> strips them, so its 24 stay, under the same block, and the -CC units prove
> them (CC #58). The blocks in force are still 17.

**Note on totals**: each per-header row reports that header's own
obligations (substrate goals are counted under their owning header,
not duplicated into downstream rows). The CI WP step for ptr.h
actually reports 1949/1959 (1943/1953 before VERIFY-023) because it processes ptr.h's translation
unit including checked.h, but those +214 obligations belong to
checked.h's row, not ptr.h's. Similarly, memory.h's CI step processes
memory.h with ptr.h, slice.h, checked.h, and contract.h all
transitively included; the 2862 figure for memory.h reflects the
full run, but is shown here as memory.h's row because memory.h is
the verification target. arena.h's CI step processes arena.h with
memory.h and the full transitive substrate; the 3472 figure for
arena.h likewise reflects the full run as arena.h's row. pool.h's CI
step processes pool.h with arena.h and the full two-hop transitive
substrate; the 3902 figure for pool.h likewise reflects the full run
as pool.h's row. region.h's CI step processes region.h with arena.h
and the full two-hop transitive substrate; the 3643 figure for
region.h likewise reflects the full run as region.h's row. 89 of
region.h's 112 unproved goals are re-emerged residuals already
documented under VERIFY-002/006/007/008/009 — byte-identical to
arena.h's full 89-goal residual surface (see VERIFY-011 for the
inheritance table). 89 of pool.h's 113 unproved goals are re-emerged
residuals already documented under VERIFY-002/006/007/008/009 —
byte-identical to arena.h's full 89-goal residual surface (see
VERIFY-010 for the inheritance table). 43 of arena.h's 89 unproved
goals are re-emerged residuals already documented under
VERIFY-002/006/007/008 — byte-identical to memory.h's full 43-goal
residual surface (see VERIFY-009 for the inheritance table). 23 of
memory.h's 43 unproved goals are likewise re-emerged residuals already
documented under VERIFY-002/006/007 (see VERIFY-008). option's 34
unproved goals are 2 inherited from contract.h (VERIFY-006 cat 4) plus
32 option-own combinator function-pointer-dispatch residuals (see
VERIFY-014). borrow.h's CI step
processes borrow.h with slice.h and checked.h transitively included;
the 2452 figure for borrow.h likewise reflects the full run as
borrow.h's row. 17 of borrow.h's 19 unproved goals are re-emerged
residuals already documented under VERIFY-002/006/007 — slice.h's
full 15-goal surface plus checked.h's pair, byte-identical (see
VERIFY-016 for the inheritance table). diag.h's CI step processes
diag.h with types.h, contract.h, and error.h transitively included
(error.h is VERIFY-013 clean and contributes nothing); the 3060 figure
for diag.h likewise reflects the full run as diag.h's row. 2 of
diag.h's 10 unproved goals are the re-emerged contract.h handler pair
(VERIFY-006 cat 4) — the smallest inherited surface of any
residual-carrying header; the 8 diag-own goals are the libc byte-view
class (see VERIFY-017). vec's CI step processes the driver TU with the
full substrate (slice.h, ptr.h, arena.h → memory.h and below) plus
the composed option/result instantiations; the 5380 figure for vec
reflects the full run as vec's row because the driver is the
verification target. Its 121 inherited goals propagate **byte-identically**, exactly as in
the in-place stack: the 89-goal core arm is equal to arena.h's pinned
residual list verbatim (no prefix map applies — both units run
Typed+Cast; `-wp-split` fragment indices and the Timeout/Unknown
sub-verdicts reproduced) and the 32-goal option arm is equal modulo
the `typed_` → `typed_cast_` prefix, all fragment indices included.
The 22 result(Bool, Error) goals are not inheritance but a fresh
instantiation — a new verification subject whose residual profile
matches the family's home profile at clause-family granularity (see
VERIFY-018's byte-identity note and Correction note 2026-07-16).

> **Correction (2026-10-20, VERIFY-039).** This note's first sentence no
> longer holds: since VERIFY-035 each row is its job's full-run pin, the
> substrate goals the unit re-emits included, so the total counts
> goal-instances, as `docs/verification.md`'s summary card says; ptr.h's row
> is its full run with checked.h's goals. The counts in this note are as of
> the rows' earlier pins. At CI #1373 memory.h's 31 are 14 inherited
> (checked.h 2, ptr.h 4, slice.h 8) and 17 own; arena.h's 33 are memory.h's 31
> and 2 own; pool.h's 34 and region.h's 39 are arena.h's 33 and 1 and 6 own;
> option's 6 and result's 6 are their own run-time checks, the handler pair
> they inherited having closed at G14; borrow.h's 14 are 10 inherited (slice.h
> 8, checked.h 2) and 4 own; diag.h's 8 are its own, and it inherits none;
> vec's 95 are given above. Each unit's inherited goals are still the included
> headers' pinned names, re-emitted unchanged.

The slice.h baseline (367 / 390) carries a higher residual fraction
(5.9%) than the previously verified primitives headers because slice.h
is the first Canon-C header that crosses the C standard library
boundary — its equality functions call `memcmp` and `str_from_cstr`
calls `strlen`, both of which have ACSL contracts requiring
initialization and danglingness reasoning that Frama-C 29 has not yet
implemented (see VERIFY-007 for the full WP warning text). The 15
slice.h residuals are not specific to slice.h's design; future headers
that use these libc functions will incur the same residual category.

> **Correction (2026-10-20, VERIFY-039 G13, G14 and G17).** Not every one of
> the fifteen was the verifier's. Seven did not hold for every admitted call
> and closed at CI #1368: memcmp's four `valid_*` preconditions at a zero
> length and strlen's string requirement, which the contracts did not
> establish (G17), and the handler's pair (G14). The eight danglingness goals
> were false for admitted calls until G13's repair (7624d8c), since which each
> caller requires that no compared byte hold a dangling address; they hold for
> every admitted call and wait on WP's `\dangling`. slice.h pins 390 / 398
> with 8 since 767a151.

The memory.h baseline (2805 / 2862) is the first Canon-C verification
round where inherited residuals from substrate headers exceed
memory.h-own residuals — 23 of 43 are byte-identical to goals already
documented in VERIFY-002/006/007, re-emerging because memory.h
includes those headers transitively. The 20 memory.h-own residuals
fall into three categories that are each rooted in a Frama-C feature
gap (\fresh/\freeable allocation reasoning, bitwise-alignment integer
theory, memcmp call-site danglingness — the initialization sub-class was
closed in VERIFY-012). All 20 are
documented in VERIFY-008 with manual-proof arguments. The 23:20
inherited:own ratio is the first quantitative data point for the
composable-verification thesis: substrate residuals propagate without
amplification across composition layers.

> **Correction (2026-10-20, VERIFY-039 G13 and G18, and the open items).** Not
> every one of the three categories is rooted in a feature gap. Two of the
> allocation goals were `mem_alloc`'s and `mem_free`'s frames, false where
> libc lets malloc and free change the heap's state, and closed at G18
> (806bdeb); `mem_is_aligned`'s two integer-theory goals need a clause
> `ptr_is_aligned`'s contract omits; and the memcmp danglingness goals were
> false for admitted calls until G13's repair (7624d8c). The three left of the
> allocation category wait on WP's `\fresh` and `\freeable`, and the
> danglingness goals, true since the repair, on its `\dangling`. memory.h pins
> 2848 / 2879 with 31 since a79b69d.

The arena.h baseline (3369 / 3472) extends the composable-verification
thesis to a third composition layer. arena.h includes memory.h, which
transitively includes ptr.h, slice.h, checked.h, and contract.h —
making arena.h the first downstream header to observe propagation
through *two* layers of composition. arena.h's 43 inherited residuals
are byte-identical to memory.h's full residual surface (memory.h's 23
inherited + memory.h's 20 own = 43 total) — meaning memory.h's own
residuals propagate as a unit just like the headers below it. The 46
arena.h-own residuals fall into four categories: 8 ptr_span call-site
preconditions at arena_alloc / arena_alloc_aligned (downstream of
VERIFY-006's empty `nonnull` behaviors), 26 arithmetic-chain residuals
at the same allocators (the deepest residual class, arising from the
deliberate readable form of the `arena_can_fit` predicate), 10
wrapper-delegation residuals on the zero/try variants, and 2
arena_free_bytes helper call-site residuals. All 46 are documented
in VERIFY-009 with manual-proof arguments. The 43:46 inherited:own
ratio confirms the composable-verification claim at the third
composition layer.

The pool.h baseline (3775 / 3902) extends the composable-verification
thesis to a fourth composition layer and is the first Canon-C header to
observe residual propagation across a two-hop transitive include.
pool.h includes arena.h, which transitively includes memory.h, ptr.h,
slice.h, checked.h, and contract.h. pool.h's 89 inherited residuals
are byte-identical to arena.h's full residual surface (arena.h's 43
inherited + arena.h's 46 own = 89) — meaning arena.h's own residuals
propagate as a unit just like the headers below it, now across two
transitive hops. The 24 pool.h-own residuals fall into four categories:
5 pool_invariant-establishment arithmetic residuals at pool_init (3
LIMITATION-SUSPECTED pending a manual invariant review), 6
ptr_elem-cascade residuals at pool_alloc / pool_get / pool_get_const
(downstream of VERIFY-006's empty `nonnull` behaviors), 5 bytes_from /
mem_zero call-site residuals on pool_alloc_zero / pool_as_bytes /
pool_reserved_bytes, and 8 arena-delegation + reset-wrapper residuals
on pool_alloc_zero / pool_reset / pool_reset_secure. All 24 are
documented in VERIFY-010 with manual-proof arguments. The 89:24
inherited:own ratio is the most lopsided in the core/ stack — pool.h
sits atop the deepest substrate verified to date while adding the
thinnest own surface, because it reserves its region once at pool_init
and computes slots by fixed-stride ptr_elem, so arena.h's 26-goal
per-allocation arithmetic-chain residual class does not recur.

The region.h baseline (3517 / 3643) extends the composable-verification
thesis to a fifth composition layer. region.h includes arena.h, which
transitively includes memory.h, ptr.h, slice.h, checked.h, and
contract.h — a two-hop transitive include, the same depth as pool.h.
region.h is a *sibling* of pool.h at the arena.h layer (both include
arena.h; neither includes the other), so its inherited surface is
arena.h's *total* — VERIFY-009's 43 inherited + 46 arena.h-own = 89 —
re-emitted byte-identically, with zero new substrate residuals
introduced at the region.h boundary. The 23 region.h-own residuals
fall into two categories: 19 region_end opaque-hook-dispatch residuals
(WP cannot reason about the indirect call through the caller-supplied
`h->fn` pointer — no `calls` clause is possible for an arbitrary hook,
and `\valid_function` is unimplemented in Frama-C 29; this is the
documented verification boundary, see OWN-003) and 4 region_invariant
re-establishment residuals on the trivial mutators (region_begin,
region_attach_arena, region_register, region_set_parent), which carry
arena_invariant's composition weight at the postcondition. All 23 are
documented in VERIFY-011 with manual-proof arguments. region.h's WP run
is **enforced** at this baseline (3531 / 3643 proved, exactly 112
unproved): the residual set is name-stable across the VERIFY-012
initialization closures — those 14 goals left the inherited surface
(126 → 112) without disturbing the 23 region-own goals — so the
exact-count + by-name CI gate was promoted from report-only as of
CI #1022 (the 19 region_end `-wp-split` fragments near the 120s
boundary all reproduce by name). The 89:23 inherited:own
ratio confirms the composable-verification claim at the fifth
composition layer, and 19 of the 23 own residuals concentrate on the
single function (region_end) that region.h's header comment names as
the verification boundary — the WP boundary landed exactly where the
design predicted it. With region.h verified, the core/ layer is
complete (every core/ header is verified or justified-N/A).

> **Correction (2026-10-20, VERIFY-039 G19 and G20).** The two categories were
> not the verifier's boundary and the weight of composing `arena_invariant`.
> Of the 19 `region_end` goals, three came from two plain omissions, false for
> every call of a kind, the frame without the `Arena` the reset writes and the
> loop's frame without the store to `h`; and eleven claimed, for every hook,
> what only some hooks give, G11's class. No clause stated the hook contract
> the argument rested on, and the frame did not hold under it. Of category 2's
> four, three were false for calls with a `Region` overlapping its `Arena`,
> which nothing excluded. G19's and G20's repair (642ad8a) closed 17, and
> region.h's own residuals are six since, each true for every admitted call:
> three that need the hook rule, a predicate whose meaning is its comment, two
> where WP loses the loop counter across the call, and `region_begin`'s
> invariant. See `docs/verification.md`'s section on region.h.

The option baseline (189 / 223) is the first **driver-verified** and
first **Shape-B** module, and the first semantics/ header to carry
residuals (error.h, VERIFY-013, proved 65/65 clean). WP runs over the
driver `vmacros/vdrivers/option_verify.h` rather than a shipped header,
because option's functions exist only as `IMPL_OPTION_*` macro bodies
until `CANON_OPTION(int)` instantiates them. The 34 residuals are 2
inherited from contract.h (the handler non-termination pair, VERIFY-006
cat 4 — option reaches contract.h through `expect`) plus 32 option-own
across the six combinators that dispatch a caller-supplied function
pointer (`map`, `and_then`, `filter`, `combine_with` — 6 each;
`or_else`, `eq` — 4 each). The own residuals are a function-pointer-
dispatch feature gap — no `calls` clause for an arbitrary callee,
`\valid_function` unimplemented in Frama-C 29 — the same limitation as
region_end's opaque-hook dispatch (VERIFY-011 cat 1), not the SMT
integer/libc residual classes of the core/ stack. Every non-combinator
function proved fully. option uses the default `Typed` model (no void*
casts), like error.h. All 34 are documented in VERIFY-014 with manual-
proof arguments. option's WP run is enforced (exact-count + by-name
roll-call) as of CI #1067.

> **Correction (2026-10-20, VERIFY-039 G11 and G14).** The own residuals were
> not a feature gap: the contracts claimed, for every callback, termination,
> no exit and an empty frame, and required nothing of the pointer, and a
> callback that loops, exits, writes or is not a valid function falsified
> them. Since G11's repair (a4f8f5f) option pinned 222 / 230 with 8, and since
> G14's (c9ac146), its pin set at 767a151, it pins 222 / 228 with 6: the
> run-time checks that the pointer is a valid function, true for every
> admitted call.

The vec baseline (5184 / 5380 at CI #1152 — the pin has since ratcheted
three times, to 5271 / 5467 at CI #1247; the figures in this paragraph
describe the baseline run and are left as measured) is the first
**data/-layer** verification and the composable-verification thesis's
first test on a **mega-TU**: the driver composes the full core/ substrate (through
arena.h), the verified option instantiation (option_verify.h
re-included), a fresh result(Bool, Error) instantiation, and vec's
own 37 generated functions in one translation unit — the largest
verified to date. The decomposition held exactly and was name-stable
across three consecutive runs before enforcement, and the inherited
surface propagates **byte-identically**, exactly as the in-place
stack exhibits (VERIFY-009/-010/-011): the 89-goal core arm equals
arena.h's pinned list verbatim (both units Typed+Cast — no prefix map
applies; fragment indices and Timeout/Unknown sub-verdicts
reproduced) and the 32-goal option arm equals its home list modulo
the `typed_` → `typed_cast_` prefix. The checked/align goals are the
pinned home residuals of checked.h and ptr.h re-emitted unchanged —
no goal in the unit flips verdict relative to its home (this corrects
the record's original "model-variant subset" reading; VERIFY-018
Correction note 2026-07-16). The 22 result(Bool, Error) goals are a
fresh instantiation — a new verification subject reproducing the
family's home profile at clause-family granularity (inherited:own
therefore reads 121:75; originally recorded 143:53). The 53 vec-own residuals introduced one genuinely new class — the
24-goal fill macro-body-loop cluster, unprovable by construction
because ACSL loop annotations cannot survive macro definition — for
which the coverage stream carries the primary evidence (all three
fill legs exercised, MCDC-010), inverting the usual
cross-stream direction. vec's WP run is enforced (pinned Proved line
+ zero-Failed + exact count + by-name roll-call = set equality) as of
CI #1154, green on the first enforced run while prover attribution,
source line numbers, and roll-call order all varied beneath the
name-only gates.

> **Correction (2026-10-20, VERIFY-039 batch 1).** The fill cluster is not
> unprovable by construction: its loop carries no annotation, which under `-C`
> could not attach and under `-CC` could (VERIFY-025). Its 24 goals are true,
> filed under VERIFY-039's block on a loop without annotations in a macro
> body, specification-bound. vec pins 5474 / 5569 with 95 since a79b69d.

> **Note (2026-10-20, VERIFY-040 round 1).** Since 62ce2a0 vec pins
> 5475 / 5569 with 94: `swap`'s first postcondition is proved (49d38d7).

> **Note (2026-10-21, VERIFY-040 round 2).** Since the score's ratchet vec
> pins 5481 / 5574 with 93, the line CI #1375 measured: `extend`'s `ok`
> frame and its goal are gone (ec88871).

> **Note (2026-10-22, VERIFY-040 round 3).** Since a95276e the fill loop
> carries its invariants, frame and variant. Under `-C` they are stripped, so
> vec's pins do not move; under `-CC` they attach, and the -CC units prove the
> cluster (CC #58).

The checked.h baseline grew by 214 proof obligations (1541 → 1755) when
the division and modulo functions were added. All 214 new obligations
were discharged automatically — most by Qed, with smaller contributions
from Alt-Ergo and from WP's structural categories (Terminating /
Unreachable). The two manually-discharged goals are unchanged from
the previous baseline.

### Cross-stream evidence: MCDC-002 through MCDC-008 closures

> **Correction (2026-12-31, VERIFY-400).** The first example below, `slice.h`'s,
> does not stand. The four checks of the pointer are reached by a view of
> nothing, `{NULL, 0}`, which the type's invariant admits, and the tests cut one
> now: `slice.h` is at 72 of 72. WP proves what the four functions give there; it
> never proved that nothing gets there. MCDC-002 is retired. The examples after
> it are of outcomes that no value reaches.

slice.h's MC/DC ceiling at 93.1% (54/58 since VERIFY-039 G17; 92.6%,
50/54, before) and slice.h's WP discharge
of the four MCDC-002 functions form complementary certification
evidence. gcov reports the four `!ptr` defensive branches as uncovered
because no test reaches them through the public API. WP proves the
same four branches are unreachable for any caller satisfying the
type invariant. The gcov measurement is honest about test coverage;
the WP discharge is honest about formal reachability. Together they
satisfy DO-178C's intent for "deactivated code" or "defensive code
unreachable in normal operation" without removing the defensive
checks: the verification framework provides the unreachability
evidence the testing framework cannot. See MCDC-002 in
`docs/deviations.md` for the formal closure record.

arena.h's MC/DC ceiling at 90.6% (58/64; 59/66 post-API-001) and the MCDC-003 closure
follow the same cross-stream pattern. gcov reports 4 overflow-guard
subconditions and 2 release-build macro-artifact outcomes as
uncovered. The 2 macro-artifact outcomes are gcov-14 instrumentation
behavior on no-op preprocessor expansion (same pattern as `contract.h
0/2`), not real conditions. The 4 overflow-guard outcomes are
structurally unreachable: WP verifies that `arena_invariant` is
preserved by every public function (substrate fact discharged via
VERIFY-009), and `arena_invariant` combined with `CANON_ARENA_MAX_SIZE
= CANON_GB = 2^30` (from `core/primitives/sizes.h`) yields the
unreachability of cond 0 at lines 346 and 401. Cond 1's unreachability
is purely mathematical — independent of any constant — and falls out
of usize arithmetic alone, so WP does not need a specific discharge
for it. The same DO-178C disposition applies: the source-level
defense-in-depth code is preserved (the overflow guards document the
contract's safety boundary and keep the implementation robust against
future invariant relaxations) while the verification framework
provides the unreachability evidence the testing framework cannot.
See MCDC-003 in `docs/deviations.md` for the formal closure record.

pool.h's MC/DC ceiling at 91.2% (62/68) and the MCDC-004 closure are
the fourth instance of the same cross-stream pattern. gcov reports 6
`!pool->arena` defensive subconditions as uncovered; WP discharges them
as unreachable under `pool_invariant` (which entails
`arena_invariant(pool->arena)`), placing them in its `Unreachable`
count rather than the residual list. The line-309 reachable gap pool.h's
audit uncovered — `arena_alloc` returning NULL after pool_init's coarse
`arena_remaining` guard passes, because `arena_remaining` returns raw
`capacity - offset` without the alignment pad — was a genuine test gap,
not an unreachability, and was closed by a targeted boundary test
(`test_init_arena_alloc_fails_after_guard`, CI #974) rather than
documented as a deviation. See MCDC-004 in `docs/deviations.md` for the
formal closure record and the full reachable-gap closure history.

region.h's MC/DC ceiling at 95.5% (21/22) and the MCDC-005 closure are
the fifth instance of the same cross-stream pattern, with one wrinkle
worth stating explicitly. gcov reports the single `!h->fn` FALSE branch
of region_end's hook guard (line 496) as uncovered. Its unreachability
rests not on an ACSL *type invariant* — as MCDC-002/003/004 do via
`bytes_invariant` / `arena_invariant` / `pool_invariant` — but on the
register/dispatch *runtime invariant*: `region_register` enforces
`fn != NULL` as a precondition and increments `num_hooks` only after
storing a non-NULL `fn`, and region_end's loop visits only filled slots
`[0, num_hooks)`, so every dispatched slot has a non-NULL `fn`. The
evidence shape is identical (gcov measures source-level uncoverage; the
property establishes the branch dead), but the source of the guarantee
is the API's construction discipline rather than a named predicate — so
an auditor should not expect a "region_invariant discharges this branch"
claim, because the guarantee is structural, not predicate-borne.
Separately, region_end *does* carry WP residuals (VERIFY-011 category 1,
the 19 opaque-hook-dispatch goals), but those are on the indirect-call
obligations, a distinct concern from this guard branch — the guard
branch is a structural defensive outcome, not a WP residual. See
MCDC-005 in `docs/deviations.md` for the formal closure record.

> **Correction (2026-10-20, VERIFY-039 G20).** The runtime invariant does not
> hold for every admitted call: no clause states that every slot below the
> count holds a hook, and a hook may leave a slot below its own with a null
> `fn`, as one that re-opens its own `Region` does. Calls that each meet their
> contracts reach the false side (`tools/probes/verify-039/p_region_arena.c`,
> its fifth and sixth cases), and they stay within the contracts since G20's
> repair. No stream establishes the branch dead; 21/22 is the tests' ceiling,
> and MCDC-005 is not an instance of the complement. `region_end`'s WP
> residuals are five since 642ad8a, not 19; region.h's sixth is
> `region_begin`'s.

option_cover.c's MC/DC ceiling at 96.7% (29/30) and the MCDC-006 closure
are the sixth instance of the cross-stream pattern, and the first on a
Shape-B (macro-templated) module measured through a cover TU. gcov
reports the single `!o.has_value` FALSE branch of `option_int_expect` as
uncovered. Its unreachability rests not on a *type invariant* — option
has no `option_invariant`, and the by-value `{has_value, value}` tagged
struct admits no malformed state to guard against — but on the
**contract-violation discipline**: `expect`'s absent-path is a panic,
deliberately unexercised under `-DCANON_NO_REQUIRE`. WP cross-confirms
from the proof side, reporting `expect`'s handler call as a
non-terminating recursive call that "must be unreachable" (VERIFY-014).
The evidence shape is identical to MCDC-002 through MCDC-005 (gcov
measures source-level uncoverage; a separate stream establishes the
branch dead), but the source of the guarantee is the panic handler's
non-termination, not a named predicate or a construction invariant — so
an auditor should not expect an invariant-discharge claim. This is the
same family as MCDC-001's `contract.h 0/2` artifact, here surfaced
inside a generated combinator function. See MCDC-006 in
`docs/deviations.md` for the formal closure record.

memory.h does not extend the MCDC-002 list because its bytes_t/cbytes_t
variants inherit slice.h's `bytes_invariant` — the analogous `!ptr`
defensive branches are discharged by the inherited invariant rather
than introducing new public-API-unreachable code paths. arena.h's
MCDC-003, pool.h's MCDC-004, and region.h's MCDC-005 are each a
*different* unreachability shape than slice.h's MCDC-002 (overflow-guard
subconditions; a `!pool->arena` arena-validity disjunct; and a `!h->fn`
hook-slot guard, respectively, vs. slice.h's `!ptr` defensive branches),
but all share the same cross-stream evidence pattern (gcov measures
source, the proof establishes unreachability). With the core/ layer
complete, option's MCDC-006 is the first semantics/-layer and first
Shape-B entry, carrying a sixth unreachability shape (a generated
panic/contract-violation branch). The remaining headers that introduce
their own public {ptr, len} types or analogous unreachable defensive
code live in data/ and util/ — stringbuf.h remains the next candidate
(MCDC-002 lists it provisionally at 74.2%). result's audit (MCDC-007)
followed as the second Shape-B entry and the first **clean** one: no
unreachable outcome exists, because result's `require_msg`-only panic
surface vanishes under `-DCANON_NO_REQUIRE` — so unlike MCDC-002
through MCDC-006 there is no branch for a second stream to establish
dead. Its cross-stream content is instead the alignment of the measured
set with the proof set (28 measured outcomes, no panic branches; WP's
run has no handler-call goals of result's own), plus the runtime
execution of every union read under its matching `is_ok` guard as
operational support for VERIFY-015's union-model hypothesis. The
remaining Shape-B cover TUs (deque, fold — vec's landed as MCDC-010)
follow the same pattern; MCDC-007's forward note sets their audit
expectations — a module's panic-surface routing determines whether it
lands as a ceiling entry (MCDC-006's shape) or a clean audit
(MCDC-007's shape), and each still gets its own per-module MCDC
analysis. vec's MCDC-010 refined the taxonomy: a require_msg-only
panic surface guarantees no *panic-branch* ceiling, but infeasible
and environmental outcomes can still produce one.

borrow.h's MCDC-008 is the seventh closure entry and the first in
semantics/ on an in-place-annotated header. Its unreachability shape is
MCDC-002's nearest relative — a `ptr == NULL` disjunct dead under a
slice.h type invariant (`cbytes_invariant`, here guarding
`borrowed_bytes_eq`'s compare path rather than a slicing entry) — but
its closure mechanics are new in two ways. First, the proof-side
evidence is a **named in-body assertion** (`dead_by_invariant:
\false`) that WP discharges directly, rather than unreachability
inferred from invariant-preservation proofs: the closure is a single
goal the proof stream checks by name every run. Second, the closure
therefore has a regression detector in **both** streams — the coverage
job's per-line debug step (measurement) and the frama-c-borrow
wrapper's proved-set check (proof) — where prior entries had only the
gcov-side detector. gcov still measures 38/40 because it instruments
the source rather than the proof; the complementary-evidence pattern
is unchanged. The same commit-pair also demonstrates the inverse
disposition cleanly: borrow.h's three `_get(NULL)` defensive outcomes
were *closed by tests* (CANON_NO_REQUIRE-gated, CI #1106) because the
coverage build is precisely the configuration where those branches are
the shipped behavior — reachable-by-design branches get tests,
invariant-dead branches get proofs. See MCDC-008 in
`docs/deviations.md` for the formal closure record.

diag.h's MCDC-009 is the eighth closure entry, the second carried by a
named in-body assertion, and the first whose two open outcomes carry
**different dispositions**. Outcome 1 (the diag_push overflow clamp)
extends MCDC-008's mechanics — `dead_by_invariant_clamp: \false`
discharged directly by WP, detectors in both streams (the coverage
job's per-line diag.h debug step and the frama-c-diag wrapper's
proved-set check, enforced as of #1135) — with a proof that is itself
informative: on the overflow path the contradiction depends on
`d->depth` surviving the byte-level memmove, so the discharged goal
demonstrates exactly where the Typed+Cast byte-view gap ends (depth
framing holds) while the frame-content goals at the same call site
remain VERIFY-017 residuals. Outcome 2 (diag_render's `n < 0`
encoding-error skip) opens a **new disposition flavor**:
libc-environmental unreachability, resting on the stdio
implementation's behavior rather than any diag invariant — no WP goal
can ever retire it, so it is a permanent documented residual, and it
is the measurement-stream citation of the same hosted-libc assumption
VERIFY-017's trusted snprintf axiom makes in the proof stream (one
assumption, two records, each pointing at the other). Future
ceiling-family entries should classify against three shapes, not two:
test-closable, invariant-dead (proof-closable), and environmental
(permanent). See MCDC-009 in `docs/deviations.md` for the formal
record, including the denominator-growth history and the two defects
the gap closure surfaced.

vec's MCDC-010 is the ninth closure entry, the third on a Shape-B
cover TU, and the first whose proof-side corroboration is a
**branch-complete function proof** rather than a named assertion or
an invariant-preservation inference: `vec_int_alloc` and
`vec_int_arena_alloc` carry zero unproved branch goals in the
VERIFY-018 baseline, formally establishing the `!checked_mul` true
outcomes (U1/U2) dead under the preceding capacity guard — the same
branches gcov measures uncovered. The disposition is
guard-redundancy infeasibility (proof-closable in MCDC-009's
three-shape classification), with an upstream option recorded: drop
one of the two redundant guards and the rows convert to ordinary
covered outcomes. U3 (heap `!buf`) joins MCDC-009 outcome 2's
environmental family in a heap-OOM flavor, with in-measurement
contrast evidence: the arena analogue's `!buf` TRUE leg is covered
deterministically, so the exclusion is demonstrably about heap
non-determinism, not condition shape. MCDC-010 also completes the
Shape-B attribution-variant set (option: cover TU direct; result:
driver header; vec: cover TU direct with the facade views measured
alongside) and cuts the reverse cross-stream link for the first time:
VERIFY-018's category (g) — fill's 24 macro-body-loop goals,
unprovable by construction — cites the coverage stream as its
*primary* evidence, all three fill legs exercised. See MCDC-010 in
`docs/deviations.md` for the formal record.

> **Correction (2026-10-20, VERIFY-039 batch 1).** The fill goals are true and
> unproved because the loop carries no annotation, not unprovable by
> construction: under `-CC` an annotation would attach (VERIFY-025). The
> coverage stream is still the evidence that the three legs run.

> **Note (2026-10-22, VERIFY-040 round 3).** Since a95276e the loop carries an
> annotation, which `frama-c-vec`'s `-C` strips and the -CC units read: in
> `frama-c-vec` the fill goals stay unproved, and the coverage stream is still
> their evidence there.

### History

| Date       | Commit  | CI Run | Version | Lines  | Functions | Branches | MC/DC  | Notes                                                                    |
|------------|---------|--------|---------|--------|-----------|----------|--------|--------------------------------------------------------------------------|
| 2026-04-07 | 669d6a7 | #668   | v1.3.0  | 95.9%  | 99.6%     | 74.3%    | —      | Baseline — branch coverage only                                         |
| 2026-04-07 | 0a22f76 | #677   | v1.3.0  | 95.9%  | 99.6%     | 74.3%    | 74.3%  | First MC/DC measurement (GCC 14.2.0)                                    |
| 2026-04-14 | 24c69cc | #739   | v1.3.0  | 95.5%  | 99.6%     | 83.9%    | 83.1%  | CANON_NO_REQUIRE + CANON_CHECKED_FORCE_FALLBACK flags added             |
| 2026-04-17 | 972eb6c | #743   | v1.3.0  | 95.5%  | 99.6%     | 84.0%    | 83.1%  | checked_mul_isize refactor; checked.h → 100% MC/DC; WP artifact upload  |
| 2026-04-17 | 7efd1c7 | #752   | v1.3.0  | 95.6%  | 99.6%     | 84.2%    | 83.3%  | bits.h ACSL contracts; WP 746/761; CANON_BITS_FORCE_FALLBACK added       |
| 2026-04-18 | 2f33389 | #761   | v1.3.0  | 95.6%  | 99.6%     | 84.2%    | 83.3%  | compare.h ACSL contracts; WP 208/208 (100%); Typed+Cast model            |
| 2026-04-23 | debb202 | #795   | v1.3.0  | 96.1%  | 99.6%     | 84.3%    | 83.5%  | ptr.h ACSL contracts; WP 1729/1739; triple-prover with CVC5 1.2.1        |
| 2026-04-27 | c3df659 | #804   | v1.3.0  | 95.7%  | 99.6%     | 84.6%    | 83.8%  | checked.h div/mod added (12 functions); WP 1753/1755; 100% MC/DC held. ptr.h CI step now reports 1943/1953 (full-run figure including checked.h substrate); ptr.h's own baseline 1729/1739 unchanged. |
| 2026-05-02 | 1e0d0fe | #821   | v1.3.0  | 95.7%  | 99.6%     | 85.2%    | 84.5%  | slice.h: ACSL contracts + new branch-isolation tests for MCDC-002 closure (+9 branches, +11 MCDC outcomes covered with no denominator growth — same code, more tests); MC/DC 93.1% ceiling (MCDC-002); WP 367/390 (VERIFY-007); MCDC-002 WP-discharged |
| 2026-05-09 | b3e668b | #841   | v1.3.0  | 95.7%  | 99.6%     | 85.5%    | 84.8%  | memory.h: Phase 0 tests + Phase 1 refactor (mem_alloc_array_checked) at 4baf5c6 (CI #840), then ACSL contracts + WP enforcement YAML at b3e668b (CI #841); WP 2805/2862 (VERIFY-008); 88.3% MC/DC; 31 inherited + 26 own residuals. |
| 2026-05-24 | f53bddb | #962   | v1.3.0  | 95.6%  | 99.6%     | 85.9%    | 85.3%  | arena.h: ACSL contracts + WP enforcement YAML; WP 3369/3472 (VERIFY-009); MC/DC 90.6% ceiling (MCDC-003); 57 inherited (memory.h's full residual surface) + 46 own (8 ptr_span call-sites + 26 fits/does_not_fit arithmetic chain + 10 wrapper delegation + 2 free_bytes helpers). test_try_alloc_aligned_failure closed the line 510 compound-return gap (+1 MC/DC outcome, +1 branch covered). Composable-verification thesis confirmed at third composition layer: arena.h inherits memory.h's full 57-goal residual surface byte-identically. |
| 2026-05-29 | 98de378 | #974   | v1.3.0  | 95.6%  | 99.6%     | 86.6%    | 86.1%  | pool.h: ACSL contracts + WP enforcement (WP 3775/3902, VERIFY-010; 103 inherited = arena.h's full residual surface + 24 own across cats 2a/2b/2c/2d), first two-hop transitive include; MC/DC 91.2% ceiling (MCDC-004, 6 `!pool->arena` outcomes unreachable under pool_invariant). Gap-closure: four wave-1 tests (b2644ba/#972) 55→61/68; test_init_arena_alloc_fails_after_guard (98de378/#974) closed the line-309 reachable gap 61→62/68 (gcov confirms L309 2/2). Project MC/DC 1401→1413 of 1642, branches 1437→1448 of 1672. Composable-verification thesis confirmed at fourth composition layer; 103:24 inherited:own ratio. |
| 2026-06-06 | c9172fc | #992   | v1.3.0  | 95.6%  | 99.6%     | 86.6%    | 86.1%  | region.h: ACSL contracts + WP (report-only) at 120s/split; WP 3517/3643 (VERIFY-011; 103 inherited = arena.h's full residual surface + 23 own: 19 region_end opaque-hook-dispatch + 4 region_invariant composition), first 120s/split completion, enforcement deferred pending count stability. MC/DC 95.5% (21/22) ceiling (MCDC-005, the `!h->fn` guard branch unreachable). region.h's coverage was already in the aggregate (Phase 1 substrate); this records its documented MCDC entry. core/ layer verification complete. Composable-verification thesis confirmed at fifth composition layer. |
| 2026-06-13 | b78768e | #1022  | v1.3.0  | 95.6%  | 99.6%     | 86.6%    | 86.1%  | VERIFY-012: contract-strengthening pass closing 50 enforced unproved goals across five verified headers by ACSL precondition alone — zero executable change. Stated `\initialized` as an input precondition where WP can discharge it (6 requires in memory.h, 4 in slice.h), closing 8 slice + 6 memory own goals and their downstream inherited copies: slice 23→15, memory 57→43, arena 103→89, pool 127→113, region 126→112; project 18269→18333 proved, 463→399 unproved. Falsifies VERIFY-008's earlier "strengthening memory.h's predicates would produce no improvement" (corrected in place). `\dangling`/`\fresh`/`\freeable` remain WP-blocked in Frama-C 29 (Blanchard). All five exact-count CI wrappers re-enforced; region.h promoted from report-only to enforced (residual set name-stable across the closure). No coverage/MC/DC change (closures touched no branches). |
| 2026-06-20 | ca9732d | #1036  | v1.3.0  | 95.6%  | 99.6%     | 86.6%    | 86.1%  | error.h: first semantics/ header verified. ACSL contracts + WP enforcement (65/65, VERIFY-013); default Typed model (no void* casts); 0 residuals — first clean header since compare.h. Calibration baseline for the semantics/ layer. No coverage change (error.h trivially 100% MC/DC, already in aggregate). |
| 2026-06-27 | 93bb107 | #1072  | v1.3.0  | 95.7%  | 99.5%     | 86.6%    | 86.2%  | option: first Shape-B module covered via the vmacros cover-TU pattern (`option_cover.c`, `CANON_OPTION(int)` instantiated outside `test/`). MC/DC 96.7% (29/30) ceiling (MCDC-006, the `expect` panic-on-absent guard unreachable, cross-confirmed by WP). WP driver enforced 189/223 (VERIFY-014, #1067; report-only first at #1065). The cover TU enters the aggregate: project MC/DC 86.1% → 86.2% (1443/1674), branches 86.6% (1459/1684), functions 99.6% → 99.5% (546/549, the one new uncovered function being the `is_positive` cover-driver helper), lines 95.7% (2268/2371). option_cover.c contributes 29/30 at the file level (26 generated `option_int_*` conditions + 4 driver-scaffolding conditions). First vmacros driver + cover TU to land; Shape-B attribution pattern confirmed. |
| 2026-07-03 | b528515 | #1089  | v1.3.0  | 95.8%  | 99.5%     | 86.7%    | 86.4%  | result: second Shape-B module via the vmacros pattern (`result_verify.h` driver + `result_cover.c` cover TU; `CANON_RESULT(int, VErr)`, first union-typed module). WP driver enforced 185/215 (VERIFY-015, #1090 at 6516ae5; report-only first at #1089): 2 inherited (contract.h handler, definition-presence only — require_msg panic surface fully compiled out) + 28 own fn-pointer-dispatch (map/map_err 6 each, and_then/or_else 4 each, eq 8 with one rte_function_pointer goal per pointer); all union-member postconditions proved under the VERIFY-015 union-model standing hypothesis ([wp:union] warnings expected). MC/DC 100% (28/28) — first clean Shape-B audit (MCDC-007), no MCDC-006-style ceiling; generated conditions attributed to the driver header result_verify.h (22/22) with scaffolding in result_cover.c (6/6) — attribution finding recorded in MCDC-007 with option's wording flagged for re-audit. Per-module attribution check confirmed (result_test.c owns all 256 test-measured outcomes). Aggregate MC/DC 86.2% → 86.4% (1471/1702). |
| 2026-07-05 | a76202d → 262a503 | #1106 → #1110 | v1.3.0  | 95.8%  | 99.5%     | 86.9%    | 86.6%  | borrow.h — MC/DC ceiling + WP verification (MCDC-008, VERIFY-016), both streams in one arc. **Measurement (a76202d/#1106)**: three CANON_NO_REQUIRE-gated `_get(NULL)` tests close the defensive-branch outcomes (35/40 → 38/40, 95.0%); the 2 remaining outcomes are `borrowed_bytes_eq`'s one-NULL guard (MCDC-008 measurement half; gcov dump confirms line 758 conds 0/1 true, guard body `#####`); per-line MC/DC debug step for borrow.h added to the coverage job as the measurement-stream regression detector; aggregate MC/DC 86.4% → 86.6% (1474/1702), branches 86.7% → 86.9% (1472/1694). **Proof (262a503/#1110)**: ACSL contracts + WP (VERIFY-016) — fourth semantics/ module, second verified in place; 24 non-macro functions in place, DEFINE_BORROWED_SLICE parked per docs/vmacros.md (the slice.h/DEFINE_SLICE structure, first in semantics/), Typed+Cast, verified config CANON_LIFETIME off (OWN-001 §7). WP 2433/2452, exactly 19 unproved: 17 inherited (slice.h's full 15 + checked.h's 2, byte-identical; composability confirmation #6, smallest inherited surface since memory.h) + 2 own memcmp danglingness at the header's only libc call — no new residual class (first since error.h). Round 1 report-only at 383bf9f/#1109 (27 unproved; 8 call-site chaining goals closed by aligning four contracts to slice.h's real clauses, zero executable change). `dead_by_invariant` named assert proved — MCDC-008 cross-stream closure complete (first named-assert closure; detectors in both streams). Enforced as of #1111. No coverage change from the proof half (ACSL comments touch no branches). |
| 2026-07-08 | 1965b23 | #1135  | v1.3.0  | 96.1%  | 99.5%     | 87.7%    | 87.5%  | diag.h: MC/DC ceiling + ACSL contracts + WP enforced (VERIFY-017, MCDC-009) — fifth semantics/ module, third verified in place; **semantics/ layer complete**. Measurement stream (baselined at 197ef8e/#1122): render gap-closure arc #1118–#1120 grew the denominator 46 → 86 (diag_render/diag_render_frame were uncalled and invisible to gcov) and surfaced two pre-verification defects, both fixed (NULL-guard snprintf UB; -Werror=format-truncation on the documented truncation path); ceiling 84/86 (97.67%) pinned at #1120 (93fa22c); per-line diag.h debug step added as the measurement-stream detector; aggregate MC/DC 86.6% → 87.5% (1524/1742), branches 86.9% → 87.7% (1520/1734), lines 95.8% → 96.1% (2366/2461), functions 574/577. Proof stream: WP 3050/3060, exactly 10 unproved — 2 inherited (contract.h handler pair; smallest inherited surface of any residual-carrying header, composability confirmation #7) + 8 own libc byte-view goals at the memset/memmove sites — no new residual class. Typed+Cast originated by diag.h's own casts; first documented trusted stdio axioms (`-variadic-no-translation`; format-nonnull + conditional termination ensures sharing MCDC-009 outcome 2's hosted-libc assumption). Chronology: report-only d8566d5/#1132 (300s, 59), 1597a51/#1133 (120s, 59 name-stable — refuting time-starvation), pinning bb269f9/#1134 (actions run 28967245082: 49 closed by trusted-axiom alignment, zero executable change, toolchain byte-identical); residual CLASSES predicted before the pinning run — inherited surface named exactly, own surface at class granularity only; 2 of the 10 pinned names were predicted in advance and one predicted class produced zero goals (corrected 2026-08-09, see the diag.h section above). `dead_by_invariant_clamp` named assert proved — MCDC-009 outcome-1 cross-stream closure (second named-assert closure; detectors in both streams). Enforced as of #1135. |
| 2026-07-12 | 5bfde5b → e663e2c | #1146 → #1154 | v1.3.0  | 96.4%  | 99.5%     | 87.8%    | 88.4%  | vec — MC/DC cover TU + WP driver through enforcement (MCDC-010, VERIFY-018), both streams in one arc; third Shape-B module, **first data/-layer module verified**, first driver on Typed+Cast. **Measurement (5bfde5b/#1146)**: `vmacros/coverage/vec_cover.c` lands (direct `DEFINE_VEC(static inline, int)` instantiation — third attribution variant: generated conditions attribute to the cover TU itself; 152 generated incl. 12 DEFINE_VEC_SLICE facade-view conditions + 6 scaffolding); 155/158 (98.10%) from the first run, the documented ceiling — U1/U2 (`!checked_mul` true in alloc/arena_alloc) guard-redundancy-infeasible and U3 (heap `!buf`) environmental, all three written down with dispositions before the run and confirmed exactly at block level; the arena `!buf` TRUE leg covered via deterministic exhaustion (the heap-vs-arena contrast evidence); Shape-B attribution check confirms the pattern (vec_test.c owns all 640 test-measured outcomes; vec_impl.h functions-but-no-conditions fingerprint = the Shape-A-drift tripwire); per-line + attribution debug steps added. Aggregate MC/DC 87.5% → 88.4% (1679/1900), branches 87.7% → 87.8% (1542/1756), lines 96.1% → 96.4% (2515/2610), functions 621/624. **Proof (driver arc #1144–#1152, enforced e663e2c/#1154)**: WP over `vmacros/vdrivers/vec_verify.h` via the DEFINE_VEC_STRUCTS/FUNCTIONS split (F3, landed before the driver — the split-patch-first checklist item). Chronology: run 1 1eeb58c/#1150 (4988/5350, 362 — spec-less composed callees, lesson R1: composition, not weaker specs), run 2 8a3bb1e/#1151 (5208/5413, 205 — inherited stabilized at 143 names), run 3 baseline 96dd41d/#1152 (5184/5380, exactly 196: 193 Timeout + 3 Unknown + 0 Failed; delegate narrowing closed 9 own goals 62 → 53; two retry-variance candidates failed a third consecutive run and pinned). 196 = 143 inherited model-variant re-emissions (arena 46, option 32, result 22, memory 20, slice-libc 13, ptr 3, checked/align 5, contract 2) + 53 own: (e) 2 allocation-model, (d) 5 element-transfer (frame-only memcopy/memmove), (g) 24 fill macro-body-loop (unprovable by construction; MC/DC primary evidence; deque's shift loops pre-classified), (h) 22 Typed+Cast bridging; zero own fn-pointer goals (first module without OWN-003). U1/U2 WP-corroborated: alloc/arena_alloc prove branch-complete. Enforced (pinned `5184 / 5380` + zero-Failed + exact 196 + by-name roll-call = set equality) green first try at #1154 while prover attribution, +14 source lines, and roll-call order all shifted — name-only matching validated empirically; set name-identical three consecutive runs. Runtime ~2h50m, timeout-dominated (every proving goal ≤332 ms); -wp-cache evaluated and rejected; 120 s timeout retained campaign-wide; job `timeout-minutes: 240`. Findings: F3 landed; F1 (append_array overlap doc) and F2 (slice_init NULL+0 one-token guard; cover-TU exclusion in force) owed upstream. **Correction (2026-07-16, docs-only)**: byte-level diffs of the frozen #1154 artifacts (wp-proof-arena/-option/-result/-vec) falsified two interpretive claims in this entry as first written — (1) the "model-variant re-emissions" reading: the checked/align five are the pinned home residuals of checked.h/ptr.h, the 89-goal core arm is **byte-identical** to arena.h's list (fragment indices and Timeout/Unknown sub-verdicts reproduced), the option arm byte-identical mod the typed_→typed_cast_ prefix (34/34) — **no verdict flip anywhere in the unit**; (2) the 143:53 inherited:own split: result(Bool, Error) is a **fresh instantiation** (VERIFY-015 verifies (int, VErr)) — reclassified 121 inherited + 75 subject-side; the fresh instance reproduces the family's home profile 20/20 at clause-family granularity, drops 8 never-emitted assigns goals, adds 2 union get_* mem-access goals (attribution open, F4). Pinned 196-name baseline, gates, and counts unchanged; superseded text retained verbatim in VERIFY-018's Correction note; instantiation-identity rule added to docs/vmacros.md (deque drivers to pre-register inheritance vs. fresh arms). No re-run required — only the artifacts the enforcement discipline preserves. |
| 2026-07-25 | 6e7d50c → 023019b | #1187 → #1189 | v1.3.0  | 96.4%  | 99.5%     | 87.8%    | 88.3%  | MISRA C:2012 cleanup campaign, phase 1 (Commits 1–9c) — and the first **measurement-surface** correction of the campaign. The rule-17.8 sweep (Commit 9, 36 sites) replaced six `if`-clamps with ternary initializers; three of them are min/max-shaped, which GCC gimplifies to branchless `MIN_EXPR` at every optimization level including the -O0 coverage build. Those expressions emit neither a branch nor a condition record, so the aggregate fell **MC/DC 88.4% → 88.3% (1679/1900 → 1671/1892) and branches 1542/1756 → 1534/1748** with **zero coverage lost** — every removed outcome was fully covered (2/2) before the fold, and every missed-set is byte-identical (MCDC-002's four, MCDC-008's two, priority_queue's fifteen). Found by a docs-vs-run audit after the documented figures stopped matching the job output, then localised by four-snapshot local replication and per-line `gcov-14 --conditions --json-format` diffs. Standing rule recorded as the MCDC-001 instrumentation-surface addendum: a min/max-shaped fold is a measurement-surface change, not a coverage change, and must be verified with a pre/post per-line condition diff. Lines 2515/2610 → 2524/2619 (the sweep's net instrumented-line delta). WP: Commit 9's parameter local-copies moved eight goal surfaces (bits −4 from the rotation compound-assignments; slice +4 clamp-fold guarded-initializer pairs, inherited through memory/arena/pool/region/vec; borrow +6), ratcheted in the acknowledged Commit 9b with residual sets name-stable and zero Failed. misra 1672 → 152. |
| 2026-07-30 | a21a4ff → 1c54f0c | #1202  | v1.3.0  | 96.3%  | 99.5%     | 87.6%    | 88.0%  | API-001 const-correctness (Commit 16/16b) — a **defect found by the MISRA campaign**, not a cleanup. Rule 11.8 identified ten accessors across arena, pool, bitset, priority_queue and stringbuf that accepted a `const` pointer and returned mutable access to the object's storage; a caller holding only a `const Arena*` could obtain a writable `bytes_t` and mutate the arena, demonstrated by writing 0xEE through a const parameter under `-Wall -Wextra -Wpedantic`. `pool_get` was starkest, returning a raw `void*` from a `const Pool*` although `pool_get_const` already existed. Fixed by the convention `slice.h`/`array.h` already used — `X_as_bytes(X*) → bytes_t`, `X_as_cbytes(const X*) → cbytes_t` — which removes the qualifier cast entirely, so **rule 11.8 clears by fix with zero suppressions**; nine `_cbytes` twins added, each carrying its mutable twin's ACSL contract. Guarded by `test/integration/const_correctness_test.c`, which fails to compile on the parent commit. **Coverage**: the new guards are new conditions — MC/DC **1671/1892 → 1692/1922** and branches **1534/1748 → 1557/1778**, both deltas (+30 total; +21 and +23 hit) reconciling exactly to the five changed files (arena 58/64 → 59/66, pool 62/68 → 68/78, bitset 106/122 → 109/126, priority_queue 57/72 → 62/78, stringbuf 95/128 → 101/136); no untouched file moved, which confirmed that excluding the two `test/integration/` compile-time guards from the coverage RUN had closed the max-per-file aggregation artifact Commit 15 introduced unnoticed. The **line** column (2524/2619 → 2566/2665) is NOT solely this commit's: it was last measured at Commit 9c and also absorbs Commits 10–15 (compare.h declarator splits +12, log.h's removed `canon_bool_` wrappers −10, str_split's loop restructure +4, others). arena's one new uncovered outcome is a genuine gap, not a ceiling item, and is kept out of MCDC-003's provably-unexecutable six; pool's four are marked **provisional** in MCDC-004 — inferred from guard structure and the +6/+10 split, not from a per-outcome gcov audit, so no new ceiling is published. **WP**: unlike Commit 9b this was not scalar-only drift — the unproved set grew by 12, every one the const twin of an already-documented residual (`*_cbytes_call_cbytes_from_requires` timing out on exactly the obligation its `*_bytes_call_bytes_from_requires` twin does); four pins ratcheted (arena 3430/3521, pool 3884/4003, region 3578/3692, vec 5231/5429) with twelve CHECKS roll-call entries added and zero Failed. Campaign phase 2 (Commits 10–16) also re-baselined the misra analysis surface itself (MISRA-SCAN-001: template fragments are not translation units, −10 findings, include-graph reachability proving no analysis loss) and found a second real defect — eleven public header pairs that could not be compiled together (Commit 15, guarded by `header_combination_test`). misra 152 → 53, eighteen rules held at zero (fourteen by fix, four by documented deviation: MISRA-DEV-014..017). | |
| 2026-08-15 | 1f5549b → dbf31c3 | #1225 → #1240 | v1.3.0  | 96.4%  | 99.5%     | 87.7%    | 88.5%  | deque — MC/DC cover TU + WP driver through enforcement (MCDC-011, VERIFY-019, VERIFY-019-M), both streams in one arc; **fourth** Shape-B module, second data/-layer module, first data/-layer driver on plain **Typed**. **Split first (1f5549b/#1225)**: `DEFINE_DEQUE_STRUCTS`/`_FUNCTIONS` landed before the driver was drafted — VERIFY-018 F3's standing checklist item — with the expansion verified byte-identical to the pre-split macro across four linkage/type combinations and the one-instantiation-per-TU rule added to `deque_defn.h`. **Measurement (MCDC-011)**: `vmacros/coverage/deque_cover.c` reaches **82/82 (100.00%) with zero justification rows** — the first *large* clean cover TU (result_cover's 100% is over 6 outcomes). Denominator pre-counted statically off the preprocessed expansion (39 generated conditions / 78 outcomes + 2 scaffolding = 41/82) and matched on every run. Run 0 (#1231) measured 79/82; all three misses were **state-tracking errors in the cover TU**, not properties of deque — two `tail == 0` FALSE legs that the file's own comments wrongly claimed to drive (capacity 4, tail 3 → the `push_back` wraps tail back to 0), and a fill loop that never entered because `d` was already 4/4 — each closed by finding the driving input exactly as the pre-registered disposition required, with the stale comments corrected in place rather than deleted. Shape B **confirmed** by attribution (`deque_impl.h`: functions and lines, "No conditions", under both `deque_test.c` and `deque_cover.c`; Shape-A-drift tripwire silent), on the coverage stream's evidence alone — the WP run does not test attribution. Aggregate MC/DC 88.0% → 88.5% (1692/1922 → 1774/2004 — the clean 82/82 cover TU adds 82 to numerator and denominator alike; **corrected 2026-08-21**, this entry as first written read "88.4% → 88.5%", the 88.4% being the vec row's figure two entries above rather than the API-001 row's 88.0% immediately above). **Proof (VERIFY-019, #1234 → enforced #1238, re-confirmed #1239–#1240)**: WP over `vmacros/vdrivers/deque_verify.h`, `-wp-model Typed`. 1601/1668, exactly **67** unproved, **0 Failed/Invalid/Stepout**: 2 handler + 32 option (inheritance, zero `typed_cast_` prefixed) + 28 fresh result(Bool, Error) (full home contract set attached — the instantiation-identity rule's first option, where vec took the second) + 5 own (swap cluster only) + **0 core substrate**. The zero is the entry's headline: vec inherited 91 core goals byte-identically from arena.h; deque's closure contains none of those headers, making it **the first module whose inherited surface is SMALLER than its predecessor's** — composability confirmed in the converse direction to every prior confirmation. Class (g) macro-body-loop, forward-flagged for deque by VERIFY-018, **withdrawn before the first run**: a ring shifts nothing and `deque_impl.h` contains exactly one `while`, the contract idiom's `do{}while(0)`; the enforced job gates against any loop goal ever appearing. ARM D predicted 0 own residuals and was **refuted at run 0** (9), then diagnosed: 4 were a missing default `assigns` on the pop_*/peek_* callees (a driver-drafting error, fixed by adopting `vec_int_pop`'s shape; not returned since) and 5 the swap cluster — while the modular-arithmetic candidate did **not** fire, so the ring's `% capacity` sites and `remaining`'s unguarded `capacity - size` canary proved on the strength of `size <= capacity` alone. A prediction-bookkeeping error is recorded honestly: #1234's "TOTAL 67/67" matched by **cancellation** (arms summed 69 against a total of 67, two equal and opposite errors), corrected at #1237, and the job now exits before invoking WP if the arm predictions do not sum to the total. **VERIFY-019-M**: `f4-control.yml` (manual, gates nothing) ran the unmodified driver under Typed+Cast twice — same 1601/1668, same Qed 1239 / solver 277 / terminating 38 / unreachable 47 / residual 67, and the 67 names **set-identical modulo the `typed_`→`typed_cast_` prefix**. Seven runs, two models, one distinct decomposition; solver attribution ranged Alt-Ergo 228–244, CVC5 16–30, Z3 17–24 while nothing structural moved — *which goals need a solver at all is invariant; which solver reaches them first is scheduling*, the clearest justification yet for pooling Timeout with Unknown, and the model-axis analogue of arena-32's width-axis result. That control also **closed VERIFY-018 F4**: with contracts held identical and the instrument verified changed (67 cast-prefixed / 0 plain), the memory model is eliminated and the `get_ok`/`get_err` pair is a **contract-surface** effect of the full home set's `requires \valid(out)` — the last two goals in the 30,127-goal dataset without a pinned class, now pinned and **removable**. Confirming fix (adding the clause to `vec_verify.h`, expected 198 → 196) queued as its own ratchet arc, deliberately not bundled here. Runtime ~52 min; deque is not the workflow's long pole. Findings owed upstream: F1 (peek_*/pop_* NULL-guard asymmetry under `-DCANON_NO_REQUIRE`) and F2 (a NULL deque answers true to both `is_empty` and `is_full`), both comment-only. |
| 2026-08-17 | 5b45aeb → ca909c7 | #1243 → #1245 | v1.3.0  | —      | —         | —        | —      | `lifetime.h`: token generation made race-free, and eleven private copies of the generator consolidated into one `canon_lifetime_next_id_` with a four-level atomic ladder (C11 `_Atomic` → GCC/Clang `__atomic` → MSVC `_InterlockedIncrement64` → non-atomic fallback), `CANON_LIFETIME_ATOMIC_LEVEL_` defined on **every** path including the fallback (the #1244 → #1245 fix). Two of the eleven superseded copies carried `assigns \nothing`, which is **false** — the function writes its counter — and the falsehood survived unnoticed because no verified configuration ever translated it; the replacement deliberately carries no ACSL contract at all, on the argument that another unchecked annotation would repeat the error. Deviation MISRA-DEV-018 (rule 1.2, compiler atomic intrinsics, 2 sites); concurrency contract in `docs/thread-safety.md`. No proof or coverage surface change — the block sits inside `CANON_LIFETIME_DEBUG`, off in every WP and coverage configuration, which is why the full run at #1245 held every pin. Recorded here because it moves `lifetime.h`'s N/A disposition from "no functions to verify" to "one function, excluded by configuration". |
| 2026-08-18 | c427548 → 43a46b1 | #1246 → #1247 | v1.3.0  | —      | —         | —        | —      | vec F4 closure — **a goal removed, not reclassified**, and the last unpinned pair in the dataset eliminated. VERIFY-019-M had already closed VERIFY-018 F4 by *elimination*: with contracts held identical and the memory model verified changed, the `get_ok`/`get_err` pair had to be a contract-surface effect. This arc **demonstrates** it. `vec_verify.h` contracted 3 of the 17 emitted `result__Bool_Error_*` functions and `get_ok`/`get_err` were not among them, so nothing established `\valid(out)` and `-wp-rte`'s memory-access obligation for each union read had nothing to discharge it; contracting the two — shapes copied from `deque_verify.h`, no clause invented — removed **exactly** those two goals and nothing else. Measured at c427548 / #1246 (2h49m), a deliberately red run against the standing `5231 / 5429` + 198 pin per the job's rule that a goal flipping to Proved is a red run carrying good news; ratcheted at 43a46b1 / #1247 (3h08m) to `5271 / 5467` + 196 with the two `CHECKS` roll-call entries removed. Accounting closes with nothing unexplained: the two contracts add 38 goals of their own (each a `requires`, a default `assigns`, two behaviors, `complete`/`disjoint`), **all 38 prove**, and the two F4 goals flip — +38 total against +40 proved, −2 unproved. Zero Failed, Invalid or Stepout, so neither new contract is falsified by the implementation it describes. The pair was never a property of `result(Bool, Error)`, never a WP union-model artifact and not a memory-model emission: it was a precondition vec's driver could have stated and did not — **removable, not residual**. vec's fresh-result arm reads 20, not 22, from this commit; the 123-goal inherited arm and 91-goal core arm are untouched, the closure being subject-side only. No coverage change: `vec_verify.h` is a WP driver and is not in the coverage build. |
| 2026-08-27 | f42841c → 16d0f0b | #1249 → #1266 | v1.3.0  | 96.5%  | 99.5%     | 88.4%    | 89.2%  | bitset — MC/DC gap closure + in-place ACSL + WP driver through enforcement (MCDC-012, VERIFY-020), both streams in one arc; **fifth driver-verified module, third data/-layer module**, and the first verified with **in-place contracts behind a thin interposition driver** rather than a Shape-B driver (`vmacros/vdrivers/bitset_verify.h` contracts none of bitset's functions; it exists only to interpose a contracted `option_usize` ahead of the header's own instantiation). **Measurement (MCDC-012)**: 109/126 → **122/126** at ee884fd/#1253 (thirteen outcomes driven: eleven `!bs->words` TRUE legs from a `Bitset b = {0}` in `test_uninitialised_bitset`, plus `find_next(prev>=capacity)` and `bitset_and`'s tail loop), four justified J1–J4 (`(x < capacity) ? x : NPOS` FALSE legs in find_first/find_next×2/find_last, dead by the padding invariant, `diag.h`:293 precedent). Local GCC was 13, so the change was validated on branch-taken as a proxy and predicted exactly four remaining untaken branches at the four lines that became J1–J4; CI matched. **Proof (VERIFY-020, report-only #1249 → enforced #1260 at 158 → ratcheted #1265 to 163 → re-confirmed #1266)**: `4839 / 5002`, exactly **163** unproved, **0 Failed/Invalid/Stepout** — 2 handler + 32 option_usize (inheritance) + 58 core substrate + **71 own**, the smallest own-residual set of any driver-verified module (vec 196, pool 119, region 114, arena 91, deque 67). Three results carry the entry. **(1) F4, specification-strength inheritance** — a residual class new to the campaign: every prior ceiling was PROVER weakness, this one is UPSTREAM SPECIFICATION weakness. `bits_popcount`/`ctz`/`clz` are range-only by written decision, so `bitset_count` cannot claim `<= capacity`, `is_full` is capped transitively, and `find_*` cannot claim minimality — a cap exactly one word wide, named at that width rather than gestured at. **(2) A clause redundant for the LOGIC can be load-bearing for the PROVER, found twice.** E1 (#1254) deleted `capacity % 64 == 0 ||` from `bitset_pad` as a simplification and took the CI runner down twice — `% 64` bounds the shift exponent syntactically, `bitset_rem(bs)` requires deriving the bound first, so the term became `x / 2^k` with k free: memory blow-up, which `-wp-timeout` cannot bound. F5 (#1264) then deleted a precondition **verified redundant beforehand** (`bitset_mut` already implies `words != \null`) and cost five `assert_rte_mem_access` goals; `bitset_not` is the control — only that one line changed, one goal lost. The second discovery was made with the first written down 300 lines above the edit. **(3) F2, real undefined behaviour**, demonstrated rather than argued: reverting only the four guards gives UBSan `load of null pointer of type 'u64'` then an ASan SEGV, on an ordinary `Bitset b = {0}`. Findings: **F1 fixed** (f18e72c — `BITSET_WORD_COUNT` wraps above `USIZE_MAX-63`; `capacity == USIZE_MAX` gives `word_count == 0`, init succeeds silently, every later index guard becomes vacuous; realistic trigger is an upstream `n - 1` underflow, not an absurd literal; initial disposition "live design question" was wrong and the measurement is what changed it). **F2 fixed** (61e1312, five functions not four — `bitset_assign` delegates and was exposed transitively). **F3 fixed** (19febec, header self-containedness). **F5 fixed** (61e1312, a vacuous null behavior found by scanning all 32 contracts for the signature, not by reading). Three refuted hypotheses are recorded with the method error behind them — archaeology on straight-line goals instead of measuring — corrected by contracting one loop (`bitset_not`) and reading the result. Two contracts deliberately NOT written: the as_bytes byte-level `\valid` (6 goals, would push a byte obligation onto every caller) and dropping `\separated` on and/or/xor (would leave the result unspecified). MISRA held at 53 throughout, briefly 54 when F1's guard tripped rule 12.1 (explicit precedence) and parenthesised at fad155a. Fixing F2 also moved a clang-analyzer null-deref from a suppressed header location into the test file where it is reported — the finding was always reachable, the same shape as the MISRA per-line masking note. |
| 2026-09-02 | — | #1271 → #1275 | v1.3.0  | —      | —         | —        | 89.2%  | `lifetime.h` **enforced** (VERIFY-021): the token generator verified at ladder level 4 only, 4/4 with 0 unproved, name-identical at #1271/#1273/#1274, pinned at #1275. An instrument-integrity entry, not a module arc. MC/DC moved **down** to 1796/2014 (MCDC-013): `lifetime_test.c` compiles the generator into the coverage build and brings one platform-dead outcome into the denominator — the measurement got more honest, not less complete. Commit hash not recorded in this row; see VERIFY-021. |
| 2026-09-05 → 09-07 | d0b6f2c → 63d6705 | #1280 → #1290 | v1.3.0  | 96.7%  | 99.6%     | 89.3%    | 89.9%  | priority_queue — MC/DC gap closure + PQ-A + in-place ACSL + WP through enforcement (MCDC-014, VERIFY-022), both streams in one arc; **fourth data/-layer module** and the first data/-layer module verified **in place with no driver** (Shape A); its core operation calls a caller-supplied function pointer from inside its loops. **Coverage** (d0b6f2c, #1280): 62/78 → 82/82 by twelve test gaps — including the large-element swap path, which had **zero executions** and was first misread as a justification row before being corrected — then 82/82 → 81/82 when PQ-A renamed the six heap helpers internal and made the self-swap leg dead by construction (J1); aggregate 1796/2014 → 1816/2018 → **1815/2018**. PQ-A's exposure was demonstrated, not argued: a client `pq_swap(&q, 0, 4)` broke the heap invariant silently and left an outstanding borrow validating against changed contents — failure-open, the VERIFY-021 mode. **WP** (#1281 → #1290, Typed+Cast, 41 functions): own residuals 199 → 170 → 143 → 144 → 18 → 7 → 6 over eight commits; three consecutive count predictions refuted before the job switched to named residual classes. The comparator call was an information horizon (~99 residuals downstream of `pq->cmp`), closed by `pq_cmp_` with a `calls` clause over compare.h's 24 built-ins — a **verified configuration**, nothing trusted; caller-supplied comparators are outside the proof. **F-WRAP** found by the prover: child-index arithmetic unguarded for `capacity > 2^63−1`, now bounded in `pq_wf`. Pinned **4513/4584, 71 by name** (43 memory.h + 22 result + 6 own) at #1289, enforced #1290 name-identical. Of the 6 own, 5 are memory.h's `regions_overlap` stated by pointer order — **VERIFY-024 candidate**. Run 2 of this arc is what exposed ptr.h's opaque address helpers and caused VERIFY-023 (next row). Docs pass followed (2026-09-07 to 09-09), with per-line MC/DC steps added for lifetime.h and priority_queue.h. |
| 2026-09-06 | b79a51f | #1284 → #1285 | v1.3.0  | 96.7%  | 99.6%     | 89.3%    | 89.9%  | **VERIFY-023**: `ptr_offset`/`ptr_offset_const`/`ptr_elem`/`ptr_elem_const` gain an `ensures` stating their result. +6 goals in every TU including ptr.h (not the predicted +4: two of the four have a null branch and `-wp-split` fragments them). **24 pinned residuals closed** across arena (8), pool (16 own + 8), region (8), vec (8) — every one previously classified as arithmetic or call-site limits; all were the callee's opaque return address. Eight pins ratcheted in one commit. Also found: `frama-c-bitset` had no terminal exit and could not fail the build since #1259 — **enforcement of bitset begins here**; arena-32's embedded baseline was a stale copy of arena's pin. Coverage unchanged. |
| 2026-09-26 → 09-29 | bd1da17 → 9f7a9d0 | #1312 → #1317 | v1.3.0  | 97.0%  | 99.6%     | 89.7%    | 90.4%  | range.h — **module 18, the first prospective test of the saturation claim**; both streams in one arc (VERIFY-028/029/030, MCDC-015). Predictions pre-registered before any contract (bd1da17) and again before the remediation run (9c1cdfc). **Findings before the prover ran**: F1 (`range_len` UB for spans > ISIZE_MAX, observed returning 0), F2a/F2b (`range_skip` reversal / early exhaustion), F3 (unguarded `CANON_OPTION(isize)`), F4 (`ensure_msg` precondition); tracing F1's consumers found **F5**, a buffer overflow in `vec_extend_from_range` (ASan, public API). **WP** (Typed, 15 functions): own residuals 12 → 11 → 0; run 1 failed exactly on the goals the defects falsify; run 2 falsified P6 (a MISRA-motivated wraparound form was correct but unprovable, plus a nonlinear bound); run 3, the pre-declared last rewrite, removed the wraparound and added two WP-proved lemmas. Pinned **2611/2647, 36 by name, all inherited**, name-identical over #1315/#1316/#1317; **zero new argument blocks** (P1 held — not unaided). **Coverage**: 49/60 → 61/62, one justification row (J1); aggregate 1815/2018 → **1827/2020**. MISRA 53 unchanged. Run 2's first push (4cf7f90) failed the build on two test-portability errors (a 62-bit shift on the 32-bit job; a clang fuzz unused-function); evidence is from 5e778b7, source identical. |
| 2026-10-02 → 10-03 | 9268da3 → 6ceb9a4 | #1319 → #1324 | v1.3.0  | 96.9%  | 99.6%     | 91.6%    | 92.1%  | stringbuf.h — **module 19, the second prospective test of the saturation claim**; both streams in one arc (VERIFY-031..035, MCDC-016). Predictions pre-registered before any contract (9268da3), an addendum before run 1 (f6e54ca). **Findings before the prover ran**: G1 (a stale view appended back reaches `memcpy` with overlapping regions — abort in ordinary builds, UB in the verified configuration), G2 (`vsnprintf` sized to the remaining capacity — every formatted append fails on musl above 2 GiB free), G3 (failure path overwrites the terminator), G5 (unstated `restrict` precondition); writing contracts found G6. **WP** (Typed+Cast, 29 functions, first variadic definitions, third trusted axiom): own 22 → 5 → 3 → 0; run 1 reported every prover-visible defect at the named seam, and G2 stayed invisible as pre-registered. The last three goals closed through **VERIFY-033/034**: `arena_alloc{,_aligned}` gained the frame clauses the header already stated for its resets, +20 proved goals in arena, arena-32, pool, region, vec, stringbuf and the CC experiment's vec (predicted +4: five split parts per clause). Pinned **4767/4848, 81 by name, all inherited**; **zero new argument blocks**. **Coverage**: 101/136 → 136/138, two environmental rows; aggregate 1827/2020 → **1862/2022**. MISRA 53 → 54 (one 21.2 at the axiom). |
| 2026-10-05 → 10-19 | 13d13de → 140a6ac | #1326 → #1373 | v1.3.0  | 96.9%  | 99.6%     | 91.6%    | 92.1%  | **VERIFY-036 and VERIFY-039's main pass** — the arguments read against their code, every pinned residual filed by name under a block of `docs/deviations.md`, and the defects the reading found repaired, each with a committed prediction and scored by CI: specifications false for calls they admitted (bits.h's shifted postconditions, ptr.h's rounding, slice.h's libc calls, memcmp's danglingness at its callers, the combinators' claims for every callback, the allocators' frames, region.h's hook claims and its missing separation, among others). Unproved goals over the twenty units 1076 → 475 (`docs/verification.md`'s card, recomputed). Coverage moved once: slice.h's zero-length returns (G17) added four MC/DC outcomes, all covered (1862/2022 → 1866/2026; branches 1658/1810 → 1662/1814). The record coverage job became a gate at 140a6ac (CI #1373, Record coverage #90): a push that changes the record, the pins or its script fails if a pinned unproved goal is in no block, or a block lists one no longer pinned. |
| 2026-10-20 | 436aea0 → 62ce2a0 | #1374 | v1.3.0  | 96.9%  | 99.6%     | 91.6%    | 92.1%  | **VERIFY-040 round 1** — three of the nine argument blocks first needed after module 12 put to the changes their Retirements name or the pre-registration states: vec's and deque's `swap` contracts and two assertions in `bitset_init`. As predicted, the nine goals they covered proved and the three blocks retired; H1, deque's self-swap outside its contract, closed. Unproved goals over the twenty units 475 → 467. No executable line changed, and every coverage figure is #1373's. |
| 2026-10-21 | 8ac07a7 → 73a7b86 | #1375 | v1.3.0  | 96.9%  | 99.6%     | 91.6%    | 92.1%  | **VERIFY-040 round 2** — two more of the nine argument blocks first needed after module 12 put to the changes their Retirements name and the alternatives the pre-registration's table names: memory.h's `regions_overlap` stated by `\separated`, with `pq_push_result`'s slot step asserted; `append_array`'s frame above the new elements and `extend`'s frame stated as postconditions; `bitset_assign`'s return before its calls when null. The goals the two blocks pinned closed, eight names leaving the roll-calls, all but vec's two at `append_array`'s copy, refiled under diag.h's byte view as block 2's Retirement names, and both blocks retired; vec's three units each counted two goals more than predicted, both proved. Coverage moved by `bitset_assign`'s new decision alone: branches 1662/1814 → 1666/1818 and MC/DC 1866/2026 → 1870/2030, `data/bitset.h` 134/138, every new outcome covered. Unproved goals over the twenty units 467 → 461. |
| 2026-10-26 → 10-28 | de4afae → a503bf6 | #1382 → #1389 | v1.3.0  | 97.0%  | 99.6%     | 91.7%    | 92.2%  | **vec_range.h and vec_fmt.h** (VERIFY-041, VERIFY-042) — the data/ layer's two helpers, both with in-place contracts under `-CC`. vec_range.h 5159/5204, 45 unproved, none own; vec_fmt.h 5239/5286, 47 unproved, 4 own, under two new argument blocks. Coverage: MCDC-017 38/42 and MCDC-018 26/26; aggregate MC/DC 1932/2096. |
| 2026-10-28 → 10-30 | 873ed2e → 8603f59 | #1390 → #1395 | v1.3.0  | 97.0%  | 99.6%     | 91.7%    | 92.2%  | **Platform additions** (VERIFY-043 to VERIFY-047), no pin moved, coverage totals unchanged. Test matrix: musl and AArch64 Linux (043); C11, C17 and C23 (044, after fixing `CANON_RESULT(bool, …)`'s pasted name and the clash with C23's `unreachable`, now `canon_unreachable`); big-endian s390x under qemu (045, bitset's byte order documented); bare-metal Cortex-M compile check (046, `error_in_range` under short enums). WP: `memory.h` and `bits.h` at the LLP64 machine model (047): the same 31 and 12 residuals as at x86_64, by name, enforced. CI #1394 did not start (the workflow file passed GitHub's 500 KB limit); the platform jobs moved to `platforms.yml`. MISRA 54 → 55, from cppcheck's reading of `_Bool` (044). |
| 2026-10-30 | 35c2e3d → 834a373 | #1396 | v1.3.0  | 97.0%  | 99.6%     | 91.7%    | 92.2%  | **VERIFY-048** — the embedded check widened: picolibc on Cortex-M0+/M4, RISC-V RV32 and RV64 (picolibc), and the platform tiers on AVR (16-bit `size_t`). Found: avr-gcc's default 4-byte `double` is refused at `types.h` while the README named AVR a Tier 0 target (docs corrected: `-mdouble=64`), and `slice.h` was listed under Tier 1 though it compiles at 16-bit. `frama-c-win64` enforced (VERIFY-047). No pin moved. |
| 2026-10-31 | 955d49c → 7d4234a | #1397 → #1398 | v1.3.0  | 97.0%  | 99.6%     | 91.7%    | 92.2%  | **stack.h** (VERIFY-049), module 22: 14 macro-body contracts, 5714/5783, all 69 residuals cc-vec's, none own (run 1 left 7 per-behaviour frames, removed at run 2). Found first: `DECLARE_VEC`/`DECLARE_DEQUE` never compiled, so separate compilation of vec, deque, stack and queue had never been built (now tested). MC/DC 1937/2102 with `stack_cover.c` 5/6 (MCDC-019). |
| 2026-10-31 | 7d4234a → 2acb55c | B&T #1 → #2 | v1.3.0  | 97.0%  | 99.6%     | 91.7%    | 92.2%  | **VERIFY-050 and VERIFY-051.** CI reorganised: 14 workflow files become 11, numbered in reading order, one proof file per layer, each job's result posted as an annotation; no job's gates or pins changed. queue.h on the light treatment: an aliasing precondition documented at queue's and deque's peek and pop. No pin or coverage figure moved. |
| 2026-11-01 | 2acb55c → 23bad5e | B&T #3 | v1.3.0  | 97.0%  | 99.6%     | 91.7%    | 92.1%  | **array.h** (VERIFY-052, MCDC-020), run 1, report-only: 20 macro-body contracts, 2863/2887, 24 unproved (16 inherited, 8 own), both sets as predicted by name. Found first: `copy_from(&a, &a)` was `memcpy` on one object (A1, now a struct assignment), and `DEFINE_ARRAY`'s requirements were understated (A2). MC/DC 1979/2148 with `array_cover.c` 42/46; lines, functions and branches from the job's steps run locally. |
| 2026-11-01 | 0ae029f → 7617c7a | B&T #5 → #6 | v1.3.0  | 97.0%  | 99.6%     | 91.7%    | 92.1%  | **array.h enforced** (VERIFY-052), module 23: run 2 on 0ae029f gave run 1's line and names; pinned 2863/2887 with 24 names; the 8 own filed under VERIFY-017's byte-view block (6) and VERIFY-008 Category 3 (2), no new block. Coverage as at run 1. |
| 2026-11-02 | e083310 → fd9664f | B&T #7 | v1.3.0  | 97.0%  | 99.6%     | 91.6%    | 92.0%  | **data/convenience/** (VERIFY-053), light treatment: five memory-safety defects fixed, each shown under ASan first — dynvec's unchecked size products and self-extend, smallvec's pointer into `init`'s dead frame (which the tests had patched around), dynstring's self-append and unterminated `reserve`. No proof moved. MC/DC 1986/2158, the one row moving `dynstring.h` 84/110 → 91/120. |
| 2026-11-02 | 31e6d3e → 5f0387d | B&T #8 → #9 | v1.3.0  | 97.0%  | 99.6%     | 91.8%    | 92.1%  | **data/hashmap/** before its proof (VERIFY-054): `hashmap_init` refuses a buffer misaligned for its slots; two maps in one TU, the separate-compilation recipe and `hashmap_range.h`, documented but never compiled, now built and tested; per-map option and result names. Run 1 left `static-analysis` red (a test path and a macro cppcheck could not expand), fixed at run 2. MISRA 55 → 66, each finding classified. MC/DC 2021/2194. No proof moved. |
| 2026-11-03 | 5f0387d → 978e4de | B&T #10 → #11 | v1.3.0  | 97.0%  | 99.6%     | 91.8%    | 92.1%  | **hashmap** (VERIFY-055), module 24, and the agreed order of the data/ layer done. Predicted at d04130c before the contracts (173b7a2): a shape invariant per map, memory safety, frames, `len` bookkeeping and termination; the Robin Hood order not claimed. `init` and `clear` empty the slots by a typed loop, not `memset`. Run 1 on 173b7a2, 4585/4640, 15 own (two masks; 13 that rest on the probe distance bound) and 40 inherited, 0 Failed; five predictions matched, one partly missed (the float goal proved, a third outcome). Run 2 on 978e4de: the same line and names. Enforced at 4585/4640 with 55 names; the masks filed under VERIFY-039's fixed-width block, the 13 under a new block. MC/DC 2021/2194 → 2023/2196 (the typed loop's two outcomes, covered); lines, functions and branches from the job's log at f855a66, the same as a local run of its steps. Enforced from run 3 (f855a66, Proofs: data/ #12): the job read "NAMES SAME" and "PROVED SAME", 4585/4640. **Corrected the same day:** `remove` is defective on a full map (capacities 1 and 2 only), and six of the 13 goals argued under the new block are false; VERIFY-055 is reopened, VERIFY-056 is the repair. |
| 2026-11-03 | 8152928 → 2bad3cd | B&T #13 → #14 | v1.3.0  | 97.3%  | 99.6%     | 92.0%    | 92.4%  | **hashmap repaired** (VERIFY-056): an independent review of VERIFY-055's argument found `remove` defective on a full map, possible at capacities 1 and 2 only (the last slot kept its element; a second remove wrapped `len`), and the argument wrong. Fixed under a pre-registration (80f623f before 8152928): the shift empties the slot it ends at, `len` is decremented only above 0, `insert`'s loop states `psl <= i`; a test at capacities 1 and 2, and the fuzz target draws them. Run 1: 4738/4784, own 15 → 6 (the masks and four frame goals), every prediction matched; run 2 (2bad3cd) the same; enforced. MC/DC 2023/2196 → 2030/2198, `hashmap_impl.h` 65/92 → 72/94, from CI's annotation; lines, functions and branches measured with the job's steps here, as its MC/DC matched. The docs sweep of the same day (4a4572b) recorded the defect and corrected stale statuses and figures across the docs. |
| 2026-11-04 | a32639e → 6102084 | B&T #17 → #18 | v1.3.0  | 97.3%  | 99.6%     | 92.0%    | 92.4%  | **pointer arithmetic kept in its object** (VERIFY-057, VERIFY-058): a probe (9207897, `9 · Probes` #3) ran every unit once with `-warn-invalid-pointer`, which `-wp-rte` lacks: 1073 pointer goals, 122 unproved, 44 names in five kinds, three of them false: `ptr_offset`, `ptr_offset_const` and `ptr_retreat` admitted a result outside its object. Repaired under a pre-registration (d058104 before a32639e): the three, and `ptr_elem` and `ptr_elem_const` which call them, require `in_object`; every call in a verified unit proves it, +104 goals over twelve units, all proved; the probe at 987 / 1073. Runs 1 and 2 report-only and identical, enforced from run 3. No code or test changed; coverage unchanged. |
| 2026-11-05 | afabc7d → db4509d | B&T #20 → #21 | v1.3.0  | 97.3%  | 99.6%     | 92.0%    | 92.4%  | **the bounds checks compare addresses** (VERIFY-059): stating the proved configuration found `ptr_range_in_range` true for a range starting past the region's end, a result its contract left unstated, and both bounds checks comparing pointers their contracts let lie in different objects. Repaired under a pre-registration (cc08e1b before afabc7d): both compare `uintptr_t` addresses and state their result, +12 goals in each unit that includes ptr.h, all proved, every prediction matched at runs 1 and 2; a test and a fuzz check of the old cases. checked.h's `CHECKED_ASSERT_RESULT` reaches `require_msg` in debug builds, as documented; contract.h's table corrected. Lines 2933/3014, MC/DC 2030/2198. |
| 2026-11-07 → 11-08 | 366832e → 12ee338 | B&T #34 → #36 | v1.3.0  | 97.3%  | 99.6%     | 92.0%    | 92.4%  | **a container's pointer is NULL exactly when its capacity is 0** (VERIFY-062, phase A): VERIFY-057's probe had left vec's and deque's pointer reads unproved in a state their predicates admitted, a pointer that is not NULL at capacity 0. Decided with the author: the predicates' implication becomes an equivalence (82 clauses), and `vec_init(buffer, 0)` gives NULL, so push returns ERR_INVALID_ARG for that vector where it returned ERR_CAPACITY_EXCEEDED; vec_fmt's two functions require vec's form. +8 goals in each unit that defines `vec_init`, all proved; the probe at 1016 / 1073, 19 names closed. Run 1's conditional expression took `vec_init` past clang's analyzer's inlining limit, a false positive in `vec_test.c`; from run 2 it stores the buffer under an if. Enforced from run 4. A test of the zero capacity; MC/DC 2032/2200. |

> **Note (2026-11-02): the commit and CI columns of the rows above.**
> - **CI numbers since VERIFY-050.** VERIFY-050 split the one CI workflow
>   (`Canon-C CI`, whose runs the column numbered up to #1398) into eleven,
>   each numbering its runs from #1. The rows since then give the
>   `1 · Build & test` workflow's run, as `B&T #n`. A push that changes only
>   documentation starts no `1 · Build & test` run, so a row may name the
>   run of a later push in its range.
> - **Hashes filled in or corrected.** Four rows were written before their
>   closing commit existed and named the record instead, "(VERIFY-035)",
>   "(VERIFY-047)", "(VERIFY-049)" and "(VERIFY-052 enforced)"; they now give
>   the commit (6ceb9a4, 8603f59, 7d4234a, 7617c7a). Three rows named hashes
>   that are not on master: 362df2e, 9328398 and 6feed52 were the commits as
>   made in the assistant's session, and `git am` recreates a commit with a
>   new hash when it is applied. They are now the commits on master, found by
>   their subjects (35c2e3d, 7d4234a, 2acb55c). `docs/deviations.md` lists
>   the same correction for the records (VERIFY-054, "Hashes").

> **Correction (2026-10-20, VERIFY-039 batch 3 and G10).** The bitset row of
> 2026-08-27 needs three corrections. Its result (2) holds for E1 and not for
> F5: at `bitset_not`, F5's control, the same commit (61e1312) widened the
> first precondition to admit `bs->words == \null` as well as deleting the
> clause, and the five goals were checks of a read from a `bs` the contracts
> then did not require readable, false in a state they admitted; G10 (ec56091)
> required it, and they closed. The six goals the row gives the byte-level
> `\valid` it did not write, P4's class, were three byte views and three null
> guards: that contract would have cleared the three views only, and the
> guards closed with G10. And 71 was not the smallest own set of any
> driver-verified module: the figures beside it are other units' totals, and
> among the driver-verified modules every other own set was smaller, option's
> 32, result's 28, vec's 53 and deque's 5.

---
