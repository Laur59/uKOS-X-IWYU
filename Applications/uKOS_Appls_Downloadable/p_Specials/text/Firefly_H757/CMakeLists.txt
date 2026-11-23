# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen

cmake_minimum_required(VERSION 4.0...4.5)

# Applications CMake module setup
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/../../../../cmake")

include(set-project-paths)

include(${PATH_UKOS}/Ports/cmake/select-arm-toolchain.cmake)

project(
    text
    VERSION 1.0
    LANGUAGES C
)

# Microcontroller description (mandatory variables)
set(SOC STM32H747)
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

# Apply project settings
include(${APPLICATIONS_DIR}/cmake/proj_config.cmake)

# Project path configuration
# - PATH_UKOS   --> Main uKOS-X folder                  --> kernel_os
# - PATH_BASE   --> MyProjects Root Base folders        --> MyProjects/Ports/Targets/xyz/Base
# - PATH_VARI   --> MyProjects Root Variant_xx folders  --> MyProjects/Ports/Targets/xyz/Variant_xx

cmake_path(GET CMAKE_SOURCE_DIR PARENT_PATH PATH_MYPR)
if(NOT DEFINED BOARD)
    message( FATAL_ERROR "Variable BOARD is not defined." )
endif()
if(DEFINED BASE)
    set(PATH_BASE ${PATH_UKOS}/Ports/Targets/${BOARD}/${BASE})
else()
    set(PATH_BASE ${PATH_UKOS}/Ports/Targets/${BOARD}/Base)
endif()
if(NOT DEFINED VARIANT)
    message( FATAL_ERROR "Variable VARIANT is not defined." )
endif()
set(PATH_VARI ${PATH_UKOS}/Ports/Targets/${BOARD}/${VARIANT})

# Default: use source tree paths
set(SYSTEM_CNF_PATH "${PATH_VARI}/Artefacts/FLASH.cnf")
set(SYSTEM_CK_PATH "${PATH_VARI}/Artefacts/FLASH.ck")
set(SYSTEM_ELF_PATH "${PATH_VARI}/Artefacts/FLASH.elf")
set(SYSTEM_INCLUDE_DIR "${PATH_VARI}/System")

# Sources
# -------

# Runtime components
set(RUNTIME
)

set(OBJ
        ${PATH_MYPR}/text.c ${OBJ}
)

include(application)
