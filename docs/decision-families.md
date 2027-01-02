# Canon-C Decision Families

This file is the namespace guide for Canon-C's ID-namespaced documents:
`docs/design-decisions.md` (OWN-NNN and API-NNN), `docs/verification.md`
and `docs/traceability.md`, whose tables cite VERIFY-NNN and MCDC-NNN
records, and `docs/deviations.md`, which holds those records and the MISRA
ones (MISRA-DEV-NNN, MISRA-TOOL-NNN, MISRA-CFG-NNN and MISRA-SCAN-NNN). It
records what each namespace is for, what shape its entries take, and what
categories of decision belong in each.

The guide is descriptive, not prescriptive. It documents patterns
visible in the entries that already exist, so future maintainers
landing on a new design call can route it to the right namespace
without inventing a convention. Each section is grounded in the
entries that motivate it; sections for namespaces that don't yet have
enough accumulated evidence to describe their categories are marked
as pending.

This file does not record counts, schedules, or forecasts. Entry
counts vary with the project's actual decision rate; predicting them
gives the file a forecast genre that decays. The stable content is
the *shape* of decisions in each family — what they look like, what
sources ground them, when a new decision earns an entry rather than
being implicit in the codebase.

---

## How the namespaces compose

Canon-C has five ID-namespaced families. Each has a primary home file
and may produce cross-references in other files:

| Namespace      | Primary home                | What it records                                                       | Cross-references                            |
| -------------- | --------------------------- | --------------------------------------------------------------------- | ------------------------------------------- |
| OWN-NNN        | `docs/design-decisions.md`  | Architectural and substrate decisions about ownership and lifetime    | README, CMakeLists.txt, VERIFY-* |
| API-NNN        | `docs/design-decisions.md`  | What the library's interface promises its callers: names, types, errors, what a view may write, C++ | `RELEASES.md` ("Since v1.3.0"), VERIFY-* |
| VERIFY-NNN     | `docs/deviations.md`        | Every change to the library, its proofs or its CI, predicted before it runs and scored after; up to VERIFY-038 or so, each unit's proof and its unproved goals | `docs/verification.md` (each unit's figures), CI |
| MCDC-NNN       | `docs/deviations.md`, summed up in `docs/traceability.md` | MC/DC coverage gaps and their dispositions (reachable vs unreachable) | `docs/deviations.md`, VERIFY-* (when WP discharges a gap) |
| MISRA-*-NNN    | `docs/deviations.md`        | MISRA C:2012: deviations, and the checker's findings that are not violations, each with its rationale | `tools/misra/pins.txt`, the `misra` job |

The namespaces compose: a single piece of code can have entries
in multiple files at once. The canonical example, traceable through
the OWN-001 cross-references, is `core/slice.h`:

- **VERIFY-007** records 15 documented unproved goals (memcmp call-site
  valid/danglingness preconditions, strlen valid_string, contract handler
  non-termination); the 8 initialization goals it formerly recorded were
  closed by explicit `\initialized` preconditions (see VERIFY-012).
- **MCDC-002** records four `!ptr` defensive branches measured as
  uncovered at 92.6% MC/DC (50/54 post-Commit-9 surface), with WP discharging them as
  type-invariant-unreachable. The two evidence streams complement
  each other rather than converging.
- **OWN-001 §3** (Contract table) doesn't directly entry on `slice.h`
  but cross-references the `BORROW_LT_INHERIT_` macro in
  `semantics/borrow.h` that propagates lifetime tracking through
  `slice.h`'s typed views.

A future maintainer asking "what's the verification story for
`slice.h`" lands on three entries in three files; each tells one
piece of the story, and the cross-references make the composition
explicit.

A second composition is now visible at the `semantics/` layer:
`option` carries **VERIFY-014** (driver WP run, 189/223, 34 documented
residuals) and **MCDC-006** (the `expect` panic-on-absent branch,
unreachable) at once, the first VERIFY-/MCDC- pair on a driver-verified
Shape-B macro module rather than an in-place header.

> **Correction (2026-10-20, VERIFY-039).** Two examples above have moved. Of
> the fifteen goals VERIFY-007 recorded for slice.h, seven did not hold for
> every admitted call and closed, the handler's two (G14) and five libc
> preconditions its contracts did not establish (G17); the eight danglingness
> goals were false for admitted calls until G13's repair, and since it they
> hold and wait on WP's `\dangling`. MCDC-002's four are measured at 54/58
> since G17's zero-length returns added four covered outcomes. option's
> VERIFY-014 run pins 222/228 with 6 since G11 and G14, its residuals the
> run-time checks on its callbacks' pointers. The compositions the section
> describes stand.

