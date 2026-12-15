# The tests on WebAssembly: `wasm`

The job `wasm` of `2 · Platforms` builds the tests for WebAssembly,
`wasm32-wasi`, and runs them under Node.js's WASI, preview1 (VERIFY-266):
Ubuntu 24.04's clang 18, wasi-libc and clang's WebAssembly runtime
library, and Ubuntu's Node.js, each from Ubuntu's archive. Each test of
`CMakeLists.txt` is built with the project's flags and passes when it
exits with status 0.

At `wasm32`, pointers, `long` and `size_t` are 4 bytes, `long double` is
16, IEEE's quadruple precision in software, and plain `char` is signed.
WASI has no threads, no signals, no `setjmp` and no temporary files.

| file | what |
|------|------|
| `toolchain.cmake` | CMake's toolchain file: clang 18 for `wasm32-wasi`, wasi-libc's headers alone (`-nostdlibinc`; clang would search the host's after them), and Ubuntu's Node.js with `run.mjs` to run each test |
| `run.mjs` | a test under Node's WASI, the directory CTest runs it in its root, `/`, so that its files land there; its exit status the process's |
| `pins.txt` | the tests that do not pass, and why |

Each test is built at the four build types of CMake: Debug (`-O0`),
Release (`-O3`), RelWithDebInfo (`-O2`) and MinSizeRel (`-Os`). Before
the tests, a probe checks that Node carries a program's output and exit
status, and prints the type sizes, `char`'s sign, whether the 64-bit
atomic is lock-free, and whether a file written in its directory reads
back and is removed.

**The pins**, `pins.txt`: each line a test, the build types it holds for,
and what the test does there (`not-built`, `fails N`, N the lines of its
output that begin with `FAIL`, or `times-out`), and why. A test the pins
do not name must pass. An outcome other than its pin's is a difference,
which fails the job unless the run is `--report-only`.

    python3 tools/wasm/wasm.py run [BUILD...] [--report-only]
    python3 tools/wasm/wasm.py check

`run` builds into `wasm_out/`, run from the repository's root; locally,
on Ubuntu 24.04: `clang-18`, `lld-18`, `wasi-libc`,
`libclang-rt-18-dev-wasm32` and `nodejs`. `check` is `8 · Records'`.

**Runs.** From VERIFY-266's run 1, enforced: the pins measured before it
with the same packages. The predictions and their scores are in
`docs/deviations.md`.
