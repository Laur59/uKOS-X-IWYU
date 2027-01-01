# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2027 Laurent von Allmen
#
# uKOS-X build system
# Builds all MicroPython libraries
#
# Build description:
#   This top-level CMakeLists.txt drives the build of all MicroPython static
#   libraries for supported SoCs and profiles using CMake ExternalProject.
#
# Reproducibility:
#   This build definition is intended to be deterministic and reproducible.
#   Given identical source inputs, build configuration, toolchain versions,
#   and build environment, the produced static libraries are expected to be
#   bit-for-bit identical.
#
#   The build does not embed wall-clock timestamps. Where applicable,
#   SOURCE_DATE_EPOCH is expected to be honored by all toolchain components.
#
# Usage:
#   cd Third_Parties/MicroPython
#   cmake -S . -B build -GNinja                 # Clang/LLVM (default)
#   cmake -S . -B build -GNinja -DUSE_LLVM=OFF  # GNU gcc
#   cmake --build build
#   cmake --install build
#
#   Each Construction/<CORE>/build caches its compiler: run ./very_clean.sh
#   before switching toolchains.
#
# Build outputs:
#   - Library/MicroPython/*/libMicroPython.a
#   - Library/MicroPython/include/microPython.h

cmake_minimum_required(VERSION 4.0...4.5)

project(MicroPython_Package
    VERSION 1.29.0
    DESCRIPTION "MicroPython library package for all supported Cortex-M cores"
    LANGUAGES NONE
)

# Common output directory of the third-party packages (UKOS_TP_LIBRARY) and its stamp
include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/library-cache.cmake)

# Default install prefix: Third_Parties/Library, which this package fills under MicroPython/.
# Override with cmake --install build --prefix /other/path if needed.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${UKOS_TP_LIBRARY}" CACHE PATH "Install prefix" FORCE)
endif()

# Toolchain used for every per-core archive (forwarded to the ExternalProjects)
option(USE_LLVM "Build the archives with Clang/LLVM (OFF: GNU gcc)" ON)

# Stamp Library/MicroPython at install time and keep a copy in the shared cache
ukos_library_cache_begin(MicroPython)

# Include FetchContent module for downloading upstream MicroPython
include(FetchContent)
# Include ExternalProject module for building libraries
include(ExternalProject)

message("╔════════════════════════════════════════════════════════════╗")
message("║            MicroPython Package Build System                ║")
message("║         Fetching upstream + Building all cores             ║")
message("╚════════════════════════════════════════════════════════════╝")
message("")

#------------------------------------------------------------------------
# Step 1: Fetch upstream MicroPython repository
#------------------------------------------------------------------------

# Package version and tag
set(MICROPYTHON_VERSION "1.29.0")
set(MICROPYTHON_TAG "v${MICROPYTHON_VERSION}")

message(STATUS "Fetching MicroPython version ${MICROPYTHON_VERSION} (tag ${MICROPYTHON_TAG})")

FetchContent_Declare(
    MicroPython_Upstream
    GIT_REPOSITORY https://github.com/micropython/micropython.git
    GIT_TAG        ${MICROPYTHON_TAG}
    SOURCE_DIR     ${CMAKE_CURRENT_SOURCE_DIR}/MicroPython-current
    GIT_SHALLOW    OFF  # We need full history to checkout specific tag
    GIT_PROGRESS   TRUE
)

# eliminates the repeated fetch and makes the CMake flow as fast as the script on subsequent runs.
set(FETCHCONTENT_UPDATES_DISCONNECTED ON)

# Make the content available
FetchContent_MakeAvailable(MicroPython_Upstream)

message(STATUS "MicroPython source fetched to: ${CMAKE_CURRENT_SOURCE_DIR}/MicroPython-current")

# uKOS-X patches on top of the pinned upstream tag
#
# Applied here rather than through FetchContent's PATCH_COMMAND: with
# FETCHCONTENT_UPDATES_DISCONNECTED the populate step is skipped on every
# configure after the first, and the patch step with it. This runs always, and
# Patches/apply-patches.sh is idempotent.

execute_process(
    COMMAND         ${CMAKE_CURRENT_SOURCE_DIR}/Patches/apply-patches.sh
                    ${CMAKE_CURRENT_SOURCE_DIR}/MicroPython-current
    RESULT_VARIABLE MICROPY_PATCH_RESULT
    OUTPUT_VARIABLE MICROPY_PATCH_OUTPUT
    ERROR_VARIABLE  MICROPY_PATCH_ERROR
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_STRIP_TRAILING_WHITESPACE
)
if(NOT MICROPY_PATCH_RESULT EQUAL 0)
    message(FATAL_ERROR "Failed to patch MicroPython:\n"
                        "${MICROPY_PATCH_OUTPUT}\n${MICROPY_PATCH_ERROR}")
endif()
message(STATUS "${MICROPY_PATCH_OUTPUT}")

# Create a custom target to track MicroPython fetch completion
add_custom_target(MicroPython_Fetch_Complete
    COMMENT "MicroPython upstream source fetched and ready"
)

#------------------------------------------------------------------------
# Step 2: Configuration - Cortex-M cores
#------------------------------------------------------------------------

# Define the supported cores
set(SUPPORTED_CORES
    CORTEX_M4
    CORTEX_M7
    CORTEX_M33
    CORTEX_M55
    CORTEX_M85
    RV32IMAC
    RV64IMAFDC
    HAZARD3
)

