cmake_minimum_required(VERSION 3.10)
project(Canon-C
    VERSION 1.3.0
    LANGUAGES C
    DESCRIPTION "Explicit semantic standard library for C99"
)

# ---------------------------------------------------------------------------
# Language standard — C99 strict, no compiler extensions
# ---------------------------------------------------------------------------
if(NOT DEFINED CMAKE_C_STANDARD)
    set(CMAKE_C_STANDARD 99)
endif()
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Always export compile commands — required for clang-tidy
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(ENABLE_SANITIZERS "Enable ASan + UBSan (GCC/Clang) or ASan (MSVC)" OFF)
option(ENABLE_FUZZING    "Enable libFuzzer fuzz targets (Clang only)"       OFF)
option(ENABLE_COVERAGE_TUS "Build MC/DC cover TUs for Shape-B macro modules (coverage job only)" OFF)
option(CANON_TESTS_AS_CXX "Compile the tests as C++, and build test/cpp/'s (21 · C++)" OFF)

# ---------------------------------------------------------------------------
# The tests as C++ (VERIFY-335)
#
# Canon-C is C99, and a C++17 program can include its headers too
# (core/primitives/types.h, "C++"). With CANON_TESTS_AS_CXX=ON each test is
# compiled as C++, at the standard of CMAKE_CXX_STANDARD, 17 if nothing
# names one, and test/cpp/'s own test is built as well (below). A test's
# second file, the definitions of the two separate-compilation tests, stays
# C, so those two link a C++ file with a C one.
#
# The tests are C, and what C++'s compilers say of C's own idioms is off for
# them: `{0}`, which -Wextra takes in C++ for members left out; designated
# initializers, C++20's, which -Wpedantic refuses before it; and two that
# Visual C++ warns of: setjmp, wherever it is called (C4611), and `(void)f;`,
# by which a test says that f may go unused, and which it takes for a call
# without its arguments (C4551), so that it may call f unused all the same
# (C4505; VERIFY-336). test/cpp/'s test includes every header and is built
# with all of these on.
# ---------------------------------------------------------------------------
if(CANON_TESTS_AS_CXX)
    enable_language(CXX)
    if(NOT CMAKE_CXX_STANDARD)
        set(CMAKE_CXX_STANDARD 17)
    endif()
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    set(CMAKE_CXX_EXTENSIONS OFF)
    if(MSVC)
        set(CANON_C_AS_CXX_FLAGS "/wd4611 /wd4551 /wd4505")
    else()
        # -x c++: Clang warns of a .c file its C++ driver takes for C++ itself
        set(CANON_C_AS_CXX_FLAGS "-x c++ -Wno-missing-field-initializers")
        if(CMAKE_CXX_STANDARD LESS 20)
            set(CANON_C_AS_CXX_FLAGS "${CANON_C_AS_CXX_FLAGS} -Wno-pedantic")
        endif()
    endif()
    message(STATUS "Canon-C: the tests as C++${CMAKE_CXX_STANDARD}")
endif()

# ---------------------------------------------------------------------------
# Lifetime tracking — Phase 1 substrate
#
# CANON_LIFETIME:
#   off    — no runtime tracking; struct layouts byte-identical to default.
#   debug  — defines CANON_LIFETIME_DEBUG. Owning modules embed a
#            lifetime_t token; borrows capture and validate it on every
#            _get, firing require_msg on use-after-reset.
#
# Default builds (off) are byte-identical to v1.2.x — no struct layout
# changes, no codegen changes, no runtime overhead. The flag is project-
# wide and must be consistent across all translation units that share
# Canon-C types — same constraint as NDEBUG. Mixing debug and release
# Canon-C objects in one binary is undefined.
#
# Compile-time ownership enforcement is provided by the DEFINE_OWNED(T)
# and DEFINE_BORROWED(T) macros in core/ownership.h — opt-in per type,
# no build flag required. For deeper static analysis (use-after-move,
# double-drop, lifetime parameters), use Frama-C, Polyspace, or LDRA
# on the source.
# ---------------------------------------------------------------------------
set(CANON_LIFETIME "off" CACHE STRING "Lifetime tracking: off, debug")
set_property(CACHE CANON_LIFETIME PROPERTY STRINGS off debug)

if(CANON_LIFETIME STREQUAL "debug")
    add_compile_definitions(CANON_LIFETIME_DEBUG)
elseif(NOT CANON_LIFETIME STREQUAL "off")
    message(FATAL_ERROR
        "CANON_LIFETIME must be 'off' or 'debug', got '${CANON_LIFETIME}'")
endif()

message(STATUS "Canon-C: CANON_LIFETIME=${CANON_LIFETIME}")

