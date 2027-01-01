# Contributing to Eclipse Canon-C

Thanks for your interest in this project. This document says what a
contribution needs before it can be accepted, then defines the project's
**rules for community contributions**, to ensure clarity, consistency, and
maintainability.

---

## Before You Contribute

Eclipse Canon-C is an Eclipse Foundation project
(<https://projects.eclipse.org/projects/iot.threadx.canon-c>). It follows the
[Eclipse Foundation Development Process](https://www.eclipse.org/projects/dev_process/)
and the
[Eclipse IP Policy](https://www.eclipse.org/org/documents/Eclipse_IP_Policy.pdf),
and this repository is subject to the Foundation's
[Terms of Use](https://www.eclipse.org/legal/terms-of-use/).

### Eclipse Contributor Agreement

Every contributor who is not a committer of the project must have signed the
[Eclipse Contributor Agreement](https://www.eclipse.org/legal/ECA.php) (ECA).
It is signed once, electronically, for all Eclipse Foundation projects:

1. Create an [Eclipse Foundation account](https://accounts.eclipse.org/user/register).
2. Sign the ECA with it.
3. Make your commits with your real name and the email address of that
   account:

   ```
   git config user.name "Your Name"
   git config user.email "the address of your Eclipse account"
   ```

The ECA records that each of your contributions meets the
[Developer Certificate of Origin](https://www.eclipse.org/legal/dco/) (DCO).
A pull request whose commits' author has no ECA on file, under the address in
the commits, cannot be merged.

Contributions are made under the project's licence: see
[LICENSE](LICENSE) and [NOTICE.md](NOTICE.md).

### Contributions Made with AI

They are welcome, under the Foundation's
[guidelines on generative AI](https://www.eclipse.org/projects/guidelines/genai/)
and this project's [AI-USAGE.md](AI-USAGE.md):

- **You are the author.** The commit carries your name and address, never a
  tool's; you have read the change, understand it, and answer for it.
- **The tool is named** in a trailer of the commit message,
  `Assisted-by: PROVIDER MODEL-FAMILY (VERSION)`.
- **A file that is largely generated says so** in its header, as the
  library's own files do: `core/arena.h` shows the form.

### Where to Ask

- Design and coordination: the mailing list
  [canon-c-dev](https://accounts.eclipse.org/mailing-list/canon-c-dev).
- Bugs and proposals: this repository's
  [issues](https://github.com/eclipse-canon-c/Canon-C/issues).
- Vulnerabilities: privately, as [SECURITY.md](SECURITY.md) says, never in a
  public issue.

Everyone taking part follows the Eclipse Foundation's
[Community Code of Conduct](https://github.com/eclipse-canon-c/.github/blob/main/CODE_OF_CONDUCT.md).

---

## Module Acceptance Criteria

A module may be accepted if it can justify itself as:

1. **Foundational**
   - Clearly required in most non-trivial C programs.
   - Reduces boilerplate or mechanical complexity.
   - Composes with other modules cleanly.

2. **Optional but Isolated**
   - Provides convenience or utility.
   - Has no hidden dependencies or side effects.
   - Does not violate the dependency hierarchy.

---

## Coding Rules

- No hidden allocation.
- No global state.
- No implicit ownership.
- No clever tricks or macros that obscure intent.
- All function behavior must be explicit in headers.
- Header-only by default; ".c" files require explicit justification.
- No system-`<limits.h>` symbols (`CHAR_BIT`, `INT_MAX`, `UCHAR_MAX`, ...) —
  see Platform Requirement Rules.
- A header is C99, and a C++17 compiler must take it too. A value of a
  structure is `CANON_VALUE_(T, ...)`, a zero one `CANON_ZERO_(T)` or
  `CANON_ZERO_INIT_`, not a compound literal or `{0}`
  (`core/primitives/types.h`, "C++"); `21 · C++` checks it.
- A contract, `require_msg` or `ensure_msg`, has a test that breaks it and
  names its message, with `EXPECT_FIRES` or `EXPECT_ENSURES` of
  `test/support/fires.h`. `8 · Records` fails on one that has none
  (`tools/contract_tests.py`).

---

## Dependency Rules

Modules must obey the dependency hierarchy:

core → semantics → data → algo → util


- No upward dependencies.
- No circular dependencies.
- Every module must be independently usable.

---

## Platform Requirement Rules

Platform requirements mirror the dependency hierarchy: a header inherits
the contracts of everything it includes, and must guard any **new**
requirement it introduces — at its origin, once.

- Tier 0 (8-bit bytes, C99 exact-width types, a 4-byte `float` and an
  8-byte `double`) is enforced in `types.h`. Every header inherits it by
  inclusion.
- Tier 1 (`size_t` >= 32 bits) is enforced in `sizes.h`, beside the size
  literals that need it.
- Tier 2 (hosted libc: working malloc, retargeted stdio, OS clocks —
  memory.h, data/convenience, file.h, log, parse.h, stopwatch.h) is enforced
  by documentation at origin, not guards: hosted-ness is a runtime/link
  property the preprocessor cannot test (`__STDC_HOSTED__` tracks a
  compilation mode — newlib bare-metal reports 1 — not whether malloc
  works). The linker enforces the rest.
- CI checks the guards where they bite: `tools/avr_tier_check.sh` (job
  `embedded`) compiles the Tier 0 headers at AVR's 16-bit `size_t` and
  expects every Tier 1 header refused by `sizes.h`'s `#error`. A new
  Tier 1 header belongs in its `TIER1` list.
- Never duplicate a guard downstream. Never centralize guards in a shared
  platform header. One requirement, one home, inherited by inclusion.
- Guards testing a macro's **value** must gate on `defined()` first:
  `#if defined(SIZE_MAX) && (SIZE_MAX < 0xFFFFFFFF)`. Static analyzers
  that do not expand system headers treat unknown identifiers as 0 and
  would fire the error on healthy targets. Guards testing **existence**
  (`!defined(UINT8_MAX)`) already branch correctly.
- Tier guards are not overridable. Tuning constants use the
  `#ifndef CANON_*` override pattern; contracts do not.

### `<limits.h>` and the former limits.h

Until VERIFY-140, `core/primitives/limits.h` shadowed the system
`<limits.h>` under the build's `-I core/primitives` flag (angle includes
search `-I` before system directories; MSVC `/I` likewise). It was split,
as the author chose: the integer type limits and the platform information
into `types.h` (Tier 0), the size literals, alignments and capacity
constants into `sizes.h` (Tier 1), and the pointer-tagging constants into
`ptr.h`; `limits.h` is gone, with no header in its place. The rules it
gave stand:

- No Canon-C header, test, or doc example uses symbols only the system
  `<limits.h>` provides: `CHAR_BIT`, `INT_MAX`, `INT_MIN`, `UCHAR_MAX`, etc.
- All limits come from `<stdint.h>` (`INT32_MAX`, `SIZE_MAX`, ...), which
  suffices, or from `types.h`'s names for them (`CANON_U8_MAX` …
  `CANON_ISIZE_MIN`).
- `types.h` enforces 8-bit bytes by implication from `uint8_t`'s existence
  (C99 7.18.1.1), without `CHAR_BIT`.

Re-audit (run from the repo root; both should return only comments and
documentation):

```bash
grep -rn '#include <limits.h>' --include='*.h' --include='*.c' .
grep -rnE '\b(CHAR_BIT|SCHAR_MIN|SCHAR_MAX|UCHAR_MAX|CHAR_MIN|CHAR_MAX|MB_LEN_MAX|SHRT_MIN|SHRT_MAX|USHRT_MAX|INT_MIN|INT_MAX|UINT_MAX|LONG_MIN|LONG_MAX|ULONG_MAX|LLONG_MIN|LLONG_MAX|ULLONG_MAX)\b' \
  --include='*.h' --include='*.c' .
```

### Header names

A header found by its bare name, under `-I` for its directory, shadows
the system header of that name: `limits.h` did (above), and `util/time.h`
shadowed `<time.h>` under `-I util` (VERIFY-110) until VERIFY-143 renamed
it `util/stopwatch.h`. No header of the library takes the name of a C
library header (C89 to C23), of a POSIX one, or of a common platform's
(glibc's, the BSDs', MSVC's, Windows'): `tools/header_names.py` holds the
names and checks every header (job `8 · Records`). Three known clashes
remain, listed in the tool with the header each clashes with:
`core/memory.h` (`<memory.h>`), `semantics/error.h` (glibc's `<error.h>`)
and `algo/search/search.h` (POSIX's `<search.h>`). The list only shrinks:
a header renamed, its entry is removed, as the check then requires;
adding one is a decision, recorded in `docs/deviations.md`.

---

## CI

The workflows are numbered by what they check: build and test, platforms,
analysis, proofs by layer, records, probes. `.github/workflows/README.md`
maps each file, says which jobs fail a push, and says where a new test,
verified unit or platform check goes. Every proof job, MISRA, coverage,
CompCert and the embedded checks post their results as annotations on the
run's page. Keep each workflow file under GitHub's 500 KB limit; the
`workflow-size` job enforces it.

A figure that CI holds to a pin, a proof's goals or a header's size, stands
in the documents too. Where a change moves it, the pin and the pages change
in the same push: `python3 tools/trace/trace.py write` makes the tables that a
script makes, `docs/traceability.md`'s and `docs/history.md`'s among them, and
`python3 tools/doc_tables.py check` names each other figure that differs.
`8 · Records` runs both.

## Submission Process

1. Fork the repository.
2. Create your module in the appropriate layer.
3. Write clear headers with:
   - Module purpose
   - Dependencies
   - Memory/failure guarantees
4. Submit a pull request with explanation of:
   - Why the module is foundational or optional
   - How it fits into the hierarchy
   - Any guarantees or limitations

PRs violating these rules will be returned with feedback.

---

## The Semantic Freeze (from v2.0.0)

The library's names, signatures and behaviour are frozen from v2.0.0 on,
which is not yet released (`RELEASES.md`). Until then a change may break a
program written for v1.3.0, where its record gives the reason; it adds its
line to "Since v1.3.0" in `RELEASES.md`, which says what to write instead:
`python3 tools/since/since.py check` names each function, macro, type or
setting of v1.3.0 that is gone or changed and is not there yet, and
`8 · Records` runs it.

From v2.0.0 on, for every module it contains:

Allowed changes:
- Comments
- Documentation
- Typo fixes
- Bug fixes that do not alter semantics or signatures
- Changes inside a function that its caller cannot observe

Disallowed changes:
- Signature changes
- Ownership changes
- Lifetime changes
- Hidden behavior
- New dependencies

Breaking changes require a new major release.
