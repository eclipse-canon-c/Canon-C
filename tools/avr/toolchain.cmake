# toolchain.cmake -- the tests for AVR, an ATmega1284P, with Ubuntu 26.04's
# avr-gcc and avr-libc, run under simavr (tools/avr/avr.py, VERIFY-213).
# Set by avr.py, which says what they hold:
#   CANON_AVR_FLAGS   the MCU's flags, -mdouble=64 among them, and the
#                     defines of every test
#   CANON_AVR_LINK    linked into each test: support.c's object, with its
#                     -Wl,--wrap=exit -Wl,--wrap=abort
#   CANON_AVR_SIM     the command before the binary, ;-separated: simavr,
#                     the MCU and its clock
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR avr)
set(CMAKE_C_COMPILER avr-gcc)
# CMake's checks compile only: they need no start file or simulator.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_canon_flags "$ENV{CANON_AVR_FLAGS}")
if(_canon_flags STREQUAL "")
  message(FATAL_ERROR "CANON_AVR_FLAGS is empty: run tools/avr/avr.py")
endif()
# The MCU's flags reach the link too (CMake passes the C flags there), so
# that -mmcu selects the MCU's start file, libraries and memory.
set(CMAKE_C_FLAGS_INIT "${_canon_flags}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "$ENV{CANON_AVR_LINK}")
set(CMAKE_CROSSCOMPILING_EMULATOR "$ENV{CANON_AVR_SIM}")
