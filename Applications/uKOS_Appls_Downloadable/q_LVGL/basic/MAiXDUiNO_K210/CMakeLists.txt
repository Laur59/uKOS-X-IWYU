# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen

cmake_minimum_required(VERSION 4.0...4.5)

# Applications CMake module setup
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/../../../../cmake")

include(set-project-paths)

include(${PATH_UKOS}/Ports/cmake/select-riscv-toolchain.cmake)

project(
    basic
    VERSION 1.0
    LANGUAGES C
)

set(DISPLAY TFT_2_4_Inches)

# Microcontroller description (mandatory variables)
set(SOC K210)
set(CORE RV64IMAFDC)

# Target
set(BOARD MAiXDUiNO_K210)
set(VARIANT Variant_Test)

# Extra compilation options
add_compile_options(
    -g3 # include extra information for debugger
    -Os # optimisation
    -Wno-sign-conversion
)

set(PATH_INCLUDES
    ${PATH_TP_LIBRARY}/LVGL/${DISPLAY}
    ${PATH_TP_LIBRARY}/LVGL/${DISPLAY}/${CORE}
    ${PATH_TP_LIBRARY}/LVGL
)

set(OBJ
    ${PROJECT_SOURCE_DIR}/../lvgl.c
    ${PROJECT_SOURCE_DIR}/../ui.c
    ${PROJECT_SOURCE_DIR}/stub.c
)

include(common)
