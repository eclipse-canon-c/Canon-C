# toolchain.cmake -- the tests for bare-metal RISC-V, 32-bit and 64-bit,
# with Ubuntu's riscv64-unknown-elf-gcc and picolibc, run on QEMU's virt
# machine (tools/riscv/riscv.py, VERIFY-211). Set by riscv.py, which says
# what they hold:
#   CANON_RV_FLAGS   the core's flags, and the defines of every test
#   CANON_RV_QEMU    the command before the binary, ;-separated: qemu.sh
#                    and the core's QEMU
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR riscv)
set(CMAKE_C_COMPILER riscv64-unknown-elf-gcc)
# CMake's checks compile only: they need no start file or linker script.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_canon_flags "$ENV{CANON_RV_FLAGS}")
if(_canon_flags STREQUAL "")
  message(FATAL_ERROR "CANON_RV_FLAGS is empty: run tools/riscv/riscv.py")
endif()
set(CMAKE_C_FLAGS_INIT "${_canon_flags} --specs=picolibc.specs")
# picolibc's semihosting start file and library, which carry the output,
# the files and main's status to QEMU, and picolibc's linker script, its
# memory set inside the RAM qemu.sh gives QEMU's virt machine (64 MB from
# 0x80000000): 16 MB of "flash" from 0x80000000, then 16 MB of RAM, a
# 256 KB stack among it. riscv.py's LINK links its probe the same way: the
# two must stay the same.
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "--oslib=semihost --crt0=semihost -Wl,--defsym=__flash=0x80000000 -Wl,--defsym=__flash_size=0x1000000 -Wl,--defsym=__ram=0x81000000 -Wl,--defsym=__ram_size=0x1000000 -Wl,--defsym=__stack_size=0x40000")
set(CMAKE_CROSSCOMPILING_EMULATOR "$ENV{CANON_RV_QEMU}")
