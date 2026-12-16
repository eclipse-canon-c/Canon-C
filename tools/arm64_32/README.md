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

**Runs.** VERIFY-280's run 1 measures: the probe is printed, not pinned,
and the compile check reports only (`CANON_COMPILE_REPORT_ONLY`), so the
job fails only if Xcode 26.6 or its watchOS SDK is not there.