# ---------------------------------------------------------------------------
# Warning flags — per compiler
# ---------------------------------------------------------------------------
if(MSVC)
    add_compile_options(/W4 /WX
        /wd4127   # C4127: conditional expression is constant
                  # Fired by EXPECT(sizeof(...) == N) and similar
                  # compile-time-constant test assertions. Suppressed
                  # globally for test code — not a real defect here.
        /wd4996   # C4996: 'strncpy' / other "unsafe" CRT functions.
                  # contract_test.c intentionally tests boundary
                  # behaviour of standard C string functions.
        /wd4146   # C4146: unary minus applied to unsigned type.
                  # types_test.c tests deliberate unsigned negation
                  # to verify wrap-around behaviour.
        /wd4308   # C4308: negative integral constant converted to unsigned.
                  # Companion diagnostic to C4146 — same source.
    )
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# ---------------------------------------------------------------------------
# Sanitizer flags
# Mutually exclusive with fuzzing — libFuzzer manages its own instrumentation
#
# NOTE: MSVC ASan (/fsanitize=address) requires clang_rt.asan*.dll to be
# on PATH at runtime. This DLL is not automatically deployed in CI
# environments and causes exit code 0xc0000135 (DLL not found). MSVC
# builds therefore skip sanitizers entirely — memory safety on Windows
# is covered by the MSVC /W4 /WX build and by Valgrind on Linux.
#
# -fno-sanitize-recover: what UBSan finds ends the program. By default it
# prints the finding and goes on, so that a test with undefined behaviour
# passed (VERIFY-331); undefined_canary, below, holds this.
# ---------------------------------------------------------------------------
if(ENABLE_SANITIZERS AND ENABLE_FUZZING)
    message(FATAL_ERROR
        "ENABLE_SANITIZERS and ENABLE_FUZZING are mutually exclusive. "
        "libFuzzer manages its own sanitizer instrumentation.")
endif()

if(ENABLE_SANITIZERS)
    if(MSVC)
        # Intentionally skipped — see note above.
        message(STATUS "MSVC detected: skipping ASan (DLL deployment not supported in CI)")
    else()
        # GCC/Clang: ASan + UBSan
        add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

