# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen
#
# uKOS-X build system
# Builds all decnumber libraries
#
# Build description:
#   This top-level CMakeLists.txt drives the build of all decnumber static
#   libraries for supported SoCs and profiles using CMake ExternalProject.
#       1. Fetches the upstream decnumber repository from GitHub
#       2. Builds all decnumber static libraries for supported architectures
#
#   It provides a single, declarative CMake-based build entry point.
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
#   cd Third_Parties/decnumber
#   cmake -S . -B build                 # Clang/LLVM (default)
#   cmake -S . -B build -DUSE_LLVM=OFF  # GNU gcc
#   cmake --build build
#   cmake --install build
#
#   Each Construction/<CORE>/build caches its compiler: run ./very_clean.sh
#   before switching toolchains.
#
# Build outputs:
#   - Library/decnumber/*/libdecnumber.a

cmake_minimum_required(VERSION 4.0...4.5)

project(decnumber_Package
    DESCRIPTION "decnumber filesystem package with upstream source fetch"
    LANGUAGES NONE
)

# Common output directory of the third-party packages (UKOS_TP_LIBRARY) and its stamp
include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/library-cache.cmake)

# Default install prefix: Third_Parties/Library, which this package fills under decnumber/.
# Override with cmake --install build --prefix /other/path if needed.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${UKOS_TP_LIBRARY}" CACHE PATH "Install prefix" FORCE)
endif()

# Toolchain used for every per-core archive (forwarded to the ExternalProjects)
option(USE_LLVM "Build the archives with Clang/LLVM (OFF: GNU gcc)" ON)

# Stamp Library/decnumber at install time and keep a copy in the shared cache
ukos_library_cache_begin(decnumber)

# Include FetchContent module for downloading upstream decnumber
include(FetchContent)

message("╔════════════════════════════════════════════════════════════╗")
message("║            decnumber Package Build System                  ║")
message("║      Fetching upstream + Building all architectures        ║")
message("╚════════════════════════════════════════════════════════════╝")
message("")

#------------------------------------------------------------------------
# Step 1: Fetch upstream decnumber repository
#------------------------------------------------------------------------

# Package version and commit hash
set(DECNUMBER_HASH "c9941e5")

message(STATUS "Fetching decnumber (commit ${DECNUMBER_HASH})")

FetchContent_Declare(
    decnumber_Upstream
    GIT_REPOSITORY https://github.com/raitechnology/libdecnumber.git
    GIT_TAG        ${DECNUMBER_HASH}
    SOURCE_DIR     ${CMAKE_CURRENT_SOURCE_DIR}/decnumber-current
    GIT_SHALLOW    OFF  # We need full history to checkout specific commit
    GIT_PROGRESS   TRUE
    # Fetch only: Construction/<CORE> compiles the sources itself, so upstream's
    # CMakeLists.txt (cmake_minimum_required 3.9, deprecated in CMake 4) must not
    # be processed. A SOURCE_SUBDIR without a CMakeLists.txt skips add_subdirectory().
    SOURCE_SUBDIR  fetch-only
)

# Make the content available (download and checkout only, no add_subdirectory)
FetchContent_MakeAvailable(decnumber_Upstream)

message(STATUS "decnumber source fetched to: ${CMAKE_CURRENT_SOURCE_DIR}/decnumber-current")

# Create a custom target to track decnumber fetch completion
# This allows other targets to depend on the fetch being complete
add_custom_target(decnumber_Fetch_Complete
    COMMENT "decnumber upstream source fetched and ready"
)

#------------------------------------------------------------------------
# Step 2: Build all decnumber libraries for supported architectures
#------------------------------------------------------------------------

# Include ExternalProject module for building libraries
include(ExternalProject)

message("")
message("──────────────────────────────────────────────────────────────")
message("Building decnumber libraries for all architectures...")
message("──────────────────────────────────────────────────────────────")

