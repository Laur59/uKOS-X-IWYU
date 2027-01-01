# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2027 Laurent von Allmen
#
# uKOS-X build system
# Builds all EigenMath libraries
#
# Build description:
#   This top-level CMakeLists.txt drives the build of all EigenMath static
#   libraries for supported SoCs and profiles using CMake ExternalProject.
#       1. Fetches the upstream EigenMath repository from GitHub
#       2. Builds all EigenMath static libraries for supported architectures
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
#   cd Third_Parties/EigenMath
#   cmake -S . -B build                 # Clang/LLVM (default)
#   cmake -S . -B build -DUSE_LLVM=OFF  # GNU gcc
#   cmake --build build
#   cmake --install build
#
#   Each Construction/<CORE>/build caches its compiler: run ./very_clean.sh
#   before switching toolchains.
#
# Build outputs:
#   - Library/EigenMath/*/libEigenMath.a
#   - Library/EigenMath/include/eigenMath.h

cmake_minimum_required(VERSION 4.0...4.5)

project(EigenMath_Package
    DESCRIPTION "EigenMath computer algebra package with upstream source fetch"
    LANGUAGES NONE
)

# Common output directory of the third-party packages (UKOS_TP_LIBRARY) and its stamp
include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/library-cache.cmake)

# Default install prefix: Third_Parties/Library, which this package fills under EigenMath/.
# Override with cmake --install build --prefix /other/path if needed.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${UKOS_TP_LIBRARY}" CACHE PATH "Install prefix" FORCE)
endif()

# Toolchain used for every per-core archive (forwarded to the ExternalProjects)
option(USE_LLVM "Build the archives with Clang/LLVM (OFF: GNU gcc)" ON)

# Stamp Library/EigenMath at install time and keep a copy in the shared cache
ukos_library_cache_begin(EigenMath)

# Include FetchContent module for downloading upstream EigenMath
include(FetchContent)

message("╔════════════════════════════════════════════════════════════╗")
message("║            EigenMath Package Build System                  ║")
message("║      Fetching upstream + Building all architectures        ║")
message("╚════════════════════════════════════════════════════════════╝")
message("")

#------------------------------------------------------------------------
# Step 1: Fetch upstream EigenMath repository
#------------------------------------------------------------------------

# Package version and commit hash
set(EIGENMATH_VERSION "352")
set(EIGENMATH_HASH "652e142")

message(STATUS "Fetching EigenMath version ${EIGENMATH_VERSION} (commit ${EIGENMATH_HASH})")

FetchContent_Declare(
    EigenMath_Upstream
    GIT_REPOSITORY https://github.com/georgeweigt/eigenmath.git
    GIT_TAG        ${EIGENMATH_HASH}
    SOURCE_DIR     ${CMAKE_CURRENT_SOURCE_DIR}/EigenMath-current
    GIT_SHALLOW    OFF  # We need full history to checkout specific commit
    GIT_PROGRESS   TRUE
    # Fetch only: Construction/<CORE> compiles the sources itself.
    # A SOURCE_SUBDIR without a CMakeLists.txt skips add_subdirectory().
    SOURCE_SUBDIR  fetch-only
)

# Make the content available (download and checkout only, no add_subdirectory)
FetchContent_MakeAvailable(EigenMath_Upstream)

message(STATUS "EigenMath source fetched to: ${CMAKE_CURRENT_SOURCE_DIR}/EigenMath-current")

# Version banner printed by eigenMath_configure(). Generated (and ignored by git),
# so that it always names the commit fetched above; rewritten only when it changes.
file(CONFIGURE
    OUTPUT  "${CMAKE_CURRENT_SOURCE_DIR}/Construction/System/eigenMath_version.h"
    CONTENT [[
#define UKOS_PACK_NAME      "Package-@EIGENMATH_VERSION@ for uKOS-X"
#define KEIGENMATH_VERSION  "@EIGENMATH_VERSION@"
#define KEIGENMATH_HASH     "@EIGENMATH_HASH@"
]]
    @ONLY
)

# Create a custom target to track EigenMath fetch completion
# This allows other targets to depend on the fetch being complete
add_custom_target(EigenMath_Fetch_Complete
    COMMENT "EigenMath upstream source fetched and ready"
)

#------------------------------------------------------------------------
# Step 2: Build all EigenMath libraries for supported architectures
#------------------------------------------------------------------------

# Include ExternalProject module for building libraries
include(ExternalProject)

message("")
message("──────────────────────────────────────────────────────────────")
message("Building EigenMath libraries for all architectures...")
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

        ExternalProject_Add(EigenMath_${CORE}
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
            BUILD_BYPRODUCTS  "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${CORE}/build/libEigenMath.a"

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

        list(APPEND ALL_CORE_PROJECTS EigenMath_${CORE})
    else()
        message(WARNING "Skipping ${CORE}: CMakeLists.txt not found at Construction/${CORE}")
    endif()
endforeach()

#------------------------------------------------------------------------
# Step 3: Install rules
#
# cmake --install build gathers libEigenMath.a from each per-core build tree
# (Construction/<CORE>/build/) and deploys it to Library/EigenMath/<CORE>/. The public
# header, Construction/System/eigenMath.h, goes to Library/EigenMath/include/; it includes
# nothing from upstream. Consumers include it as "EigenMath/include/eigenMath.h".
#------------------------------------------------------------------------

foreach(CORE ${SUPPORTED_CORES})
    set(CORE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Construction/${CORE}")
    if(EXISTS "${CORE_SOURCE_DIR}/CMakeLists.txt")
        install(FILES "${CORE_SOURCE_DIR}/build/libEigenMath.a"
                DESTINATION "EigenMath/${CORE}"
                OPTIONAL
        )
    endif()
endforeach()

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/Construction/System/eigenMath.h"
        DESTINATION "EigenMath/include"
)

#------------------------------------------------------------------------
# Step 4: Create convenience targets
#------------------------------------------------------------------------

# Create a custom target that depends on all external projects
add_custom_target(build_all_EigenMath ALL
    DEPENDS ${ALL_CORE_PROJECTS}
    COMMENT "Building EigenMath for all architectures"
)

# Add dependency to ensure EigenMath is fetched before building
add_dependencies(build_all_EigenMath EigenMath_Fetch_Complete)

# Stamp and cache what was installed (must follow the last install() rule)
ukos_library_cache_end(EigenMath)

#------------------------------------------------------------------------
# Summary
#------------------------------------------------------------------------

message("")
message("══════════════════════════════════════════════════════════════")
message("Configuration complete.")
message("")
message("Version:         ${EIGENMATH_VERSION}")
message("Git commit:      ${EIGENMATH_HASH}")
if(USE_LLVM)
    message("Toolchain:       Clang/LLVM")
else()
    message("Toolchain:       GNU gcc")
endif()
message("Source location: ${CMAKE_CURRENT_SOURCE_DIR}/EigenMath-current")
message("")
message("To build and deploy all EigenMath libraries, run:")
message("  cmake --build build")
message("  cmake --install build")
message("")
message("Individual architecture targets:")
foreach(CORE ${SUPPORTED_CORES})
    message("  - EigenMath_${CORE}")
endforeach()
message("")
message("Output libraries will be in:")
message("  Library/EigenMath/<CORE>/libEigenMath.a")
message("  Library/EigenMath/include/eigenMath.h")
message("══════════════════════════════════════════════════════════════")
