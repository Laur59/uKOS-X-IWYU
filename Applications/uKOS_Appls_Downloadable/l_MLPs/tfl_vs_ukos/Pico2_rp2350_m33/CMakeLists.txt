# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2027 Laurent von Allmen

cmake_minimum_required(VERSION 4.0...4.5)

# Applications CMake module setup
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/../../../../cmake")

include(set-project-paths)

include(${PATH_UKOS}/Ports/cmake/select-arm-toolchain.cmake)

project(
    tfl_vs_ukos
    VERSION 1.0
    LANGUAGES CXX C
)

# Microcontroller description (mandatory variables)
set(SOC rp2350_m33)
set(CORE CORTEX_M33)

# Target
set(BOARD Pico2_rp2350_m33)
set(VARIANT Variant_Test)

# Extra compilation options
add_compile_options(-g3 # includes extra information for debugger
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    -Os # optimisation
)

# Architecture define and the matching TFLite generic header tree.
add_compile_definitions(
    $<$<COMPILE_LANGUAGE:CXX>:TF_LITE_STATIC_MEMORY=1>
    $<$<COMPILE_LANGUAGE:CXX>:CORTEX>
)
set(TFLITE_GENERIC CORTEX_M_generic)

set(PATH_INCLUDES
    ${PATH_TP_LIBRARY}/Tflite-micro/Generic/${TFLITE_GENERIC}
    ${PATH_TP_LIBRARY}/Tflite-micro/Generic/${TFLITE_GENERIC}/third_party/flatbuffers/include
    ${PATH_TP_LIBRARY}/Tflite-micro/Generic/${TFLITE_GENERIC}/third_party/gemmlowp
)
find_library(MYLIB TFLite ${PATH_TP_LIBRARY}/Tflite-micro/${CORE})

include(common)