> **Correction (2026-12-31, VERIFY-400).** The canonical example has lost one of
> its three entries: MCDC-002 is retired. A view of nothing reaches its four
> branches, no test had cut one, and `slice.h` is covered whole. That WP had
> proved them unreachable was a wrong reading of a proof that says what the
> functions give there.
>
> **And of the dominant category little is left (2026-12-31, VERIFY-402).** Of the
> five entries of the "cross-stream complement" above, only MCDC-003 keeps an
> outcome, two of its six. MCDC-004's, MCDC-005's and MCDC-006's are covered, and
> so are MCDC-012's four and MCDC-015's one: none was dead. What stands of the
> shape is an assertion that WP proves false on the path itself, as MCDC-008 and
> MCDC-009 have; an argument from what a whole proof does not list is not one.

---

## OWN-NNN — Ownership and lifetime substrate

OWN-NNN entries live in `docs/design-decisions.md`. They record
*architectural* decisions about how the codebase models ownership,
lifetime, and borrowing — distinct from compile-time annotation
choices, which the README's *"What about compile-time ownership
enforcement?"* section covers in prose, and distinct from per-header
verification accounting, which lives in VERIFY-NNN.

An OWN- entry is appropriate when a decision:

1. Affects multiple owning container types, or sets a contract that
   future container types are expected to follow.
2. Has a real trade-off — a path-not-taken that future readers might
   second-guess without the entry's explanation.
3. Touches ABI, build-time configuration, or substrate composition
   in a way that isn't self-evident from header reading alone.

Decisions that the README's design philosophy already determines (no
hidden allocation, no global state, no clever tricks, C99-strict)
don't need OWN- entries — the philosophy is the record. OWN- exists
for decisions where the philosophy has tensions or doesn't fully
specify the answer.

### Four categories of OWN- decisions

The categories below describe decision *shapes* that already exist in
Canon-C's structure. Each is grounded in evidence visible in the
codebase as of v1.3.0; the source for each is named explicitly.

**Category A — Closing known limitations from earlier entries.**

OWN-001 §4 (Honesty Boundary) documents what the runtime lifetime
substrate deliberately does not catch: two-reset cycles on
`Arena`/`Pool`, arena-reset under a `Pool` or arena-backed
`StringBuf`, use-of-mutated-value across container mutations. Each
documented not-caught case is a potential follow-up entry: a future
OWN-NNN that closes the gap by extending the substrate, with the
earlier entry's Honesty Boundary serving as its motivation.

