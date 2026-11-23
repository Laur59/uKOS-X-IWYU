# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen
#
# uKOS-X build system
# Builds all LVGL libraries
#
# Build description:
#   This top-level CMakeLists.txt drives the build of all LVGL static
#   libraries for supported SoCs and profiles using CMake ExternalProject.
#       1. Fetches the upstream LVGL repository from GitHub
#       2. Builds all LVGL static libraries for supported architectures
#
#   It provides a single, declarative CMake-based build entry point.
#
# Reproducibility:
#   This build is reproducible: given the same source code, build environment,
#   and build instructions, any party can recreate bit-by-bit identical copies
#   of the output artifacts.
#
#   The build does not embed timestamps. SOURCE_DATE_EPOCH is honoured by all
#   toolchain components.
#
# Usage:
#   cd Third_Parties/LVGL
#   cmake -S . -B build                 # Clang/LLVM (default)
#   cmake -S . -B build -DUSE_LLVM=OFF  # GNU gcc
#   cmake --build build
#   cmake --install build
#
#   Each Construction/<DISPLAY>/<CORE>/build caches its compiler: run
#   ./very_clean.sh before switching toolchains.
#
# Build outputs:
#   - Library/LVGL/*/*/libLVGL.a
#   - Library/LVGL/*/*/lv_conf.h
#   - Library/LVGL/*/lcd_display.h
#   - Library/LVGL/lvgl.h
#   - Library/LVGL/include/lvgl/**/*.h
#
#   Library/LVGL is self-contained: once installed, the cloned repository
#   (LVGL-current) is only needed to build the archives again.

cmake_minimum_required(VERSION 4.0...4.5)

project(LVGL_Package
    VERSION 9.6.0
    DESCRIPTION "LVGL package with upstream source fetch"
    LANGUAGES NONE
)

# Common output directory of the third-party packages (UKOS_TP_LIBRARY) and its stamp
include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/library-cache.cmake)

# Default install prefix: Third_Parties/Library, which this package fills under LVGL/.
# Override with cmake --install build --prefix /other/path if needed.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${UKOS_TP_LIBRARY}" CACHE PATH "Install prefix" FORCE)
endif()

# Toolchain used for every per-core archive (forwarded to the ExternalProjects)
option(USE_LLVM "Build the archives with Clang/LLVM (OFF: GNU gcc)" ON)

# Stamp Library/LVGL at install time and keep a copy in the shared cache
ukos_library_cache_begin(LVGL)

# Include ExternalProject module for downloading and building
include(ExternalProject)

message("╔════════════════════════════════════════════════════════════╗")
message("║               LVGL Package Build System                    ║")
message("║      Fetching upstream + Building all architectures        ║")
message("╚════════════════════════════════════════════════════════════╝")
message("")

#------------------------------------------------------------------------
# Step 1: Fetch upstream LVGL repository using ExternalProject
#------------------------------------------------------------------------

# Package version and commit hash
set(LVGL_VERSION "9.6.0")
set(LVGL_HASH "v9.6.0")

message(STATUS "Fetching LVGL version ${LVGL_VERSION} (commit ${LVGL_HASH})")

# Use ExternalProject to download LVGL source (without building it)
ExternalProject_Add(LVGL_Download
    PREFIX            "${CMAKE_CURRENT_BINARY_DIR}/lvgl-download"
    GIT_REPOSITORY    https://github.com/lvgl/lvgl.git
    GIT_TAG           ${LVGL_HASH}
    GIT_SHALLOW       OFF
    GIT_PROGRESS      TRUE
    SOURCE_DIR        "${CMAKE_CURRENT_SOURCE_DIR}/LVGL-current"

    # Skip configure, build, and install steps - we only want the source
    CONFIGURE_COMMAND ""
    BUILD_COMMAND     ""
    INSTALL_COMMAND   ""

    # Log output
    LOG_DOWNLOAD      ON
    LOG_OUTPUT_ON_FAILURE ON
)

message(STATUS "LVGL source will be fetched to: ${CMAKE_CURRENT_SOURCE_DIR}/LVGL-current")

#------------------------------------------------------------------------
# Step 2: Build all LVGL libraries for supported architectures
#------------------------------------------------------------------------

message("")
message("──────────────────────────────────────────────────────────────")
message("Building LVGL libraries for all architectures...")
message("──────────────────────────────────────────────────────────────")

# List of all supported cores
set(SUPPORTED_CORES
    CORTEX_M55
    CORTEX_M55
    RV64IMAFDC
    CORTEX_M85
    CORTEX_M7
)
# and their display
set(CORE_DISPLAY
    WaveShare_2_Inches
    RK050HR18_5_Inches
    TFT_2_4_Inches
    RK050HR18_5_Inches
    WKS43WV067_5_Inches
)

# Determine build type to pass to ExternalProjects
# Default to MinSizeRel for optimal firmware size (adds -Os -DNDEBUG)
if(CMAKE_BUILD_TYPE)
    set(SUBPROJECT_BUILD_TYPE ${CMAKE_BUILD_TYPE})
else()
    set(SUBPROJECT_BUILD_TYPE "MinSizeRel")
endif()

# Create an ExternalProject for each core
set(ALL_CORE_PROJECTS "")
set(ALL_VARIANTS "")