# ---------------------------------------------------------------------------
# Fuzzing flags — Clang only
# ---------------------------------------------------------------------------
if(ENABLE_FUZZING)
    if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR
            "ENABLE_FUZZING requires Clang. "
            "Current compiler: ${CMAKE_C_COMPILER_ID}")
    endif()
    add_compile_options(-fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# ---------------------------------------------------------------------------
# libatomic, where the 64-bit atomic needs it (VERIFY-095)
#
# lifetime.h's token counter is a 64-bit atomic. On a target with no
# lock-free one (32-bit PowerPC among them) GCC compiles it to a call of
# __atomic_fetch_add_8, which GCC's libatomic provides on Linux, and the
# tests are then linked with it. Where the program links without it
# (x86, x86-64, AArch64, s390x), nothing is added; MSVC's level of the
# ladder uses none of these builtins and is not checked. Under a toolchain
# whose checks compile without linking (tools/cortexm/toolchain.cmake's),
# the first check passes and nothing is added either: on bare metal, the
# README's "CANON_LIFETIME_DEBUG without 64-bit atomics" says what to do.
# ---------------------------------------------------------------------------
set(CANON_C_LIBATOMIC "")
if(NOT MSVC)
    include(CheckCSourceCompiles)
    include(CMakePushCheckState)
    set(canon_c_atomic64_src_ "
#include <stdint.h>
uint64_t canon_c_counter_ = 1;
int main(void)
{
    return (int)__atomic_fetch_add(&canon_c_counter_, (uint64_t)1,
                                   __ATOMIC_RELAXED);
}
")
    check_c_source_compiles("${canon_c_atomic64_src_}" CANON_C_ATOMIC64_LINKS)
    if(NOT CANON_C_ATOMIC64_LINKS)
        cmake_push_check_state()
        list(APPEND CMAKE_REQUIRED_LIBRARIES atomic)
        check_c_source_compiles("${canon_c_atomic64_src_}" CANON_C_ATOMIC64_LINKS_LIBATOMIC)
        cmake_pop_check_state()
        if(CANON_C_ATOMIC64_LINKS_LIBATOMIC)
            set(CANON_C_LIBATOMIC atomic)
            message(STATUS "Canon-C: the tests are linked with libatomic")
        endif()
    endif()
endif()

enable_testing()

# ---------------------------------------------------------------------------
# Helper: canon_c_test(NAME <n> SRC <path> INCLUDES <dirs...> [FUZZABLE])
#
# Always registers a unit test binary.
#
# When FUZZABLE is present and ENABLE_FUZZING=ON, also registers a fuzz
# twin named fuzz_<n> from the same source file, compiled with
# CANON_FUZZING defined. The source file gates on this:
#
#   #ifdef CANON_FUZZING
#     int LLVMFuzzerTestOneInput(...) { ... }   // fuzz entry point
#   #else
#     int main(void) { ... }                    // unit test entry point
#   #endif
#
# All special cases (libm, forced assertions, include quirks) are handled
# inside the source file — not here. The one exception is libatomic, which
# a source file cannot ask for: each test binary is linked with it where
# CANON_C_LIBATOMIC, set above, names it.
#
# Usage:
#   canon_c_test(
#       NAME     checked_test
#       SRC      test/core/primitives/checked_test.c
#       INCLUDES core/primitives
#       FUZZABLE
#   )
#
#   canon_c_test(
#       NAME     contract_test
#       SRC      test/core/primitives/contract_test.c
#       INCLUDES core/primitives
#   )
# ---------------------------------------------------------------------------
function(canon_c_test)
    cmake_parse_arguments(T "FUZZABLE" "NAME" "SRC;INCLUDES" ${ARGN})

    # --- As C++: the test's own file, not its second (CANON_TESTS_AS_CXX) ---
    if(CANON_TESTS_AS_CXX)
        list(GET T_SRC 0 canon_test_file_)
        set_source_files_properties(${canon_test_file_} PROPERTIES
            LANGUAGE CXX COMPILE_FLAGS "${CANON_C_AS_CXX_FLAGS}")
    endif()

    # --- Unit test binary ---------------------------------------------------
    add_executable(${T_NAME} ${T_SRC})

    foreach(inc IN LISTS T_INCLUDES)
        target_include_directories(${T_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/${inc})
    endforeach()
    if(CANON_C_LIBATOMIC)
        target_link_libraries(${T_NAME} PRIVATE ${CANON_C_LIBATOMIC})
    endif()

    # --- MinGW's GCC: a test that longjmps has no cold parts (see below) ----
    if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
        list(GET T_SRC 0 canon_test_file_)
        file(STRINGS ${canon_test_file_} canon_jumps_
             REGEX "^#include (<setjmp|\"test/support/fires)[.]h")
        if(canon_jumps_)
            target_compile_options(${T_NAME} PRIVATE -fno-reorder-blocks-and-partition)
        endif()
    endif()

    # Stopped after five minutes, wherever ctest runs, and failed: a test that
    # waited for ever held a job for hours (VERIFY-404). The slowest takes 11 s
    # under an emulator.
    add_test(NAME ${T_NAME} COMMAND ${T_NAME})
    set_tests_properties(${T_NAME} PROPERTIES TIMEOUT 300)

    # --- Fuzz twin (only when FUZZABLE and ENABLE_FUZZING=ON) ---------------
    if(T_FUZZABLE AND ENABLE_FUZZING)
        set(FUZZ_NAME "fuzz_${T_NAME}")

        add_executable(${FUZZ_NAME} ${T_SRC})

        foreach(inc IN LISTS T_INCLUDES)
            target_include_directories(${FUZZ_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/${inc})
        endforeach()
        if(CANON_C_LIBATOMIC)
            target_link_libraries(${FUZZ_NAME} PRIVATE ${CANON_C_LIBATOMIC})
        endif()

        # Activates LLVMFuzzerTestOneInput, suppresses main()
        target_compile_definitions(${FUZZ_NAME} PRIVATE CANON_FUZZING)

        # Link against libFuzzer
        target_link_options(${FUZZ_NAME} PRIVATE -fsanitize=fuzzer)

        # 30s CTest timeout — -max_total_time=25 leaves 5s margin
        add_test(NAME ${FUZZ_NAME} COMMAND ${FUZZ_NAME} -max_total_time=25)
        set_tests_properties(${FUZZ_NAME} PROPERTIES TIMEOUT 30)
    endif()
endfunction()

# ---------------------------------------------------------------------------
# The sanitized builds' canary (VERIFY-331)
#
# One program, run twice: with an argument it does nothing wrong and must
# succeed; without, it overflows an int and must fail, which it does only
# where what UBSan finds ends the program. abort_on_error=0: on macOS the
# sanitizers abort instead of exiting, and CTest counts an abort as a
# failure even of a test that is expected to fail.
# ---------------------------------------------------------------------------
if((ENABLE_SANITIZERS AND NOT MSVC) OR ENABLE_FUZZING)
    add_executable(undefined_canary test/support/undefined_canary.c)
    add_test(NAME undefined_canary_quiet COMMAND undefined_canary quiet)
    add_test(NAME undefined_canary COMMAND undefined_canary)
    set_tests_properties(undefined_canary PROPERTIES
        WILL_FAIL TRUE
        ENVIRONMENT "ASAN_OPTIONS=abort_on_error=0;UBSAN_OPTIONS=abort_on_error=0")
endif()

# ---------------------------------------------------------------------------
# core/primitives/ tests
#
# Note on INCLUDES:
#   - "core/primitives" is always included so that flat includes like
#     #include "bits.h" resolve correctly.
#   - "." (repo root) is added for any header that uses a path-qualified
#     include such as #include "core/primitives/types.h". This affects
#     compare.h, ptr.h, and any future header that follows the same
#     convention.
# ---------------------------------------------------------------------------

canon_c_test(
    NAME     bits_test
    SRC      test/core/primitives/bits_test.c
    INCLUDES core/primitives
    FUZZABLE
)

canon_c_test(
    NAME     checked_test
    SRC      test/core/primitives/checked_test.c
    INCLUDES core/primitives
    FUZZABLE
)

# saturating.h's thirty functions against their exact results, computed in
# 128 bits (VERIFY-311); its fuzz twin on arbitrary 64-bit operands.
canon_c_test(
    NAME     saturating_test
    SRC      test/core/primitives/saturating_test.c
    INCLUDES core/primitives
    FUZZABLE
)

canon_c_test(
    NAME     compare_test
    SRC      test/core/primitives/compare_test.c
    INCLUDES core/primitives .
    FUZZABLE
)

canon_c_test(
    NAME     contract_test
    SRC      test/core/primitives/contract_test.c
    INCLUDES core/primitives
)

canon_c_test(
    NAME     sizes_test
    SRC      test/core/primitives/sizes_test.c
    INCLUDES core/primitives
)

canon_c_test(
    NAME     types_test
    SRC      test/core/primitives/types_test.c
    INCLUDES core/primitives
)

canon_c_test(
    NAME     ptr_test
    SRC      test/core/primitives/ptr_test.c
    INCLUDES core/primitives .
    FUZZABLE
)

# lifetime_test exercises the SEQUENTIAL properties of the token generator —
# the ones VERIFY-021's ACSL contract claims. It defines CANON_LIFETIME_DEBUG
# itself rather than taking it from the build, so it runs in the ordinary
# ctest suite; the concurrent behaviour of the same counter is covered
# separately by test/concurrency/lifetime_token_test.c, which is deliberately
# NOT a ctest. Not FUZZABLE: the only input is a pointer the function casts
# but never dereferences, so there is no byte stream to fuzz.
canon_c_test(
    NAME     lifetime_test
    SRC      test/core/primitives/lifetime_test.c
    INCLUDES core/primitives .
)

# ---------------------------------------------------------------------------
# core/ tests                          — uncomment when ready (v1.3.0)
# ---------------------------------------------------------------------------
canon_c_test(
    NAME arena_test 
    SRC test/core/arena_test.c 
    INCLUDES core/primitives core . 
    FUZZABLE
)

canon_c_test(
    NAME pool_test      
    SRC test/core/pool_test.c      
    INCLUDES core/primitives core .
    FUZZABLE 
)

canon_c_test(
    NAME slice_test 
    SRC test/core/slice_test.c 
    INCLUDES core/primitives core . 
    FUZZABLE
)

canon_c_test(
    NAME scope_test 
    SRC test/core/scope_test.c 
    INCLUDES core/primitives core .
)

canon_c_test(
    NAME region_test 
    SRC test/core/region_test.c 
    INCLUDES core/primitives core .
)

canon_c_test(
    NAME memory_test 
    SRC test/core/memory_test.c 
    INCLUDES core/primitives core . 
    FUZZABLE
)

canon_c_test(
    NAME ownership_test 
    SRC test/core/ownership_test.c 
    INCLUDES core/primitives core .
)

# ---------------------------------------------------------------------------
# semantics/ tests                     — uncomment when ready (v1.3.0)
# ---------------------------------------------------------------------------

canon_c_test(
    NAME option_test 
    SRC test/semantics/option_test.c 
    INCLUDES core/primitives core semantics . 
    FUZZABLE
)

canon_c_test(
    NAME result_test 
    SRC test/semantics/result_test.c 
    INCLUDES core/primitives core semantics . 
    FUZZABLE
)

canon_c_test(
    NAME borrow_test
    SRC  test/semantics/borrow_test.c
    INCLUDES core/primitives core semantics .
    FUZZABLE
)

# Under MinGW-w64 at x86-64, longjmp unwinds to the frame that setjmp was
# given, and Windows stops the program with STATUS_BAD_STACK (0xC0000028) if
# it passes that frame unmet. GCC describes the frame of a function's cold
# part at another address than the function's, so a longjmp out of a call in
# the cold part, to a setjmp in the same function, never meets it. A contract
# that fails is such a call where GCC puts it inline and holds it for cold,
# for the abort() after the handler: GCC 16.2 does so once in contract_test
# at -O2 and -O3 with NDEBUG, GCC 13 never (VERIFY-361). The tests that
# longjmp out of a contract's handler are built without cold parts there, and
# else as any program is: canon_c_test gives the flag to each that includes
# <setjmp.h> or test/support/fires.h. From VERIFY-152 to VERIFY-360 they had
# mingw-w64's switch __USE_MINGW_SETJMP_NON_SEH, with which longjmp unwinds
# nothing. The mingw job says whether its GCC still needs the flag
# (tools/mingw/cold.sh).

canon_c_test(
    NAME diag_test
    SRC  test/semantics/diag_test.c
    INCLUDES core/primitives core semantics .
    FUZZABLE
)

canon_c_test(
    NAME error_test  
    SRC test/semantics/error_test.c  
    INCLUDES core/primitives core semantics .
)

# ---------------------------------------------------------------------------
# data/ tests                          — uncomment when ready (v1.3.0)
# ---------------------------------------------------------------------------
canon_c_test(
    NAME vec_test            
    SRC test/data/vec_test.c            
    INCLUDES core/primitives core semantics data . 
    FUZZABLE
)

canon_c_test(
    NAME     vec_fmt_test
    SRC      test/data/vec_fmt_test.c
    INCLUDES core/primitives core semantics data .
)

canon_c_test(
    NAME     deque_test
    SRC      test/data/deque_test.c
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

canon_c_test(
    NAME     hashmap_test
    SRC      test/data/hashmap_test.c
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

# VERIFY-054: two maps in one translation unit, the per-map option and
# result names, hashmap_range.h, hashmap_fmt.h, the alignment refusal and
# the load cap at small capacities; none of these was built before.
canon_c_test(
    NAME     hashmap_multi_test
    SRC      test/data/hashmap_multi_test.c
    INCLUDES core/primitives core semantics data .
)

canon_c_test(
    NAME     array_test
    SRC      test/data/array_test.c
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

canon_c_test(
    NAME     stack_test
    SRC      test/data/stack_test.c
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

canon_c_test(
    NAME     queue_test
    SRC      test/data/queue_test.c
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

canon_c_test(
    NAME     const_correctness_test
    SRC      test/integration/const_correctness_test.c
    INCLUDES core/primitives core semantics data algo util util/str .
)

canon_c_test(
    NAME     header_combination_test
    SRC      test/integration/header_combination_test.c
    INCLUDES core/primitives core semantics data algo util util/str .
)

# VERIFY-049 S1: the separate-compilation path (DECLARE_* in a shared header,
# DEFINE_* in a second translation unit) of vec, stack, deque and queue.
# Two sources, linked: the test must find every definition through the
# declarations alone.
canon_c_test(
    NAME     separate_compilation_test
    SRC      test/integration/separate_compilation_test.c
             test/integration/separate_compilation_defs.c
    INCLUDES core/primitives core semantics data test/integration .
)

# VERIFY-054: hashmap's separate-compilation path (hashmap_decl.h in a
# shared header, hashmap_defn.h in a definitions file that does not include
# it), used through the declarations alone.
canon_c_test(
    NAME     hashmap_separate_test
    SRC      test/integration/hashmap_separate_test.c
             test/integration/hashmap_separate_defs.c
    INCLUDES core/primitives core semantics data test/integration .
)

# VERIFY-071: what Canon-C needs of the C implementation beyond what C
# guarantees (docs/implementation-defined.md), checked where the tests run.
canon_c_test(
    NAME     impl_defined_test
    SRC      test/integration/impl_defined_test.c
    INCLUDES core/primitives core semantics data algo util .
)

# The AUTOSAR Classic adapter (integrations/autosar/canon_autosar.h), with
# stand-in AUTOSAR headers. Built twice: boolean as unsigned char (AUTOSAR
# 4.3.1) with every DET ID configured, and boolean as _Bool (R22-11) with the
# IDs at their defaults. See test/integrations/autosar/autosar_test.c.
canon_c_test(
    NAME     autosar_test
    SRC      test/integrations/autosar/autosar_test.c
    INCLUDES core/primitives core semantics integrations/autosar test/integrations/autosar/stubs .
)

canon_c_test(
    NAME     autosar_bool_test
    SRC      test/integrations/autosar/autosar_test.c
    INCLUDES core/primitives core semantics integrations/autosar test/integrations/autosar/stubs .
)
target_compile_definitions(autosar_bool_test PRIVATE
    CANON_AUTOSAR_STUB_BOOLEAN_BOOL CANON_AUTOSAR_TEST_DEFAULTS)

canon_c_test(
    NAME     priority_queue_test
    SRC      test/data/priority_queue_test.c
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

canon_c_test(
    NAME     bitset_test
    SRC      test/data/bitset_test.c
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

canon_c_test(
    NAME     stringbuf_test
    SRC      test/data/stringbuf_test.c
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

canon_c_test(
    NAME     range_test
    SRC      test/data/range_test.c
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

# ---------------------------------------------------------------------------
# data/convenience/ tests              — uncomment when ready (v1.3.0)
# ---------------------------------------------------------------------------

canon_c_test(
    NAME     dynvec_test
    SRC      test/data/convenience/dynvec_test.c
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

canon_c_test(
    NAME     smallvec_test
    SRC      test/data/convenience/smallvec_test.c
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

canon_c_test(
    NAME dynstring_test 
    SRC test/data/convenience/dynstring_test.c 
    INCLUDES core/primitives core semantics data .
    FUZZABLE
)

# ---------------------------------------------------------------------------
# algo/ tests                          — uncomment when ready (v1.3.0)
# ---------------------------------------------------------------------------

canon_c_test(
    NAME     map_test
    SRC      test/algo/map_test.c
    INCLUDES core/primitives core semantics data algo .
    FUZZABLE
)

canon_c_test(
    NAME     filter_test
    SRC      test/algo/filter_test.c
    INCLUDES core/primitives core semantics data algo .
    FUZZABLE
)

canon_c_test(
    NAME     fold_test
    SRC      test/algo/fold_test.c
    INCLUDES core/primitives core semantics data algo .
    FUZZABLE
)

canon_c_test(
    NAME     find_test
    SRC      test/algo/find_test.c
    INCLUDES core/primitives core semantics data algo .
    FUZZABLE
)

canon_c_test(
    NAME     any_all_test
    SRC      test/algo/any_all_test.c
    INCLUDES core/primitives core semantics data algo .
    FUZZABLE

)

canon_c_test(
    NAME     sort_test
    SRC      test/algo/sort_test.c
    INCLUDES core/primitives core semantics data algo .
    FUZZABLE
)

canon_c_test(
    NAME     search_test
    SRC      test/algo/search_test.c
    INCLUDES core/primitives core semantics data algo .
    FUZZABLE
)

canon_c_test(
    NAME     unique_test
    SRC      test/algo/unique_test.c
    INCLUDES core/primitives core semantics data algo .
    FUZZABLE
)

canon_c_test(
    NAME     reverse_test
    SRC      test/algo/reverse_test.c
    INCLUDES core/primitives core semantics data algo .
    FUZZABLE
)

# ---------------------------------------------------------------------------
# util/ tests                          — uncomment when ready (v1.3.0)
# High-value fuzz targets: parse, string, stringbuf, hashmap
# ---------------------------------------------------------------------------

canon_c_test(
    NAME str_test 
    SRC test/util/str_test.c 
    INCLUDES core/primitives core semantics util . 
    FUZZABLE
)

canon_c_test(
    NAME str_split_test 
    SRC test/util/str_split_test.c 
    INCLUDES core/primitives core semantics util . 
    FUZZABLE
)

canon_c_test(
    NAME str_join_test 
    SRC test/util/str_join_test.c 
    INCLUDES core/primitives core semantics util . 
    FUZZABLE
)

canon_c_test(
    NAME str_view_test 
    SRC test/util/str_view_test.c 
    INCLUDES core/primitives core semantics util . 
    FUZZABLE
)

canon_c_test(
    NAME intern_test 
    SRC test/util/intern_test.c 
    INCLUDES core/primitives core semantics util .
    FUZZABLE
)

canon_c_test(
    NAME log_test 
    SRC test/util/log_test.c 
    INCLUDES core/primitives core semantics util .
)

canon_c_test(
    NAME file_test 
    SRC test/util/file_test.c 
    INCLUDES core/primitives core semantics data algo util .
)

canon_c_test(
    NAME parse_test 
    SRC test/util/parse_test.c 
    INCLUDES core/primitives core semantics data algo util .
    FUZZABLE
)

canon_c_test(
    NAME stopwatch_test   
    SRC test/util/stopwatch_test.c   
    INCLUDES core/primitives core .
)

canon_c_test(
    NAME random_test 
    SRC test/util/random_test.c 
    INCLUDES core/primitives core . 
    FUZZABLE
)

# crc.h's thirteen CRCs against the catalogue's check values and residues,
# AUTOSAR's published results and a bit-by-bit reference (VERIFY-317); its
# fuzz twin on arbitrary bytes, split where the first byte says.
canon_c_test(
    NAME     crc_test
    SRC      test/util/crc_test.c
    INCLUDES core/primitives core .
    FUZZABLE
)

# ---------------------------------------------------------------------------
# MC/DC cover TUs — built ONLY by the coverage job (-DENABLE_COVERAGE_TUS=ON)
#
# Shape-B macro modules (option, and later result/vec/deque/fold) instantiate
# their generated functions at the CANON_*(T) call site. In a _test.c that
# site is inside test/, so gcov stamps the conditions to the test file and the
# coverage filter (--remove '*/test/*') deletes them. These cover TUs
# re-instantiate the same module OUTSIDE test/ so the conditions survive.
#
# These are NOT ctests: not registered with add_test(), not fuzzed, not built
# by the default build / valgrind / fuzzing / lifetime jobs. The coverage job
# builds them with the same -DCANON_NO_REQUIRE -DNDEBUG --coverage
# -fcondition-coverage flags as the rest of the coverage build, then runs each
# binary directly to emit its .gcda. Explicit targets only — never file(GLOB),
# per docs/vmacros.md build isolation.
# ---------------------------------------------------------------------------
if(ENABLE_COVERAGE_TUS)
    add_executable(option_cover vmacros/coverage/option_cover.c)
    target_include_directories(option_cover PRIVATE
        ${CMAKE_SOURCE_DIR}/core/primitives
        ${CMAKE_SOURCE_DIR}/core
        ${CMAKE_SOURCE_DIR}/semantics
        ${CMAKE_SOURCE_DIR})
    # Match the WP run's flags exactly (option_verify.h used both):
    # CANON_NO_REQUIRE also arrives via the coverage job's global C flags,
    # but NDEBUG does not (CMAKE_BUILD_TYPE=Debug omits it) — set both here
    # so the measured condition set equals WP's goal set regardless of the
    # job's flag string.
    target_compile_definitions(option_cover PRIVATE CANON_NO_REQUIRE NDEBUG)
 
    add_executable(result_cover vmacros/coverage/result_cover.c)
    target_include_directories(result_cover PRIVATE
        ${CMAKE_SOURCE_DIR}/core/primitives
        ${CMAKE_SOURCE_DIR}/core
        ${CMAKE_SOURCE_DIR}/semantics
        ${CMAKE_SOURCE_DIR})
    # Match the WP run's flags exactly (result_verify.h uses both):
    # CANON_NO_REQUIRE also arrives via the coverage job's global C flags,
    # but NDEBUG does not (CMAKE_BUILD_TYPE=Debug omits it) — set both here
    # so the measured condition set equals WP's goal set regardless of the
    # job's flag string. (Same rationale as option_cover.)
    target_compile_definitions(result_cover PRIVATE CANON_NO_REQUIRE NDEBUG)
 
    add_executable(vec_cover vmacros/coverage/vec_cover.c)
    target_include_directories(vec_cover PRIVATE
        ${CMAKE_SOURCE_DIR}/core/primitives
        ${CMAKE_SOURCE_DIR}/core
        ${CMAKE_SOURCE_DIR}/semantics
        ${CMAKE_SOURCE_DIR}/data
        ${CMAKE_SOURCE_DIR})
    # Match the WP run's flags exactly (vec_verify.h uses both) — same
    # rationale as option_cover / result_cover. First data/-layer cover TU:
    # includes the vec.h facade (slice + byte views) so data/ joins the
    # include-dir list. The global coverage flags also carry
    # CANON_CHECKED_FORCE_FALLBACK, which is correct here too: vec routes
    # size arithmetic through checked_add/checked_mul, and the fallback
    # path is the one WP verified (MCDC-010 measures what VERIFY-018 proved).
    target_compile_definitions(vec_cover PRIVATE CANON_NO_REQUIRE NDEBUG)

    add_executable(deque_cover vmacros/coverage/deque_cover.c)
    target_include_directories(deque_cover PRIVATE
        ${CMAKE_SOURCE_DIR}/core/primitives
        ${CMAKE_SOURCE_DIR}/core
        ${CMAKE_SOURCE_DIR}/semantics
        ${CMAKE_SOURCE_DIR}/data
        ${CMAKE_SOURCE_DIR})
    # Match the WP run's flags exactly (deque_verify.h uses both) — same
    # rationale as the three cover TUs above. Unlike vec_cover, the global
    # CANON_CHECKED_FORCE_FALLBACK is irrelevant here: deque does no size
    # arithmetic through checked.h and does not pull it into its closure at
    # all (the same fact that makes MCDC-011 predict zero justification
    # rows — vec's U1/U2 were both !checked_mul legs).
    target_compile_definitions(deque_cover PRIVATE CANON_NO_REQUIRE NDEBUG)

    add_executable(vec_range_cover vmacros/coverage/vec_range_cover.c)
    target_include_directories(vec_range_cover PRIVATE
        ${CMAKE_SOURCE_DIR}/core/primitives
        ${CMAKE_SOURCE_DIR}/core
        ${CMAKE_SOURCE_DIR}/semantics
        ${CMAKE_SOURCE_DIR}/data
        ${CMAKE_SOURCE_DIR})
    # MCDC-017: vec_range.h's conditions, stamped to this TU's two
    # instantiation lines (int and u64) instead of to test/data/vec_test.c,
    # which the coverage filter removes. Flags as frama-c-vec-range's run.
    target_compile_definitions(vec_range_cover PRIVATE CANON_NO_REQUIRE NDEBUG)

    add_executable(vec_fmt_cover vmacros/coverage/vec_fmt_cover.c)
    target_include_directories(vec_fmt_cover PRIVATE
        ${CMAKE_SOURCE_DIR}/core/primitives
        ${CMAKE_SOURCE_DIR}/core
        ${CMAKE_SOURCE_DIR}/semantics
        ${CMAKE_SOURCE_DIR}/data
        ${CMAKE_SOURCE_DIR})
    # MCDC-018: vec_fmt.h's conditions, stamped to this TU's instantiation
    # line instead of to test/data/vec_fmt_test.c. Flags as frama-c-vec-fmt's.
    target_compile_definitions(vec_fmt_cover PRIVATE CANON_NO_REQUIRE NDEBUG)

    add_executable(stack_cover vmacros/coverage/stack_cover.c
                               test/support/stack_cover_vec.c)
    target_include_directories(stack_cover PRIVATE
        ${CMAKE_SOURCE_DIR}/core/primitives
        ${CMAKE_SOURCE_DIR}/core
        ${CMAKE_SOURCE_DIR}/semantics
        ${CMAKE_SOURCE_DIR}/data
        ${CMAKE_SOURCE_DIR})
    # MCDC-019: stack.h's conditions alone; vec is defined in the second
    # source, under test/, whose rows the coverage table filters out.
    target_compile_definitions(stack_cover PRIVATE CANON_NO_REQUIRE NDEBUG)

    add_executable(array_cover vmacros/coverage/array_cover.c
                               test/support/array_cover_option.c)
    target_include_directories(array_cover PRIVATE
        ${CMAKE_SOURCE_DIR}/core/primitives
        ${CMAKE_SOURCE_DIR}/core
        ${CMAKE_SOURCE_DIR}/semantics
        ${CMAKE_SOURCE_DIR}/data
        ${CMAKE_SOURCE_DIR})
    # MCDC-020: array.h's conditions alone; option is defined in the second
    # source, under test/, whose rows the coverage table filters out.
    target_compile_definitions(array_cover PRIVATE CANON_NO_REQUIRE NDEBUG)

    add_executable(fold_cover vmacros/coverage/fold_cover.c)
    target_include_directories(fold_cover PRIVATE
        ${CMAKE_SOURCE_DIR}/core/primitives
        ${CMAKE_SOURCE_DIR}/core
        ${CMAKE_SOURCE_DIR}/semantics
        ${CMAKE_SOURCE_DIR})
    # MCDC-023: fold.h's conditions, stamped to this file's lines.
    target_compile_definitions(fold_cover PRIVATE CANON_NO_REQUIRE NDEBUG)

    add_executable(algo_typed_cover vmacros/coverage/algo_typed_cover.c)
    target_include_directories(algo_typed_cover PRIVATE
        ${CMAKE_SOURCE_DIR}/core/primitives
        ${CMAKE_SOURCE_DIR}/core
        ${CMAKE_SOURCE_DIR}/semantics
        ${CMAKE_SOURCE_DIR})
    # MCDC-022: those of algo/'s other typed functions.
    target_compile_definitions(algo_typed_cover PRIVATE CANON_NO_REQUIRE NDEBUG)

    # MCDC-025 to MCDC-028 (VERIFY-382): the macros that no cover TU measured,
    # dynvec.h's, smallvec.h's, those of four headers that make functions at a
    # type, and those that expand where they are used. Each exits with the
    # number of its expectations that failed.
    foreach(name IN ITEMS dynvec_cover smallvec_cover typed_cover callsite_cover)
        add_executable(${name} vmacros/coverage/${name}.c)
        target_include_directories(${name} PRIVATE
            ${CMAKE_SOURCE_DIR}/core/primitives
            ${CMAKE_SOURCE_DIR}/core
            ${CMAKE_SOURCE_DIR}/semantics
            ${CMAKE_SOURCE_DIR}/data
            ${CMAKE_SOURCE_DIR})
        target_compile_definitions(${name} PRIVATE CANON_NO_REQUIRE)
    endforeach()
    target_compile_definitions(dynvec_cover PRIVATE NDEBUG)
    target_compile_definitions(smallvec_cover PRIVATE NDEBUG)
    target_compile_definitions(typed_cover PRIVATE NDEBUG)

    message(STATUS "Canon-C: coverage cover-TUs enabled (option_cover, result_cover, vec_cover, deque_cover, vec_range_cover, vec_fmt_cover, stack_cover, array_cover, fold_cover, algo_typed_cover, dynvec_cover, smallvec_cover, typed_cover, callsite_cover)")
 
endif()

# ---------------------------------------------------------------------------
# test/cpp/ — Canon-C in a C++ program (VERIFY-335; CANON_TESTS_AS_CXX only)
#
# One program of two C++ files and a C one, built twice: with the C++
# standard library's headers after Canon-C's, and before them.
# CANON_CPP_NO_STD=ON leaves those out, for a target that has none.
# ---------------------------------------------------------------------------
if(CANON_TESTS_AS_CXX)
    option(CANON_CPP_NO_STD "Build test/cpp/ without the C++ standard library" OFF)
    foreach(name IN ITEMS cpp_test cpp_test_std_first)
        add_executable(${name} test/cpp/cpp_test.cpp test/cpp/cpp_test_defs.cpp test/cpp/cpp_test_c.c)
        target_include_directories(${name} PRIVATE ${CMAKE_SOURCE_DIR})
        if(CANON_C_LIBATOMIC)
            target_link_libraries(${name} PRIVATE ${CANON_C_LIBATOMIC})
        endif()
        if(CANON_CPP_NO_STD)
            target_compile_definitions(${name} PRIVATE CANON_CPP_NO_STD)
        endif()
        if(MINGW AND CMAKE_C_COMPILER_ID STREQUAL "GNU")   # its C file longjmps, as contract_test, above
            target_compile_options(${name} PRIVATE -fno-reorder-blocks-and-partition)
        endif()
        add_test(NAME ${name} COMMAND ${name})
        set_tests_properties(${name} PROPERTIES TIMEOUT 300)
    endforeach()
    target_compile_definitions(cpp_test_std_first PRIVATE CANON_CPP_STD_FIRST)

    # The types a container or a Result takes and refuses: each case a file
    # that must compile with one type and must not with the other, built by
    # CTest, which reads the library's message (cpp_elements.cpp). Not under a
    # cross compiler, whose runner takes each test for a target's program.
    # The cases typed_ give algo/'s typed macros an array of one type and the
    # name of another, which each compiler refuses in words of its own; the
    # four that copy elements also refuse a type C++ copies with code.
    if(NOT CMAKE_CROSSCOMPILING)
        set(copying typed_filter typed_reverse typed_sort typed_unique)
        foreach(case IN ITEMS vec deque array priority_queue dynvec smallvec hashmap_key hashmap_value
                              result_value result_error result_decl sort reverse unique filter
                              typed_any_all typed_find typed_fold typed_map typed_search ${copying})
            set(elements Plain Owner)
            if(case MATCHES "^typed_")
                set(elements Plain Other)
                if(case IN_LIST copying)
                    list(APPEND elements Owner)
                endif()
            endif()
            foreach(element IN LISTS elements)
                set(target cpp_${case}_of_${element})
                add_library(${target} OBJECT EXCLUDE_FROM_ALL test/cpp/cpp_elements.cpp)
                target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR})
                target_compile_definitions(${target} PRIVATE CASE_${case} ELEMENT=${element})
                # each makes functions and calls none
                if(MSVC)
                    target_compile_options(${target} PRIVATE /wd4505)
                else()
                    target_compile_options(${target} PRIVATE -Wno-unused-function)
                endif()
                add_test(NAME ${target} COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
                                                --config $<CONFIG> --target ${target})
                set_tests_properties(${target} PROPERTIES RUN_SERIAL TRUE)
            endforeach()
            if("Owner" IN_LIST elements)
                set_tests_properties(cpp_${case}_of_Owner PROPERTIES
                    PASS_REGULAR_EXPRESSION "must be trivially copyable")
            endif()
            if("Other" IN_LIST elements)
                set_tests_properties(cpp_${case}_of_Other PROPERTIES WILL_FAIL TRUE)
            endif()
        endforeach()
    endif()
endif()
