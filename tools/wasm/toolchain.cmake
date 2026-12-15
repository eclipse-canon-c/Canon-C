# toolchain.cmake -- the tests for WebAssembly, wasm32-wasi, with Ubuntu's
# clang 18 and wasi-libc, run under Ubuntu's Node.js and its WASI
# (tools/wasm/run.mjs, tools/wasm/wasm.py, VERIFY-266).
set(CMAKE_SYSTEM_NAME Generic)   # CMake 3.28 has no WASI platform
set(CMAKE_SYSTEM_PROCESSOR wasm32)
set(CMAKE_C_COMPILER clang-18)
set(CMAKE_C_COMPILER_TARGET wasm32-wasi)
# wasi-libc's headers, and none of the host's: clang 18 searches
# /usr/local/include and /usr/include after /usr/include/wasm32-wasi, so a
# header wasi-libc lacks, setjmp.h among them, would come from the host's
# C library. clang's own headers stay.
set(CMAKE_C_FLAGS_INIT "-nostdlibinc -isystem /usr/include/wasm32-wasi")
# Ubuntu's Node.js, by its path: a runner's own Node comes first on its PATH.
set(CMAKE_CROSSCOMPILING_EMULATOR "/usr/bin/node;--no-warnings;${CMAKE_CURRENT_LIST_DIR}/run.mjs")