The canonical Category A example is OWN-002 (shipped at CI #944):
migrating `Arena` and `Pool` from XOR-with-constant restamp to the
per-TU counter pattern used by every Phase 3+ container, closing the
two-reset cycle. See `docs/design-decisions.md` for the entry. OWN-002
is also the worked example for what a Category A entry looks like in
practice — short, mechanical, grounded in the originating entry's
Honesty Boundary and pinned by regression tests that fail the build
if the closure is reverted.

OWN-004 is the second. Nobody had read the limitation out of the earlier
entry: OWN-001's table said how each ID was made, and a review from outside
showed what a `Region`'s, its address, lets pass. The entry closes that and
two more like it where the substrate is on, and has the header state the
one that stays where it is off.

Category A entries are bounded: the substrate has a finite number of
seams, and each seam closes at most once. The pattern propagates
naturally — every OWN- entry that ships with an Honesty Boundary
section produces a known set of candidate follow-ups.

**Category B — Extending the substrate to new domains.**

The lifetime substrate is currently single-threaded by construction.
Every container header (`dynvec.h`, `dynstring.h`, `smallvec.h`,
`bitset.h`, `stringbuf.h`, and the Phase 3 containers) carries the
same caveat: *"No thread-safety guarantee: if a single TU's
constructors or restamps are invoked concurrently, the counter may
race and collide."* Adding atomic-counter support gated by a feature
macro (`CANON_LIFETIME_ATOMIC` or similar) would be a Category B
entry — it extends the substrate to a domain (concurrent
construction) that the current design explicitly excludes.

> **Note (2026-11-03).** That entry has been made. Since 5b45aeb
> (2026-08-17) every container draws its token from one generator,
> `canon_lifetime_next_id_` in `core/primitives/lifetime.h`. Its increment
> is atomic at three of its four ladder levels (C11, GCC and Clang, MSVC);
> the fourth, a plain increment, is not race-free (`docs/thread-safety.md`
> §3). The container headers' comments that said the counter "may race
> and collide" described that fourth level only; VERIFY-172 corrected
> them (2026-12-02).

The same shape applies to any future substrate extension whose
semantics differ from what's in the OWN-001 §3 contract table:

- Region-arena unification (if `Region`'s separate `id`/`open` fields
  are ever folded into `lifetime_t`, that's a Category B entry plus
  an ABI note — overlap with Category C).
- A new container family whose lifetime contract requires events not
  currently in the table (close + restamp + something else).
- Cross-translation-unit lifetime tracking, if that ever becomes a
  goal.

Category B entries are open-ended in count but each one is
high-signal: it adds a new column or row to the substrate's
conceptual model, not just a refinement of existing behavior.

**Category C — ABI or layout decisions affecting every owning type.**

The substrate's `CANON_LIFETIME=off/debug` knob is the canonical
Category C decision, recorded in OWN-001 §2: default builds are
byte-identical to v1.2.x; mixing `off` and `debug` translation units
in one binary is undefined. Adding a second knob (a generation
counter, an atomic mode, a logging hook) would need a Category C
entry explaining what it changes, what the ABI guarantee becomes,
and how it composes with the existing knob.

These are rare but high-stakes: ABI decisions affect every consumer
of Canon-C simultaneously. The README's *"Bare-metal and embedded
use"* section and the CMakeLists `CANON_LIFETIME` comment block are
the user-facing companion to Category C entries; the entry itself
records the rationale, the alternatives considered, and the
composition rules.

**Category D — Boundary decisions with the verification layer.**

As WP coverage walks up the dependency tree from `core/primitives/`
into the substrate headers, design choices surface at the boundary
between OWN- and VERIFY-. The substrate headers have macro-templated
surfaces that WP cannot reach by construction (OWN-001 §7), and
decisions about how to handle that boundary belong in OWN-, not
VERIFY-:

- How to formalize the OWN-001 §3 contract table as ACSL
  specifications for the non-macro substrate functions.
- Whether to generate per-instantiation ACSL specs for macro-
  templated functions via a code generator (a Category D + Category
  C decision: it changes the build process).
- What to do about substrate-layer residuals that emerge once WP
  reaches a header — Category D records the architectural call;
  VERIFY-NNN records the specific residual class with its manual
  discharge argument.

The canonical Category D example is OWN-003 (shipped at CI #992): the
decision to dispatch region cleanup hooks through an opaque,
caller-supplied function pointer with no ACSL `calls` clause,
accepting the resulting 19 region_end WP residuals as region.h's
documented verification boundary rather than redesigning the hook
mechanism to be WP-tractable. OWN-003 is the worked example of a
Category D decision: the call is *what to prove / how to model the
proof* (keep the opaque hook, accept the residual), while its
proof-side companion VERIFY-011 records the residual class itself
with the manual discharge argument.

Category D entries sit at the seam between the two namespaces. The
rule of thumb: if the decision is *what to prove* or *how to model
the proof*, it's an OWN- entry. If it's *the proof itself* or *the
manual argument for an unproved goal*, it's a VERIFY- entry. (Note
that not every opaque-callee residual produces an OWN- entry:
`option`'s combinators dispatch caller-supplied function pointers and
incur the same WP residual class as OWN-003's hooks — see VERIFY-014 —
but that is intrinsic to what a combinator *is*, with no
path-not-taken to record, so it carries a VERIFY- entry and no OWN-
one. Category D applies when there was an architectural choice about
the boundary, not merely a residual at it.)

> **Correction (2026-10-20, VERIFY-039 G11, G19 and G20).** OWN-003 still
> exemplifies the category, a call about what to prove at the seam, but the
> residuals it accepted were not all a boundary of the verifier. Of the 19,
> three were the goals of two frames that omitted what `region_end` writes,
> false for every call of a kind, and eleven claimed for every hook what only
> some hooks give. G19's repair kept the opaque hook and made the boundary a
> stated one: `region_end` requires each hook to keep `region_hook_rule`, a
> predicate with no definition whose meaning is its comment, and claims
> termination, no exit and its frame only where no hook is called; the three
> goals that need the rule are filed under a specification-bound block. The
> parenthesis on option's combinators does not hold either: their residuals
> were claims the contracts made for every callback, false for some, and
> nothing intrinsic to a combinator; G11 repaired them but for the run-time
> checks on the pointers. That option carries no OWN- entry is unchanged.

### Worked example: OWN-001

OWN-001 (Runtime lifetime substrate) is the worked example for the
OWN- namespace. It demonstrates the entry shape future entries
should aim for:

- **Status box** with merge commits, CI run number, and the build
  knob's name.
- **Phase chronology table** with marker commits — every claim
  grounded in a sourced commit SHA.
- **Context section** explaining why the decision exists, with
  explicit cross-reference to the README sections that motivate it.
- **Decision section** stating the chosen approach with type
  signatures and the ABI guarantee.
- **Contract table** as the spec — descriptive, not evaluative.
- **Honesty Boundary** as a separate section listing what is caught
  and what is deliberately not caught, with test names pinning each
  claim.
- **Chronology** for any retrofits or notable design pivots, with
  direct quotations from source headers where the source narrates
  itself better than reconstruction would.
- **Alternatives considered** with the one fully-sourced rejection
  written out; speculative alternatives explicitly removed rather
  than carried as filler.
- **Verification posture** distinguishing what's runtime-checked
  from what's WP-verified. (Until VERIFY-025 this split ran along the
  macro / non-macro line; macro bodies can now carry contracts, so the
  line is per family, not per mechanism.)
