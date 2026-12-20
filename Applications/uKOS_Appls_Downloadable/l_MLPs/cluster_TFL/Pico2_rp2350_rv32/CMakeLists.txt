# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen

cmake_minimum_required(VERSION 4.0...4.5)

# Applications CMake module setup
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/../../../../cmake")

include(set-project-paths)

include(${PATH_UKOS}/Ports/cmake/select-riscv-toolchain.cmake)

project(
    cluster_TFL
    VERSION 1.0
    LANGUAGES CXX C
)

# Microcontroller description (mandatory variables)
set(SOC rp2350_rv32)
set(CORE HAZARD3)

# Target
set(BOARD Pico2_rp2350_rv32)
set(VARIANT Variant_Test)

# Extra compilation options
add_compile_options(-g3 # includes extra information for debugger
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    -Os # optimisation
)

# Architecture define and the matching TFLite generic header tree.
# The RISC-V generic headers are ISA-independent and shared by rv32 and rv64.
add_compile_definitions(
    $<$<COMPILE_LANGUAGE:CXX>:TF_LITE_STATIC_MEMORY=1>
    $<$<COMPILE_LANGUAGE:CXX>:RISCV>
    # The HAZARD3 libTFLite.a is built size-optimised (release) to fit the Pico2's
    # small ~116 KB app region; that strips error strings (no MicroPrintf symbol).
    # The app must strip too, otherwise its op-resolver references MicroPrintf.
    $<$<COMPILE_LANGUAGE:CXX>:TF_LITE_STRIP_ERROR_STRINGS>
    $<$<COMPILE_LANGUAGE:CXX>:NDEBUG>
)
set(TFLITE_GENERIC RISCV64_generic)

set(PATH_INCLUDES
    ${PATH_TP_LIBRARY}/Tflite-micro/Generic/${TFLITE_GENERIC}
    ${PATH_TP_LIBRARY}/Tflite-micro/Generic/${TFLITE_GENERIC}/third_party/flatbuffers/include
    ${PATH_TP_LIBRARY}/Tflite-micro/Generic/${TFLITE_GENERIC}/third_party/gemmlowp
)
find_library(MYLIB TFLite ${PATH_TP_LIBRARY}/Tflite-micro/${CORE})

include(common)
