# arm64_32, watchOS's AArch64 with 32-bit pointers: `arm64_32`

arm64_32 is Apple's ABI for the Apple Watch since Series 4: AArch64 code
whose pointers, `long` and `size_t` have 32 bits, ILP32, where Apple's
other AArch64 platforms are LP64. Since watchOS 26, Apple Watch Series 9,
Ultra 2 and later run arm64 too, and since April 2026 a watch app uploaded
to the App Store must carry it; the older watches run arm64_32 alone, so an
app carries both. `2 · Platforms`' job `arm64_32` compiles Canon-C for it
(VERIFY-280). Nothing is linked or run: only a watch runs arm64_32 code,
the watchOS simulator running arm64 code on a Mac.

**The toolchain.** Apple's own, from Xcode 26.6 on GitHub's `macos-26`
image: its clang, and its watchOS SDK for the C library's headers. The job
chooses Xcode 26.6 with `DEVELOPER_DIR`, so that a new default Xcode on the
image does not move it, and compiles with `-arch arm64_32`, the SDK as
`-isysroot` and its version as `-mwatchos-version-min`. Nothing is fetched.

**The checks.** `probe.sh` reports what the toolchain is: Xcode's
version, the watchOS SDK's and clang's, the target; at it, the type sizes
and types, the byte order, and the macros that name the data model and
the architecture; whether an empty unit compiles at each optimization
level and under the project's warning flags, and of which architecture its
object is. Xcode's directory is written `<developer>` and the SDK's
`<sdk>`. With `PINS`, its output must be that file's, line for line.
`tools/embedded_compile_check.sh` then compiles every public header, as is
and with `CANON_NO_GNU_EXTENSIONS`, and every test, at `-O0`, `-Os` and
`-O2`, as for ARC. Both run under macOS's own bash, 3.2.

**Runs.** VERIFY-280's run 1 measured: the probe was printed, not
pinned, and the compile check reported only (`CANON_COMPILE_REPORT_ONLY`).
Every figure was as the record expected: Xcode 26.6 (17F113), Apple clang
21.0.0 (clang-2100.1.1.101), the watchOS 26.5 SDK (23T570); `long`,
pointers, `size_t` and `ptrdiff_t` of 4 bytes, `long long`, `double` and
`long double` of 8, plain `char` signed, `__ILP32__`, `__aarch64__` and
`__arm64__` defined and `__LP64__` not; every level and the warning flags
without a message; and 229 of 229 units compiled at each level. Its probe
printed a target line too, `arm64_32-apple-darwin25.6.0`: the driver
names the Mac's Darwin there, not watchOS. VERIFY-281 took that line out,
and `probe.pinned` is run 1's output without it, 20 lines. Enforced since
VERIFY-281: a probe line not as pinned, or a compile that fails, fails the
job.
