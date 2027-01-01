# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026-2027 Laurent von Allmen
#
# uKOS-X build system
# Builds the Tflite-micro library for Cortex-M7

cmake_minimum_required(VERSION 4.0...4.5)

include(${CMAKE_CURRENT_LIST_DIR}/../cmake/common-setup.cmake)
include(${PATH_UKOS}/Ports/cmake/select-arm-toolchain.cmake)
set(CMAKE_C_COMPILER_TARGET thumbv7em-unknown-none-eabihf)     # Clang only; ignored by GCC
set(CMAKE_CXX_COMPILER_TARGET thumbv7em-unknown-none-eabihf)

project(TFLite_CORTEX_M7
    DESCRIPTION "Tflite-micro static library for Cortex_M7"
    LANGUAGES C CXX
)

set(TFLITE_TREE CORTEX_M_generic)
set(TFLITE_BUILD_TYPE debug)
set(CPU_SPEC -mcpu=cortex-m7 -mfloat-abi=hard)
set(CMSIS_DEVICE ARMCM7)
set(TFLITE_DEFS CPU_M7=1)

include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/common-build.cmake)
