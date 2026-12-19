# toolchain.cmake -- the tests for bare-metal ARC, the ARCv2 EM and HS,
# with the arc job's arc-elf32-gcc and newlib (tools/renesas/build.sh),
# run on Synopsys's QEMU for ARC (tools/arc/arc.py, VERIFY-305). Set by
# arc.py, which says what they hold:
#   CANON_ARC_FLAGS  the core's flags and the defines of every test
#   CANON_ARC_LINK   the tests' link: newlib's nSIM system calls
#                    (nsim.specs), the sizes of the heap and the stack,
#                    which the linker script places after the data, and
#                    exit.c's object, the tests' _exit and _kill
#   CANON_ARC_QEMU   the command before the binary, ;-separated: qemu.sh
#                    and the core's CPU in QEMU
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arc)
set(CMAKE_C_COMPILER arc-elf32-gcc)
# CMake's checks compile only: they need no start file or system calls.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_canon_flags "$ENV{CANON_ARC_FLAGS}")
set(_canon_link "$ENV{CANON_ARC_LINK}")
if(_canon_flags STREQUAL "" OR _canon_link STREQUAL "")
  message(FATAL_ERROR "CANON_ARC_FLAGS or CANON_ARC_LINK is empty: run tools/arc/arc.py")
endif()
set(CMAKE_C_FLAGS_INIT "${_canon_flags}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_canon_link}")
set(CMAKE_CROSSCOMPILING_EMULATOR "$ENV{CANON_ARC_QEMU}")
