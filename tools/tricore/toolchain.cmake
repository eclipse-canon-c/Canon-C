# toolchain.cmake -- the tests on TriCore, the cores of Infineon's AURIX
# TC2x and TC3x, with the community's GCC and newlib
# (tools/tricore/build-toolchain.sh), run on Ubuntu's QEMU
# (tools/tricore/tricore.py, VERIFY-308). Set by tricore.py, which says
# what they hold:
#   CANON_TRICORE_FLAGS  the core's flags and the defines of every test
#   CANON_TRICORE_LINK   the tests' link: the test board's memory
#                        (testboard.x), sys.c's object and
#                        tools/msp430/tmpfile.c's, and their wraps
#   CANON_TRICORE_EXEC   the command before the binary, ;-separated:
#                        tricore.py exec and the core
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR tricore)
set(CMAKE_C_COMPILER tricore-elf-gcc)
# CMake's checks compile only: they need no start file or system calls.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_canon_flags "$ENV{CANON_TRICORE_FLAGS}")
set(_canon_link "$ENV{CANON_TRICORE_LINK}")
if(_canon_flags STREQUAL "" OR _canon_link STREQUAL "")
  message(FATAL_ERROR "CANON_TRICORE_FLAGS or CANON_TRICORE_LINK is empty: run tools/tricore/tricore.py")
endif()
set(CMAKE_C_FLAGS_INIT "${_canon_flags}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_canon_link}")
set(CMAKE_CROSSCOMPILING_EMULATOR "$ENV{CANON_TRICORE_EXEC}")