# List of all supported cores
set(SUPPORTED_CORES
    CORTEX_M3
    CORTEX_M4
    CORTEX_M7
    CORTEX_M33
    CORTEX_M55
    CORTEX_M85
    RV32IMAC
    RV64IMAFDC
    HAZARD3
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

foreach(CORE ${SUPPORTED_CORES})
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${CORE}/CMakeLists.txt")
        message(STATUS "Configuring build for core: ${CORE}")

        ExternalProject_Add(decnumber_${CORE}
            # Prefix - this sets up unique directories for each external project
            PREFIX            "${CMAKE_CURRENT_BINARY_DIR}/ep-${CORE}"

            # Source configuration
            SOURCE_DIR        "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${CORE}"
            BINARY_DIR        "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${CORE}/build"

            # Configure step - pass build type explicitly for optimization
            CMAKE_ARGS        -DCMAKE_BUILD_TYPE=${SUBPROJECT_BUILD_TYPE}
                              -G ${CMAKE_GENERATOR}
                              -DUSE_LLVM=${USE_LLVM}
            CMAKE_CACHE_ARGS  ""

            # Build step
            BUILD_COMMAND     ${CMAKE_COMMAND} --build <BINARY_DIR>
            BUILD_ALWAYS      OFF
            BUILD_BYPRODUCTS  "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${CORE}/build/libdecnumber.a"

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

        list(APPEND ALL_CORE_PROJECTS decnumber_${CORE})
    else()
        message(WARNING "Skipping ${CORE}: CMakeLists.txt not found at Construction/${CORE}")
    endif()
endforeach()

#------------------------------------------------------------------------
# Step 3: Install rules
#
# cmake --install build gathers libdecnumber.a from each per-core build tree
# (Construction/<CORE>/build/) and deploys it to Library/decnumber/<CORE>/, and stages
# the upstream headers into Library/decnumber/include/.
#------------------------------------------------------------------------

foreach(CORE ${SUPPORTED_CORES})
    set(CORE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${CORE}")
    if(EXISTS "${CORE_SOURCE_DIR}/CMakeLists.txt")
        install(FILES "${CORE_SOURCE_DIR}/build/libdecnumber.a"
                DESTINATION "decnumber/${CORE}"
                OPTIONAL
        )
    endif()
endforeach()

# Install the upstream headers (mirrors decnumber-current/include/ verbatim)
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/decnumber-current/include/"
        DESTINATION "decnumber/include"
        FILES_MATCHING PATTERN "*.h"
)

#------------------------------------------------------------------------
# Step 4: Create convenience targets
#------------------------------------------------------------------------

# Create a custom target that depends on all external projects
add_custom_target(build_all_decnumber ALL
    DEPENDS ${ALL_CORE_PROJECTS}
    COMMENT "Building decnumber for all architectures"
)

# Add dependency to ensure decnumber is fetched before building
add_dependencies(build_all_decnumber decnumber_Fetch_Complete)

# Stamp and cache what was installed (must follow the last install() rule)
ukos_library_cache_end(decnumber)

#------------------------------------------------------------------------
# Summary
#------------------------------------------------------------------------

message("")
message("══════════════════════════════════════════════════════════════")
message("Configuration complete.")
message("")
message("Git decnumber commit:      ${DECNUMBER_HASH}")
if(USE_LLVM)
    message("Toolchain:       Clang/LLVM")
else()
    message("Toolchain:       GNU gcc")
endif()
message("Source location: ${CMAKE_CURRENT_SOURCE_DIR}/decnumber-current")
message("")
message("To build and deploy all decnumber libraries, run:")
message("  cmake --build build")
message("  cmake --install build")
message("")
message("Individual architecture targets:")
foreach(CORE ${SUPPORTED_CORES})
    message("  - decnumber_${CORE}")
endforeach()
message("")
message("Output libraries will be in:")
message("  Library/decnumber/<CORE>/libdecnumber.a")
message("")
message("Installed headers will be in:")
message("  Library/decnumber/include/")
message("══════════════════════════════════════════════════════════════")