- **Cross-references** to README anchors, `CMakeLists.txt` blocks,
  the three verification docs, and forward-referenced OWN-NNN
  entries.

Future OWN- entries don't need to be as long as OWN-001 (which
covers a five-phase substrate across twelve container types). Most
are shorter, covering one decision with one Honesty Boundary case.
OWN-002 demonstrates the shorter shape: a single closure of a single
bullet from OWN-001 §4, mechanical migration, regression tests
pinning the no-cycle property, three commits across one CI run.
OWN-003 demonstrates the Category D shape: a single architectural
call at the OWN/VERIFY seam, its proof-side consequences recorded
separately in VERIFY-011. But the shape — sourced status, explicit
cross-references, honest about what isn't covered — is the template
that scales from OWN-001's substrate-wide scope down to the
single-decision entries above it.

---

## API-NNN — What the interface promises

API-NNN entries live in `docs/design-decisions.md`, after the OWN- ones.
They record a decision about the library's public surface that touches
several headers and that a program has to follow: read-only accessors
return read-only views (API-001), one error vocabulary (API-002), `util/`'s
texts with their length and its `Result`s (API-003), `algo/`'s context and
its Options (API-004), C++ programs on the same headers (API-005). Their
shape: the question, what was measured or read, the decision and whose it
was, the compatibility it costs, which `RELEASES.md` repeats line by line,
and the check that holds it. An entry is due when a change breaks a program
written for the last release, or sets a rule that later functions follow;
the change itself, with its predictions, is a VERIFY- record.

---

## VERIFY-NNN — Every change, predicted and scored

VERIFY-NNN records live in `docs/deviations.md`. The number began as one
for each unit's proof, and the shapes below are of those (VERIFY-001 to
VERIFY-038 or so). Since then nearly every record is of one form, whatever
it changes, a proof, a header, a test, a workflow or a document:

1. **Pre-registered.** The record is committed before its change, in the
   same push: what changes, what was measured beforehand, and what CI is
   predicted to show, prediction by prediction, each with what would prove
   it wrong and how sure it is.
2. **Run.** CI runs the push's last commit.
3. **Scored.** Each prediction is a MATCH or a MISS against the runs' own
   logs and notices, a miss as a miss with its cause, and the record is
   closed, in the next push.

A figure that a record moves is pinned with it: a proof's goals, a
header's size, a target's exceptions. A record argues each goal it leaves
unproved in a block that names it, which `tools/record_coverage.py` joins
to the pins, and `tools/doc_tables.py` holds the documents' tables to the
same pins (VERIFY-381). A record is not edited once it is closed but for a
dated correction; what it got wrong stays, beside the correction.

### The first records: per-header proof obligation accounting

These record what WP proves for each verified header, what it leaves
unproved, and the manual arguments that discharge the residuals.

When this section was written they spanned the full `core/` stack and the
first two `semantics/` modules: VERIFY-001 through VERIFY-012 cover
`checked.h`, `bits.h`, `compare.h`, `ptr.h`, `slice.h`, `memory.h`, `arena.h`,
`pool.h`, and `region.h`, plus the cross-cutting VERIFY-012
contract-strengthening pass that closed the initialization sub-class across
five headers at once; VERIFY-013 (`error.h`) and VERIFY-014 (`option`) extend
the namespace into `semantics/`, with VERIFY-014 the
first **driver-verified** entry — a Shape-B macro module proved through
`vmacros/vdrivers/option_verify.h` rather than an in-place header (see
`docs/vmacros.md` for the driver mechanism).

The categories below are descriptive of patterns visible across VERIFY-002
through VERIFY-014, and VERIFY-020 and VERIFY-021 for the last two.

### Recurring shapes of VERIFY- entries

**Shape 1 — Manually discharged goals.** A small, named set of
obligations that no automated prover closes, with a written
mathematical argument standing in for the proof. VERIFY-002
(checked.h's two u64-add-overflow goals, discharged by a
modular-arithmetic argument, until VERIFY-399, since when the provers
close them too) is the canonical instance. The defining
feature is that the goal is *true and provable by hand* but outside
the SMT solvers' default integer theory; CI enforces that exactly the
named goals time out and no others.