list(LENGTH SUPPORTED_CORES NUM_CORES)
math(EXPR LAST_INDEX "${NUM_CORES} - 1")
foreach(CORE_INDEX RANGE 0 ${LAST_INDEX})
    list(GET SUPPORTED_CORES ${CORE_INDEX} CORE)
    list(GET CORE_DISPLAY ${CORE_INDEX} DISPLAY)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${DISPLAY}/${CORE}/CMakeLists.txt")
        message(STATUS "Configuring build for core: ${CORE} and display ${DISPLAY}")

        ExternalProject_Add(LVGL_${CORE}_${DISPLAY}
            # Prefix - this sets up unique directories for each external project
            PREFIX            "${CMAKE_CURRENT_BINARY_DIR}/ep-${CORE}-${DISPLAY}"

            # Dependency - wait for LVGL source to be downloaded
            DEPENDS           LVGL_Download

            # Source configuration
            SOURCE_DIR        "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${DISPLAY}/${CORE}"
            BINARY_DIR        "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${DISPLAY}/${CORE}/build"

            # Configure step - pass build type explicitly for optimization
            CMAKE_ARGS        -DCMAKE_BUILD_TYPE=${SUBPROJECT_BUILD_TYPE}
                              -G ${CMAKE_GENERATOR}
                              -DUSE_LLVM=${USE_LLVM}
            CMAKE_CACHE_ARGS  ""

            # Build step
            BUILD_COMMAND     ${CMAKE_COMMAND} --build <BINARY_DIR>
            BUILD_ALWAYS      OFF
            BUILD_BYPRODUCTS  "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${DISPLAY}/${CORE}/build/libLVGL.a"

            # Install step - deferred to 'cmake --install' of the top-level project
            INSTALL_COMMAND   ""

            # Download/Update steps - we use local source
            DOWNLOAD_COMMAND  ""
            UPDATE_COMMAND    ""

            # Logging
            LOG_CONFIGURE     ON
            LOG_BUILD         ON
            LOG_OUTPUT_ON_FAILURE ON

            # Use terminal for better output
            USES_TERMINAL_BUILD ON
        )

        list(APPEND ALL_CORE_PROJECTS LVGL_${CORE}_${DISPLAY})
        list(APPEND ALL_VARIANTS "${DISPLAY}|${CORE}")
    else()
        message(WARNING "Skipping ${CORE}: CMakeLists.txt not found at Construction/${DISPLAY}/${CORE}")
    endif()
endforeach()

#------------------------------------------------------------------------
# Step 3: Install rules
#
# cmake --install build gathers libLVGL.a from each per-core build tree
# (Construction/<DISPLAY>/<CORE>/build/) and deploys it to
# Library/LVGL/<DISPLAY>/<CORE>/, together with the panel headers and the
# public headers of LVGL that the system and the downloadable LVGL
# applications include from there.
#------------------------------------------------------------------------

set(ALL_DISPLAYS "")

foreach(VARIANT ${ALL_VARIANTS})
    string(REPLACE "|" ";" VARIANT_PARTS "${VARIANT}")
    list(GET VARIANT_PARTS 0 DISPLAY)
    list(GET VARIANT_PARTS 1 CORE)
    set(CORE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${DISPLAY}/${CORE}")

    install(FILES "${CORE_SOURCE_DIR}/build/libLVGL.a"
            DESTINATION "LVGL/${DISPLAY}/${CORE}"
            OPTIONAL
    )
    install(FILES "${CORE_SOURCE_DIR}/lv_conf.h"
            DESTINATION "LVGL/${DISPLAY}/${CORE}"
    )
    list(APPEND ALL_DISPLAYS "${DISPLAY}")
endforeach()

# One lcd_display.h per panel, shared by every core built for it
list(REMOVE_DUPLICATES ALL_DISPLAYS)
foreach(DISPLAY ${ALL_DISPLAYS})
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${DISPLAY}/lcd_display.h"
            DESTINATION "LVGL/${DISPLAY}"
    )
endforeach()

# The public API of LVGL, so that the consumers of the archives do not need the
# cloned repository. Library/LVGL mirrors the root of the upstream tree: lvgl.h
# forwards to include/lvgl/lvgl.h, and one include directory (Library/LVGL)
# serves both.
#
# The private API (include/lvgl_private and the headers under src/) is not
# installed: every lv_conf.h leaves LV_USE_PRIVATE_API at 0. Enabling it means
# installing lvgl_private.h, include/lvgl_private and src/**/*.h as well.
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/LVGL-current/include/lvgl/"
        DESTINATION "LVGL/include/lvgl"
        FILES_MATCHING PATTERN "*.h"
)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/LVGL-current/lvgl.h"
        DESTINATION "LVGL"
)

#------------------------------------------------------------------------
# Step 4: Create convenience targets
#------------------------------------------------------------------------

# Create a custom target that depends on all external projects
add_custom_target(build_all_lvgl ALL
    DEPENDS ${ALL_CORE_PROJECTS}
    COMMENT "Building LVGL for all architectures"
)

# Stamp and cache what was installed (must follow the last install() rule)
ukos_library_cache_end(LVGL)

#------------------------------------------------------------------------
# Summary
#------------------------------------------------------------------------

message("")
message("══════════════════════════════════════════════════════════════")
message("Configuration complete.")
message("")
message("LVGL version:    ${LVGL_VERSION}")
message("Git commit:      ${LVGL_HASH}")
if(USE_LLVM)
    message("Toolchain:       Clang/LLVM")
else()
    message("Toolchain:       GNU gcc")
endif()
message("Source location: ${CMAKE_CURRENT_SOURCE_DIR}/LVGL-current")
message("")
message("To build and deploy all LVGL libraries, run:")
message("  cmake --build build")
message("  cmake --install build")
message("")
message("Individual architecture targets:")
foreach(PROJECT_TARGET ${ALL_CORE_PROJECTS})
    message("  - ${PROJECT_TARGET}")
endforeach()
message("")
message("Output libraries will be in:")
message("  Library/LVGL/<DISPLAY>/<CORE>/libLVGL.a")
message("══════════════════════════════════════════════════════════════")
