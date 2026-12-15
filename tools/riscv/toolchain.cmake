# toolchain.cmake -- the tests for bare-metal RISC-V, 32-bit and 64-bit,
# with Ubuntu's riscv64-unknown-elf-gcc and picolibc, or Gaisler's NCC
# under the same names, run on QEMU's virt machine (tools/riscv/riscv.py,
# VERIFY-211, VERIFY-276). Set by riscv.py, which says what they hold:
#   CANON_RV_FLAGS   the core's flags and the defines of every test; with
#                    Ubuntu's toolchain, picolibc's specs too
#   CANON_RV_LINK    the tests' link: picolibc's semihosting start file and
#                    library, and its linker script, its memory set inside
#                    the RAM qemu.sh gives QEMU's virt machine (64 MB from
#                    0x80000000); or, with NCC, tools/riscv/start.S and
#                    sys.c, built, and rv32.ld or rv64.ld
#   CANON_RV_QEMU    the command before the binary, ;-separated: qemu.sh
#                    and the core's QEMU
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR riscv)
set(CMAKE_C_COMPILER riscv64-unknown-elf-gcc)
# CMake's checks compile only: they need no start file or linker script.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_canon_flags "$ENV{CANON_RV_FLAGS}")
set(_canon_link "$ENV{CANON_RV_LINK}")
if(_canon_flags STREQUAL "" OR _canon_link STREQUAL "")
  message(FATAL_ERROR "CANON_RV_FLAGS or CANON_RV_LINK is empty: run tools/riscv/riscv.py")
endif()
set(CMAKE_C_FLAGS_INIT "${_canon_flags}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_canon_link}")
set(CMAKE_CROSSCOMPILING_EMULATOR "$ENV{CANON_RV_QEMU}")
