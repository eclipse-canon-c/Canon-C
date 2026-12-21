# ThreadX's cmake/linux.cmake at -m32 (VERIFY-320's probe measured it;
# VERIFY-321 builds the adapter's tests with it), as ThreadX's own
# regression tests build its Linux port (test/tx/cmake/CMakeLists.txt adds
# -m32 to every compile and link). linux.cmake writes its flags to CMake's
# cache, forced, so -m32 cannot be added from the command line; this is the
# file with it added. Everything else is linux.cmake's, for a project in C
# and assembly, which ThreadX's is.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR i686)

set(CMAKE_C_COMPILER gcc)

set(THREADX_ARCH "linux")
set(THREADX_TOOLCHAIN "gnu")

set(LINUX_FLAGS "-m32 -g -pthread")

set(CMAKE_C_FLAGS   "${LINUX_FLAGS} " CACHE INTERNAL "c compiler flags")
set(CMAKE_ASM_FLAGS "${LINUX_FLAGS} -x assembler-with-cpp" CACHE INTERNAL "asm compiler flags")
set(CMAKE_EXE_LINKER_FLAGS "${LINUX_FLAGS} -Wl,--gc-sections" CACHE INTERNAL "exe link flags")

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
