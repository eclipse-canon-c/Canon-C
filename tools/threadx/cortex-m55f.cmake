# ThreadX's cmake/cortex_m55.cmake, its Cortex-M55 port, for the core
# Canon-C's tests run as m55 under QEMU's mps3-an547, in its Secure state
# (tools/cortexm/cortexm.py): hard float with the core's FPU and MVE, as
# cortexm.py builds Canon-C and as cortex_m55.cmake has it; and
# TX_SINGLE_MODE_SECURE, the port's mode for ThreadX wholly in the Secure
# state, with no Non-secure side to call into it (its tx_port.h)
# (VERIFY-325). Laid out as cortex-m4f.cmake, for the reason it gives.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR cortex-m55)

set(THREADX_ARCH "cortex_m55")
set(THREADX_TOOLCHAIN "gnu")

set(MCPU_FLAGS "-mthumb -mcpu=cortex-m55")
set(VFP_FLAGS "-mfloat-abi=hard -mfpu=auto")
set(SPEC_FLAGS "--specs=nosys.specs")
set(PORT_FLAGS "-DTX_SINGLE_MODE_SECURE")

set(CMAKE_C_COMPILER arm-none-eabi-gcc)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_FLAGS   "${MCPU_FLAGS} ${VFP_FLAGS} ${PORT_FLAGS} ${SPEC_FLAGS} -fdata-sections -ffunction-sections -mlong-calls" CACHE INTERNAL "c compiler flags")
set(CMAKE_ASM_FLAGS "${MCPU_FLAGS} ${VFP_FLAGS} ${PORT_FLAGS} -x assembler-with-cpp" CACHE INTERNAL "asm compiler flags")
set(CMAKE_EXE_LINKER_FLAGS "${MCPU_FLAGS} -Wl,--gc-sections" CACHE INTERNAL "exe link flags")