**Shape 2 — WP feature-gap residuals.** Obligations WP cannot
discharge because the verifier itself has not implemented the relevant
ACSL primitive. VERIFY-007 (slice.h's `\dangling` memcmp
preconditions) and VERIFY-008 category 1 (memory.h's `\fresh` /
`\freeable` allocation reasoning) are the allocation/danglingness
instances; VERIFY-014 (option's combinator function-pointer dispatch —
no `calls` clause for an arbitrary callee, `\valid_function`
unimplemented in Frama-C 29) is the indirect-call variant of the same
shape, sharing its root cause with region_end's opaque-hook residuals
(VERIFY-011 category 1 / OWN-003). The defining feature is that
strengthening the contract does *not* help — the gap is in Frama-C 29,
confirmed by the WP warning text quoted verbatim in the entry.
VERIFY-012 is the important counter-case: it proved that *one* member
of this shape (`\initialized`) was misclassified — WP *can* discharge
it once stated as a precondition — which is why VERIFY- entries quote
the verifier's own warning rather than asserting a feature gap from
inference.

> **Correction (2026-10-20, VERIFY-039 G11, G13, G18 and G19).** Of the
> instances above, only part is a gap of the verifier. VERIFY-007's
> `\dangling` preconditions were false for admitted calls, the bytes of a
> pointer to a freed block compared, until G13's repair made each caller
> require what memcmp requires; only since then is the missing `\dangling` the
> obstacle. Two of VERIFY-008 category 1's five were `mem_alloc`'s and
> `mem_free`'s frames, false where libc lets malloc and free change the heap's
> state; G18 states the heap's state in the frames, and both are proved.
> VERIFY-014's combinator goals and `region_end`'s hook goals were claims made
> for every callback or hook, false for some, and strengthening the contract
> did help: G11 and G19 claim termination, no exit and their frames only where
> nothing is called, and require a valid function where one is. What is left
> of the combinators' is the run-time check that the pointer is a valid
> function, which WP 29 does not implement; what is left of `region_end`'s is
> three goals that need the hook rule, which no clause can state of code
> behind a pointer, filed under a specification-bound block, and two that read
> the loop counter, which WP loses across the call. VERIFY-012's counter-case
> recurred: obligations read as the verifier's gap were claims the
> specification should not have made.

