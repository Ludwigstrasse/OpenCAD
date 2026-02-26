cmake_minimum_required(VERSION 3.20)

project(OpenCAD VERSION 0.1.0 LANGUAGES CXX)

option(OPENCAD_BUILD_STUDIO "Build the OpenCAD Studio GUI" ON)
option(OPENCAD_BUILD_LEGACY_CAM "Build the legacy CAM GUI (ported from original OpenCAD)" ON)
option(OPENCAD_ENABLE_STORAGE "Build the storage layer (JSON persistence)" ON)
option(OPENCAD_ENABLE_VCS "Build the VCS layer (commit/log/diff/checkout)" ON)

# External dependencies (professional, reproducible via vcpkg)
option(OPENCAD_USE_JSONCPP "Use JsonCpp for JSON serialization" ON)
option(OPENCAD_USE_BOOST "Use Boost (uuid/sha1) for IDs and content hashing" ON)

# Make options visible to the preprocessor as 0/1.
add_compile_definitions(
  OPENCAD_USE_JSONCPP=$<IF:$<BOOL:${OPENCAD_USE_JSONCPP}>,1,0>
  OPENCAD_USE_BOOST=$<IF:$<BOOL:${OPENCAD_USE_BOOST}>,1,0>
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OPENCAD_WARNINGS_AS_ERRORS "Treat warnings as errors (core libs only)" OFF)
option(OPENCAD_ENABLE_SANITIZERS "Enable ASan/UBSan (Clang/GCC, Debug)" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(OpenCADOptions)

# Centralized output layout
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

add_subdirectory(src)

if(OPENCAD_BUILD_STUDIO)
  if (NOT OPENCAD_ENABLE_STORAGE OR NOT OPENCAD_ENABLE_VCS)
    message(FATAL_ERROR "OpenCADStudio requires OPENCAD_ENABLE_STORAGE=ON and OPENCAD_ENABLE_VCS=ON")
  endif()
  add_subdirectory(apps/OpenCADStudio)
endif()

if(OPENCAD_BUILD_LEGACY_CAM)
  add_subdirectory(apps/OpenCADCamLegacy)
endif()
