# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2027 Laurent von Allmen
#
# Purpose:
#   Common CMake file to build EigenMath library for uKOS-X.
#
# Build description:
#   Shared template to build EigenMath static library for a given core
#   Requires: CORE_NAME to be defined before including this file
#
# Reproducibility:
#   This build definition is intended to be deterministic and reproducible.
#   Given identical source inputs, build configuration, toolchain versions,
#   and build environment, the produced static libraries are expected to be
#   bit-for-bit identical.
#
#   The build does not embed wall-clock timestamps. Where applicable,
#   SOURCE_DATE_EPOCH is expected to be honored by all toolchain components.

# Extract core name from project name with strict validation
# Use PROJECT_NAME (current subproject) not CMAKE_PROJECT_NAME (top-level project)
if(PROJECT_NAME MATCHES "^EigenMath_(.+)$")
    set(CORE_NAME ${CMAKE_MATCH_1})
    message("Building EigenMath for core: ${CORE_NAME}")
else()
    message(FATAL_ERROR "Project name '${PROJECT_NAME}' does not follow expected naming convention.\n"
                        "Expected format: EigenMath_<CORE_NAME> (e.g., EigenMath_CORTEX_M4)")
endif()
set(VALID_ARM_CORE_NAMES CORTEX_M3 CORTEX_M4 CORTEX_M7 CORTEX_M33 CORTEX_M55 CORTEX_M85)

# Deterministic archives and a git-derived SOURCE_DATE_EPOCH
include(${PATH_UKOS}/Ports/cmake/reproducible.cmake)
ukos_reproducible_build()

# Define the path to the EigenMath source
set(EIGENMATH_SYS_DIR ${PATH_EIGENMATH}/Construction/System)
set(EIGENMATH_SRC_DIR ${PATH_EIGENMATH}/EigenMath-current/src)
if(NOT EXISTS "${EIGENMATH_SRC_DIR}/prototypes.h")
    message(FATAL_ERROR "EigenMath source not found at ${EIGENMATH_SRC_DIR}.\n"
                        "Configure Third_Parties/EigenMath first: it fetches the upstream repository.")
endif()
message(STATUS "Using EigenMath source at ${EIGENMATH_SRC_DIR}")

# Collect the upstream .c files (sorted by file(GLOB)). main.c is the desktop
# front end and readfile.c needs a POSIX file layer: Construction/System/eigenMath.c
# replaces both.
file(GLOB EIGENMATH_SOURCES RELATIVE "${EIGENMATH_SRC_DIR}" "${EIGENMATH_SRC_DIR}/*.c")
list(REMOVE_ITEM EIGENMATH_SOURCES main.c readfile.c)
# Make CMake reconfigure automatically if source directory contents change
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${EIGENMATH_SRC_DIR}")

# The upstream .c files include no header at all: they are meant to be compiled as a
# single unit behind defs.h and prototypes.h. Generate that unit. defs.h is ours
# (Construction/System, sizes reduced for embedded systems), found there because that
# directory precedes the upstream one in the include path; the clone stays untouched.
set(EIGENMATH_UNIT "${CMAKE_CURRENT_BINARY_DIR}/eigenMath_lib.c")
list(TRANSFORM EIGENMATH_SOURCES REPLACE "^(.+)$" "#include \"\\1\"" OUTPUT_VARIABLE EIGENMATH_INCLUDES)
list(JOIN EIGENMATH_INCLUDES "\n" EIGENMATH_INCLUDES)
file(CONFIGURE
    OUTPUT  "${EIGENMATH_UNIT}"
    CONTENT "#include \"defs.h\"\n#include \"prototypes.h\"\n@EIGENMATH_INCLUDES@\n"
    @ONLY
)

