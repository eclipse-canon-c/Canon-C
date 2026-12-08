# tools/leon/toolchain.cmake -- the tests for SPARC, LEON3 and ERC32, with
# sparc-elf-gcc and newlib, built from Ubuntu's sources by
# tools/renesas/build.sh, and run on QEMU's leon3_generic through qemu.sh
# or on GDB's ERC32 simulator through sis.sh (tools/leon/leon.py,
# VERIFY-207, VERIFY-208). leon.py sets CANON_LEON_FLAGS,
# CANON_LEON_SUPPORT (start.o, sys.o, tmpfile.o and link.ld, for the core)
# and CANON_LEON_RUN.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR sparc)
set(CMAKE_C_COMPILER sparc-elf-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_canon_flags "$ENV{CANON_LEON_FLAGS}")
set(_canon_support "$ENV{CANON_LEON_SUPPORT}")
if(_canon_flags STREQUAL "" OR _canon_support STREQUAL "")
  message(FATAL_ERROR "CANON_LEON_FLAGS or CANON_LEON_SUPPORT is empty: run tools/leon/leon.py")
endif()
set(CMAKE_C_FLAGS_INIT "${_canon_flags}")
# The start file, the system calls and tools/msp430/tmpfile.c's tmpfile(),
# a stream in memory, there being no file system.
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "-nostartfiles -T ${_canon_support}/link.ld ${_canon_support}/start.o ${_canon_support}/sys.o ${_canon_support}/tmpfile.o -Wl,--wrap=tmpfile")
# sparc-elf's GCC links no C library of its own accord (its *lib spec is
# empty): newlib's, by name, after everything else.
set(CMAKE_C_STANDARD_LIBRARIES "-lc")
set(CMAKE_CROSSCOMPILING_EMULATOR "$ENV{CANON_LEON_RUN}")
