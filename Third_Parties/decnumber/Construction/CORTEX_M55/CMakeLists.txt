# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen
#
# uKOS-X build system
# Builds decnumber library for Cortex-M55

cmake_minimum_required(VERSION 4.0...4.5)

# Include common build setup
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/common-setup.cmake)
include(${PATH_UKOS}/Ports/cmake/select-arm-toolchain.cmake)
set(CMAKE_C_COMPILER_TARGET thumbv8.1m.main-unknown-none-eabihf)   # Clang only; ignored by GCC

project(DecNumber_CORTEX_M55
    DESCRIPTION "decnumber static library for Cortex_M55"
    LANGUAGES C
)

set(FLAGS_FP -mfloat-abi=hard -mfpu=fpv5-sp-d16)
set(CPU_SPEC -mcpu=cortex-m55 -mthumb)
set(FLAGS_UKOS SECURE_S)

# Include the shared template with all build logic
include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/common-build.cmake)
