# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen

cmake_minimum_required(VERSION 4.0...4.5)

# Applications CMake module setup
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/../../../../cmake")

include(set-project-paths)

include(${PATH_UKOS}/Ports/cmake/select-arm-toolchain.cmake)

project(
    uKOS_minimal
    VERSION 1.0
    LANGUAGES C
)

# Microcontroller description (mandatory variables)
set(SOC STM32H757)
set(CORE CORTEX_M7)

# Target
set(BOARD Firefly_H757)
set(VARIANT Variant_Test_CM7)
set(BASE Base_CM7)

# Extra compilation options
add_compile_options(
    -g3 # include extra information for debugger
    -Os # optimisation
)

set(OBJ
    ${PROJECT_SOURCE_DIR}/../process_actuator.c
    ${PROJECT_SOURCE_DIR}/../process_dispatcher.c
    ${PROJECT_SOURCE_DIR}/../process_sensor.c
)

include(common)
