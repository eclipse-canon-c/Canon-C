# tools/mips/toolchain.cmake -- the tests for MIPS, with mips-elf-gcc and
# newlib, built from Ubuntu's sources by tools/renesas/build.sh, and run on
# QEMU's malta through qemu.sh (tools/mips/mips.py, VERIFY-209). mips.py
# sets CANON_MIPS_FLAGS, CANON_MIPS_SUPPORT (start.o, sys.o and link.ld)
# and CANON_MIPS_RUN.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR mips)
set(CMAKE_C_COMPILER mips-elf-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_canon_flags "$ENV{CANON_MIPS_FLAGS}")
set(_canon_support "$ENV{CANON_MIPS_SUPPORT}")
if(_canon_flags STREQUAL "" OR _canon_support STREQUAL "")
  message(FATAL_ERROR "CANON_MIPS_FLAGS or CANON_MIPS_SUPPORT is empty: run tools/mips/mips.py")
endif()
set(CMAKE_C_FLAGS_INIT "${_canon_flags}")
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "-nostartfiles -T ${_canon_support}/link.ld ${_canon_support}/start.o ${_canon_support}/sys.o")
# mips-elf's GCC links no C library of its own accord (its *lib spec is
# empty): newlib's, by name, after everything else.
set(CMAKE_C_STANDARD_LIBRARIES "-lc")
set(CMAKE_CROSSCOMPILING_EMULATOR "$ENV{CANON_MIPS_RUN}")
