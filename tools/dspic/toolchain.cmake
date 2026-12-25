# toolchain.cmake -- the tests for dsPIC33 with Microchip's XC-DSC, run
# under MPLAB X's simulator (tools/dspic/sim.py, VERIFY-358). Set by
# sim.py, which says what they hold:
#   CANON_DSPIC_FLAGS   the device, its family pack, and the defines of
#                       every test
#   CANON_DSPIC_LINK    linked into each test: sim.c's object with its
#                       wrappers, the configuration bits', the device's
#                       linker script, the heap and the least stack
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR dspic33)
set(CMAKE_C_COMPILER xc-dsc-gcc)
# CMake's checks compile only: they need no device's memory or simulator.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_canon_flags "$ENV{CANON_DSPIC_FLAGS}")
if(_canon_flags STREQUAL "")
  message(FATAL_ERROR "CANON_DSPIC_FLAGS is empty: run tools/dspic/sim.py")
endif()
set(CMAKE_C_FLAGS_INIT "${_canon_flags}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "$ENV{CANON_DSPIC_LINK}")