# Create unique target name for CMake (to avoid conflicts when building all cores)
# But keep output filename as libEigenMath.a
set(TARGET_LIB EigenMath_${CORE_NAME})
# The libm directory holds the double-precision functions some C libraries lack, under
# private names: a single archive serves newlib, picolibc and LLVM libc.
add_library(${TARGET_LIB} STATIC
    ${EIGENMATH_SYS_DIR}/headerEigenMath.c
    ${EIGENMATH_SYS_DIR}/eigenMath.c
    ${EIGENMATH_SYS_DIR}/eigenMath_setjmp.c
    ${EIGENMATH_SYS_DIR}/libm/__cos.c
    ${EIGENMATH_SYS_DIR}/libm/__sin.c
    ${EIGENMATH_SYS_DIR}/libm/acos.c
    ${EIGENMATH_SYS_DIR}/libm/acosh.c
    ${EIGENMATH_SYS_DIR}/libm/asin.c
    ${EIGENMATH_SYS_DIR}/libm/asinh.c
    ${EIGENMATH_SYS_DIR}/libm/atanh.c
    ${EIGENMATH_SYS_DIR}/libm/erf.c
    ${EIGENMATH_SYS_DIR}/libm/lgamma.c
    ${EIGENMATH_SYS_DIR}/libm/tgamma.c
    ${EIGENMATH_UNIT}
)

target_include_directories(${TARGET_LIB} PRIVATE
    ${PATH_UKOS}
    ${PATH_UKOS}/OS
    ${PATH_UKOS}/OS/Includes
    ${PATH_UKOS}/OS/Lib_generics
    ${PATH_UKOS}/OS/Lib_peripherals
    ${PATH_UKOS}/OS/Lib_serials
    ${PATH_UKOS}/OS/Lib_kernels
    ${PATH_UKOS}/Ports/EquatesModels/Generic/Runtime
)
target_include_directories(${TARGET_LIB} SYSTEM PRIVATE
    ${EIGENMATH_SYS_DIR}
    ${EIGENMATH_SRC_DIR}
)

# Build OPTS_UKOS as a proper list
list(APPEND OPTS_UKOS
    -std=c23
    ${CPU_SPEC}
    ${FLAGS_FP}
)

# M_PI and M_E are not part of ISO C, so not every C library declares them
target_compile_definitions(${TARGET_LIB} PRIVATE
    THIRD_PARTY_S
    ${FLAGS_UKOS}
    _DEFAULT_SOURCE
    M_PI=3.14159265358979323846
    M_E=2.71828182845904523536
)

# -fshort-enums: the consumers compile with it (Ports/cmake/system.cmake,
# Applications/cmake/application.cmake). arm-none-eabi-gcc packs enums
# implicitly; Clang and RISC-V GCC do not.
# -ffp-contract=off: what GCC does under -std=c23, while Clang would fuse a*b+c
# on the cores with a hardware FMA and round differently.
# No single-precision-constant flag: EigenMath computes in double only.
target_compile_options(${TARGET_LIB} PRIVATE
    ${OPTS_UKOS}
    -fshort-enums
    -ffp-contract=off
    -Wall
    -Wno-pedantic
    $<$<C_COMPILER_ID:GNU>:-Wlogical-op>
    $<$<C_COMPILER_ID:GNU>:-Wno-maybe-uninitialized>
    -Wno-missing-braces
    -Wno-misleading-indentation
    -Wno-char-subscripts
)

if(CORE_NAME IN_LIST VALID_ARM_CORE_NAMES)
    target_compile_options(${TARGET_LIB} PRIVATE
        $<$<C_COMPILER_ID:GNU>:-mpoke-function-name>
    )
endif()

set_target_properties(${TARGET_LIB} PROPERTIES
    OUTPUT_NAME "EigenMath"
)

# Strip unnecessary symbols after build
add_custom_command(TARGET ${TARGET_LIB}
    POST_BUILD
    COMMAND ${CMAKE_STRIP} -D --strip-unneeded $<TARGET_FILE:${TARGET_LIB}>
)

# Post-build notification
add_custom_command(TARGET ${TARGET_LIB}
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E echo "──────────────────────────────────────────"
    COMMAND ${CMAKE_COMMAND} -E echo "🎉 Build Complete: ${PROJECT_NAME}"
    COMMAND ${CMAKE_COMMAND} -E echo "📦 Output: libEigenMath.a"
    COMMAND ${CMAKE_COMMAND} -E echo "🔧 Core: ${CORE_NAME}"
    COMMAND ${CMAKE_COMMAND} -E echo "──────────────────────────────────────────"
)
