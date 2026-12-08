# tools/xtensa/toolchain.cmake -- the tests for ESP8266's core, the LX106,
# with Ubuntu's xtensa-lx106-elf-gcc and picolibc, run on QEMU's sim
# machine through qemu.sh (tools/xtensa/xtensa.py, VERIFY-210). xtensa.py
# sets CANON_XTENSA_FLAGS (picolibc's specs among them), CANON_XTENSA_SUPPORT
# (start.o, sys.o, libcanon_libgcc.a and link.ld) and CANON_XTENSA_RUN.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR xtensa)
set(CMAKE_C_COMPILER xtensa-lx106-elf-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_canon_flags "$ENV{CANON_XTENSA_FLAGS}")
set(_canon_support "$ENV{CANON_XTENSA_SUPPORT}")
if(_canon_flags STREQUAL "" OR _canon_support STREQUAL "")
  message(FATAL_ERROR "CANON_XTENSA_FLAGS or CANON_XTENSA_SUPPORT is empty: run tools/xtensa/xtensa.py")
endif()
set(CMAKE_C_FLAGS_INIT "${_canon_flags}")
# picolibc's start file that calls exit with main's status; the start,
# the system calls and the routines Ubuntu's libgcc lacks, which picolibc's
# specs link with libgcc and libc in one group (--oslib).
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "--crt0=hosted -T ${_canon_support}/link.ld ${_canon_support}/start.o ${_canon_support}/sys.o -L${_canon_support} --oslib=canon_libgcc")
set(CMAKE_CROSSCOMPILING_EMULATOR "$ENV{CANON_XTENSA_RUN}")