#------------------------------------------------------------------------
# Step 3: Build all cores using ExternalProject
#------------------------------------------------------------------------

message("")
message("──────────────────────────────────────────────────────────────")
message("Configuring builds for all Cortex-M cores...")
message("──────────────────────────────────────────────────────────────")

set(ALL_CORE_PROJECTS "")

foreach(CORE ${SUPPORTED_CORES})
    # Path to core CMakeLists.txt
    set(CORE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${CORE}")

    if(EXISTS "${CORE_SOURCE_DIR}/CMakeLists.txt")
        message(STATUS "Configuring: ${CORE}")

        # Create unique project name
        set(PROJECT_NAME "MicroPython_${CORE}")

        # Determine build type to pass to ExternalProject
        # Default to MinSizeRel for optimal firmware size (adds -Os -DNDEBUG)
        if(CMAKE_BUILD_TYPE)
            set(SUBPROJECT_BUILD_TYPE ${CMAKE_BUILD_TYPE})
        else()
            set(SUBPROJECT_BUILD_TYPE "MinSizeRel")
        endif()

        ExternalProject_Add(${PROJECT_NAME}
            # Prefix - unique directories for each external project
            PREFIX            "${CMAKE_CURRENT_BINARY_DIR}/ep-${CORE}"

            # Source configuration
            SOURCE_DIR        "${CORE_SOURCE_DIR}"
            BINARY_DIR        "${CORE_SOURCE_DIR}/build"

            # Configure step
            # Pass build type explicitly to ensure optimisation
            CMAKE_ARGS        -DCMAKE_BUILD_TYPE=${SUBPROJECT_BUILD_TYPE}
                              -G ${CMAKE_GENERATOR}
                              -DUSE_LLVM=${USE_LLVM}
            CMAKE_CACHE_ARGS  ""

            # Build step
            BUILD_COMMAND     ${CMAKE_COMMAND} --build <BINARY_DIR> --parallel
            BUILD_ALWAYS      OFF

            # Install step - deferred to 'cmake --install' of the top-level project
            INSTALL_COMMAND   ""

            # Download/Update steps - we use local source
            DOWNLOAD_COMMAND  ""
            UPDATE_COMMAND    ""

            # Logging
            LOG_CONFIGURE     ON
            LOG_BUILD         ON
            LOG_INSTALL       ON
            LOG_OUTPUT_ON_FAILURE ON

            # Use terminal for better output
            USES_TERMINAL_BUILD ON
        )

        # Add dependency to ensure MicroPython is fetched before building
        add_dependencies(${PROJECT_NAME} MicroPython_Fetch_Complete)

        list(APPEND ALL_CORE_PROJECTS ${PROJECT_NAME})
    else()
        message(WARNING "Skipping ${CORE}: CMakeLists.txt not found at ${CORE_SOURCE_DIR}")
    endif()
endforeach()

#------------------------------------------------------------------------
# Step 4: Install rules
#
# cmake --install build gathers libMicroPython.a from each per-core build
# tree (Construction/<CORE>/build/) and deploys it to Library/MicroPython/<CORE>/.
# The public header, Construction/System/microPython.h, goes to
# Library/MicroPython/include/; it includes nothing from upstream. Consumers include
# it as "MicroPython/include/microPython.h".
#------------------------------------------------------------------------

foreach(CORE ${SUPPORTED_CORES})
    set(CORE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${CORE}")
    if(EXISTS "${CORE_SOURCE_DIR}/CMakeLists.txt")
        install(FILES "${CORE_SOURCE_DIR}/build/libMicroPython.a"
                DESTINATION "MicroPython/${CORE}"
                OPTIONAL
        )
    endif()
endforeach()

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/Construction/System/microPython.h"
        DESTINATION "MicroPython/include"
)

#------------------------------------------------------------------------
# Step 5: Create convenience targets
#------------------------------------------------------------------------

# Create a custom target that depends on all external projects
add_custom_target(build_all_micropython ALL
    DEPENDS ${ALL_CORE_PROJECTS}
    COMMENT "Building MicroPython for all Cortex-M cores"
)

# Add dependency to ensure MicroPython is fetched before building
add_dependencies(build_all_micropython MicroPython_Fetch_Complete)

# Stamp and cache what was installed (must follow the last install() rule)
ukos_library_cache_end(MicroPython)

#------------------------------------------------------------------------
# Summary
#------------------------------------------------------------------------

message("")
message("══════════════════════════════════════════════════════════════")
message("Configuration complete.")
message("")
message("MicroPython version:  ${MICROPYTHON_VERSION}")
message("Git tag:              ${MICROPYTHON_TAG}")
if(USE_LLVM)
    message("Toolchain:            Clang/LLVM")
else()
    message("Toolchain:            GNU gcc")
endif()
message("Source location:      ${CMAKE_CURRENT_SOURCE_DIR}/MicroPython-current")
message("")
message("To build all MicroPython libraries, run:")
message("  cmake --build build")
message("  cmake --install build")
message("")
message("Individual core targets:")
foreach(CORE ${SUPPORTED_CORES})
    message("  - MicroPython_${CORE}")
endforeach()
message("")
message("Output libraries will be in:")
message("  Library/MicroPython/<CORE>/libMicroPython.a")
message("  Library/MicroPython/include/microPython.h")
message("══════════════════════════════════════════════════════════════")