**Shape 3 — Inherited residuals.** Goals that re-emerge unchanged in a
downstream header's proof run because it includes an already-verified
header transitively. VERIFY-008 (memory.h inherits 23 from the
substrate), VERIFY-009 (arena.h inherits memory.h's full 43),
VERIFY-010 (pool.h inherits arena.h's full 89), and VERIFY-011
(region.h inherits arena.h's full 89) are the substrate-stack
instances; VERIFY-014 carries a minimal version of the same shape —
option inherits exactly the 2 contract.h handler goals it reaches
through `expect`, and nothing deeper, because it does not pull in the
core/ substrate. The defining feature is that the inherited count
equals the upstream's *total* for that include edge, not greater — the
composable-verification thesis, supported across five core/ composition
layers and now at the semantics/ boundary. An inherited-residual
section in a VERIFY- entry is a table mapping each goal back to its
originating VERIFY- entry by name.

> **Correction (2026-10-20, VERIFY-039 G14).** The handler's two goals, the
> instance option carried, were false as written, the loop invariant `\false`
> and a termination left to the default, and closed at G14 (c9ac146): option
> inherits no residual now. The shape stands on the substrate-stack instances,
> whose inherited counts have moved with the substrate's repairs and still
> equal the upstream's pinned totals.

**Shape 4 — Deliberate spec-strength tradeoffs.** A residual kept open
on purpose because closing it would cost more than the residual does.
VERIFY-007 category 2 (slice.h's `str_from_cstr` omitting
`valid_string` to avoid a project-wide stdlib dependency) and
VERIFY-006's forward-implication note (ptr.h's empty `nonnull`
behaviors, kept empty so the residual cascade lands downstream rather
than minting new ptr.h goals) are the instances. The defining feature
is an explicit cost comparison: the entry argues why the residual is
cheaper than the closure.

> **Correction (2026-10-20, VERIFY-039 batch 6 and G17).** Neither instance is
> current. VERIFY-007 category 2's trade weighed a dependency that every unit
> verifying slice.h already takes, its libc's contracts checked at each call,
> and kept a call that the contract admitted and C does not; since G17
> `str_from_cstr` requires `cstr == \null || valid_read_string(cstr)`, and the
> goal is proved. The `nonnull` behaviours VERIFY-006's note kept empty state
> their results since VERIFY-023 and VERIFY-026, the rounding functions' as
> the result's address since G16. A trade that keeps a call the contract
> admits and C forbids does not fit the shape.

**Shape 5 — Specification-strength inheritance.** A residual that no
amount of prover effort can close, because the property cannot be
*stated*: the callee's contract is deliberately too weak to support it.
VERIFY-020 (bitset) is the first instance and the reason this shape is
listed separately from Shape 3. `bits_popcount`, `bits_ctz` and
`bits_clz` are specified at RANGE strength only — `0 <= \result <= 64`
— by a written decision in bits.h that a functional definition needs an
axiomatisation beyond current SMT capability. `bitset_count` therefore
cannot claim `\result <= bs->capacity`; `bitset_is_full` delegates and
is capped transitively; `bitset_find_*` cannot claim minimality, and
the `_option` wrappers inherit the same cap a second time.

The distinction from Shape 3 is the direction of the constraint.
Inherited residuals are *goals* that re-emerge unchanged downstream;
these are *claims the downstream contract cannot make at all*. The
distinction from Shape 2 is where the limit lives: a WP feature gap is
the verifier's, and a future Frama-C could close it; this is the
upstream module's own specification decision, and only re-specifying
bits.h would move it. The distinction from Shape 4 is who is choosing:
Shape 4 is the entry's own cost comparison, Shape 5 is a cap the entry
inherits and can only report.

**The cap is gone since VERIFY-455.** `bits.h` says which bit a search finds and
how many bits are set, with Coq's proofs for the steps that no automatic
prover finds, and the bitset says it in turn. What follows is the shape as
VERIFY-020 had it, which no contract of the library has today.

The defining feature is that the entry names the cap's **width**. In
VERIFY-020 it is exactly one word — "minimality" — and everything else
about `find_*` is specified: `\result == NPOS || \result < capacity`
IS proved. An unqualified "capped by bits.h" would understate what the
contracts do deliver, which is why the width is stated rather than the
dependency.

> **Correction (2026-10-20, VERIFY-039 batch 3).** The cap's width,
> "minimality", stands, but "everything else about `find_*` is specified" does
> not: `bitset_find_next`'s contract omits its early return for
> `prev >= capacity`, which `bitset_find_next_option`'s bound needs, and its
> scan's loop invariant omits where the scan starts, which its own
> `\result > prev` needs. Both are clauses the code establishes and the
> specification omits, and the two goals that want them are filed by name
> under VERIFY-039's block for that mechanism.

**Shape 6 (one instance — recorded, not yet a family) —
Execution-dead, proof-load-bearing.** A branch unreachable on the host
that MEASURES it, live on the host that RUNS it, and required by the
PROOF. lifetime.h's `REGION_ID_STATIC` guard (VERIFY-021 L1,
MCDC-013): it fires when the call counter equals the owner's address,
which needs order 1e14 calls on the hosted x86-64 CI runner and a few
thousand on a low-address embedded target — the machine Canon-C
actually targets. Coverage therefore takes a justification row while
WP relies on the same branch to discharge
`\result != REGION_ID_STATIC`.

This is the converse axis to VERIFY-020 E1/F5, where a clause
redundant for the LOGIC turned out to be load-bearing for the PROVER.
Here the redundancy is in EXECUTION rather than logic, and the
platform — not the invariant — is what makes it dead. The defining
feature, and the reason it is not folded into the invariant-dead
disposition, is that the branch is **not dead in the shipped
configuration**; it is dead only where it is observed. One instance is
not a family, and this stays a note until a second appears.

> **Note (2026-12-29, OWN-004).** The guard now fires at one count only, 2^32
> times the low half of the counter's own address: past 2^32 calls on any
> machine, the low-address embedded target among them. It is dead in execution
> on all of them, and no longer on the measuring one alone. The proof needs it
> as before, its contract being for every count.

> **Correction (2026-10-20, VERIFY-039 batch 3 and G10).** Of VERIFY-020's
> two, only E1 is such a clause. At `bitset_not`, F5's control, the same
> commit widened the precondition to admit `bs->words == \null`, and the five
> goals were checks of a read from a `bs` the contracts then did not require
> readable, false in a state they admitted; G10 required it, and they closed.

The canonical references for VERIFY- entry *structure* (status box,
per-category goal lists, manual proof arguments, CI wrapper
enforcement) are the entries themselves in `docs/verification.md` and
`docs/deviations.md`, and the CI file's WP wrapper steps, which name
the expected proved/unproved counts per header.

---

## MCDC-NNN — MC/DC coverage gaps and their dispositions

MCDC-NNN entries live in `docs/deviations.md`, and
`docs/traceability.md` has a line for each outcome that is left, with its entry
("What no test takes"). They record
MC/DC coverage gaps measured by GCC 14 `-fcondition-coverage` and
classify each gap by its disposition: reachable-and-untested,
API-unreachable, WP-discharged-unreachable, or
defensively-redundant.

Twenty-eight to date: MCDC-001 (the coverage-flags methodology), then one
for each header or module whose conditions were read, the last five for
macros (VERIFY-382). Since MCDC-015 each is written before its
run, or within the VERIFY- record of its change. The shapes below were seen
in the first six, and are history: of those outcomes only two of
`arena.h`'s are left, for the tests take the others since VERIFY-400 and
VERIFY-402. MCDC-002 through MCDC-005 are one per
verified `core/` header that carries an unreachable defensive shape —
slice.h (`!ptr` branches), arena.h (overflow-guard subconditions),
pool.h (`!pool->arena` disjunct), and region.h (`!h->fn` hook guard).
MCDC-006 is the first `semantics/`-layer and first Shape-B entry —
`option`'s `expect` panic-on-absent branch, measured through the cover
TU `vmacros/coverage/option_cover.c`.

With five header- and module-level entries accumulated, the
namespace's recurring shape is now visible:

**The cross-stream complement.** The dominant MCDC- category, present
in all of MCDC-002 through MCDC-006, is the gcov/WP complement: gcov
measures a defensive branch as source-level uncovered, and a separate
evidence stream proves it unreachable. The *source* of unreachability
varies across three variants within this one shape. In
MCDC-002/003/004 the proof is a *type invariant* (`bytes_invariant`,
`arena_invariant`, `pool_invariant`). In MCDC-005 it is a *runtime
construction invariant* (region_register's no-NULL-hook discipline)
rather than a named predicate — a wrinkle worth flagging, because an
auditor should not expect a "region_invariant discharges this" claim
for MCDC-005. In MCDC-006 it is neither: it is a *contract-violation /
panic* branch — `option`'s `expect` dispatches to the panic handler on
the absent path, and WP models that call as non-terminating (it reports
the handler call as a recursive call that "must be unreachable"), while
gcov measures the same branch as not-executed under `CANON_NO_REQUIRE`.
MCDC-006's unreachability source is closest to MCDC-001's `contract.h
0/2` artifact — both rooted in the panic/disabled-contract machinery —
even though its evidence pattern is the MCDC-002-through-005 cross-stream
complement. The two streams complement rather than converge: gcov
instruments the source, the proof establishes reachability, and the
entry documents both. Each header's *shape* differs (the specific
defensive branch and its unreachability source); the *evidence pattern*
is identical. MCDC-006 is also the first MCDC- entry paired with a
VERIFY- entry on a **driver-verified Shape-B module** (VERIFY-014)
rather than an in-place header — the cover TU exists precisely because
the Shape-B conditions are otherwise attributed to the excluded
`_test.c` and filtered out (see `docs/vmacros.md`).

> **Correction (2026-10-20, VERIFY-039 G20).** MCDC-005's outcome is not dead
> by `region_register`'s discipline: no clause states that every slot below
> the count holds a hook, and a hook may leave a slot below its own with a
> null `fn`, as one that re-opens its `Region` does. Calls that each meet
> their contracts reach the guard's false side, and no proof stream closes it:
> MCDC-005 is a ceiling of the tests, not an instance of the complement.

**The methodology artifact.** MCDC-001 is a different shape — not a
per-header gap but the project-wide flags (`CANON_NO_REQUIRE`,
`CANON_CHECKED_FORCE_FALLBACK`, `CANON_BITS_FORCE_FALLBACK`) that
change the code under measurement to align coverage with the verified
path. The recurring `contract.h 0/2` artifact and the
`arena_debug_update_` no-op outcomes (MCDC-003 category 2) are
instances of gcov-14 instrumentation behavior on disabled-macro
expansion, traceable back to MCDC-001's methodology. MCDC-006's single
miss is downstream of the same methodology — `CANON_NO_REQUIRE` is what
removes the `expect` panic path from the measured code, which is why the
branch reads as uncovered rather than as a test gap.

**The reachable gap closed by a test.** A minority shape: an outcome
that *looks* unreachable but is a genuine test gap, closed by a
targeted test rather than documented as a deviation. MCDC-004's
line-309 closure (`arena_alloc` failing after pool_init's coarse
`arena_remaining` guard) and MCDC-003's line-510 closure
(`arena_try_alloc_aligned`'s compound return) are the instances. The
defining feature is that the entry distinguishes this from
unreachability explicitly — it was a missing test, not a provable
dead path, and the fix is a test, not a deviation record.

A future header introducing its own public `{ptr, len}` type or
analogous defensive code will need its own per-header MCDC- entry, as
stringbuf.h did (MCDC-016); its unreachability shape and number are not
transferable from the existing entries. So did each Shape-B macro module,
option's pattern followed: result (MCDC-007), vec (MCDC-010), deque
(MCDC-011) and fold (MCDC-023).

---

## MISRA-*-NNN — MISRA C:2012

The MISRA records live in `docs/deviations.md`, alongside the
unproved-goal entries cross-referenced from VERIFY-NNN. Four prefixes:

- **MISRA-DEV-NNN** (29 to date): a deviation, code that does not follow
  a guideline on purpose, with its rationale. MISRA-DEV-001 to 018 are
  suppressed in the `misra` job, by rule or at their sites (MISRA-DEV-013
  is superseded); MISRA-DEV-019 to 027 are counted and pinned
  (VERIFY-068), as are MISRA-DEV-028 (VERIFY-177) and MISRA-DEV-029
  (VERIFY-334). The `goto`s of MISRA-DEV-019 are gone since VERIFY-329.
- **MISRA-TOOL-NNN** (7, VERIFY-068): a finding of the checker's that is
  not a violation, with the evidence, from the tool's dump or its addon's
  source.
- **MISRA-CFG-NNN** (1): a limit of the checker's configuration
  (MISRA-CFG-001, the `*_impl.h` templates).
- **MISRA-SCAN-NNN** (1): the scan's scope (MISRA-SCAN-001, which headers
  are translation units).

Their shapes, now that there are enough entries to see them:

- **Deviations** come in three shapes. A design deviation is a guideline
  the design does not follow: a `void *` generic interface, a loop with an
  exit for each condition, a caller's byte buffer kept as a typed array. A
  scope deviation is a hosted convenience that exists to use what a
  guideline forbids: `util/stopwatch.h`, `util/file.h`. Verification-only
  code is code that only Frama-C sees: declarations under `__FRAMAC__`.
- **The tool's findings that are not violations** come in three shapes:
  a false positive shown from the tool itself (MISRA-TOOL-001 to 003, 005,
  006), a configuration the scan made up (MISRA-TOOL-004, as
  MISRA-CFG-001), and a whole-program rule read on a library without its
  users (MISRA-TOOL-007, as MISRA-DEV-002).

The `misra` job runs Cppcheck's MISRA addon, 2.13.0 on the pinned
`ubuntu-24.04` runner, which covers roughly 60–70% of MISRA C:2012's
guidelines and is not a qualified checker; certification-grade analysis
requires one (Astrée's RuleChecker, Polyspace, LDRA, PC-lint, Parasoft).
Since VERIFY-068's third run the job is enforced: each real finding is
pinned by file and rule with its record (`tools/misra/pins.txt`), and a
difference fails the job. A summary in the form of MISRA Compliance:2020
waits for a qualified checker (`docs/for-future.md`).

---

## When to add a section to this file

A new section earns its place when:

1. The namespace has accumulated enough entries (roughly three or
   more) to make the *shape* of its decisions visible, not just the
   shape of a single example.
2. The patterns in those entries are stable — repeated decision
   shapes, not one-offs.
3. The shape isn't already covered by an existing section or by the
   README's design philosophy.

When in doubt, leave the section pending. A "Pending evidence"
marker is more honest than a section that invents categories before
the entries demand them. The OWN-, API-, VERIFY-, and MCDC- sections have
each crossed the threshold — four sourced OWN- categories, six VERIFY-
shapes in the first records and one in every record since, three MCDC-
shapes. The MISRA records, pending while MISRA-CFG-001 stood alone
here, crossed it with VERIFY-068's sixteen: six shapes across 36
entries.

---

## What this file does not record

- **Entry counts or schedules.** How many OWN- or VERIFY- entries
  will exist at v2.0.0 is unknown; estimating it adds a forecast
  genre that decays. The stable content is the shape, not the count.
  (Where this file names entries — VERIFY-001 through 014, OWN-001
  through 004, MCDC-001 through 006 — it is recording the ones the
  category descriptions were read from, not forecasting a future total.)
- **Specific future entries.** OWN-002 and OWN-003 were
  forward-referenced from OWN-001 because each was implied by
  OWN-001's Honesty Boundary or §7 verification posture; they earned
  the reference and have since shipped. Speculation about entries not
  implied by an existing entry's Honesty Boundary or equivalent does
  not belong here — forward references earn their place only when the
  originating entry directly implies them.
- **Project roadmap.** Roadmap belongs in `RELEASES.md` (what a release waits
  for and what changed since the last), `docs/for-future.md` (what waits, and
  why) and the issue tracker. This file documents the decision-record system,
  not the project's forward plan.
- **Tooling configuration.** What checks run in CI, which provers
  are used, which suppressions are enabled — those live in
  `CMakeLists.txt`, the CI workflow file, and per-tool configuration
  files. This file references those configurations but does not
  duplicate them.

The principle behind these omissions is the same as OWN-001's:
descriptive, sourced, honest about what isn't known. Forecasts and
plans live in genres better suited to revision; decision records
live here and are not revised in place.
