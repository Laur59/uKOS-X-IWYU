# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026-2027 Laurent von Allmen
#
# uKOS-X build system
# Builds the Tflite-micro library for HAZARD3 (RP2350 RISC-V core)

cmake_minimum_required(VERSION 4.0...4.5)

include(${CMAKE_CURRENT_LIST_DIR}/../cmake/common-setup.cmake)
include(${PATH_UKOS}/Ports/cmake/select-riscv-toolchain.cmake)
set(CMAKE_C_COMPILER_TARGET riscv32-unknown-elf)     # Clang only; ignored by GCC
set(CMAKE_CXX_COMPILER_TARGET riscv32-unknown-elf)

project(TFLite_HAZARD3
    DESCRIPTION "Tflite-micro static library for Hazard3"
    LANGUAGES C CXX
)

set(TFLITE_TREE RISCV64_generic)
set(TFLITE_BUILD_TYPE release)
set(CPU_SPEC -march=rv32imac -mabi=ilp32)

include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/common-build.cmake)
