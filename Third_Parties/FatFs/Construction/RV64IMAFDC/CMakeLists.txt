# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen
#
# uKOS-X build system
# Builds FatFs library for RISC-V64

cmake_minimum_required(VERSION 4.0...4.5)

# Include common build setup
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/common-setup.cmake)
include(${PATH_UKOS}/Ports/cmake/select-riscv-toolchain.cmake)
set(CMAKE_C_COMPILER_TARGET riscv64-unknown-elf)   # Clang only; ignored by GCC

project(FatFs_RV64IMAFDC
    DESCRIPTION "FatFs static library for RISC-V64"
    LANGUAGES C
)

set(FLAGS_FP -mabi=lp64d)
set(CPU_SPEC -march=rv64imafdc_zicsr_zifencei -mcmodel=medany)

# Include the shared template with all build logic
include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/common-build.cmake)
