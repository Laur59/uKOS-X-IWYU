# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026-2027 Laurent von Allmen
#
# uKOS-X build system
# Builds EigenMath library for Hazard3

cmake_minimum_required(VERSION 4.0...4.5)

# Include common build setup
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/common-setup.cmake)
include(${PATH_UKOS}/Ports/cmake/select-riscv-toolchain.cmake)
set(CMAKE_C_COMPILER_TARGET riscv32-unknown-elf)   # Clang only; ignored by GCC

project(EigenMath_HAZARD3
    DESCRIPTION "EigenMath static library for Hazard3"
    LANGUAGES C
)

set(FLAGS_FP -mabi=ilp32)
set(CPU_SPEC -march=rv32imac_zicsr_zifencei_zba_zbb_zbs_zbkb_zcb)
set(FLAGS_UKOS SECURE_S)

# Include the shared template with all build logic
include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/common-build.cmake)
