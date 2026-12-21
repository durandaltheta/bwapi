cmake_minimum_required(VERSION 3.1)
project(BWAPI)

set(CMAKE_DISABLE_SOURCE_CHANGES ON)
set(CMAKE_DISABLE_IN_SOURCE_BUILD ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

SET(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib")

OPTION(OPENBWAPI_BUILD_STATIC_LIBS "Force build OpenBWAPI libs statically")

if (MSVC)
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
endif()

# HCE (Hermes) dependency — must be before add_subdirectory(bwapi)
# so the hce target exists when OpenBWData links against it.
set(HCE_DIR "" CACHE PATH "Path to hermesconcurrencyengine root (directory containing CMakeLists.txt)")

if(NOT TARGET hce)
    if(NOT HCE_DIR)
        if(DEFINED ENV{HCE_DIR})
            set(HCE_DIR "$ENV{HCE_DIR}")
        else()
            get_filename_component(_hce_guess "${CMAKE_CURRENT_SOURCE_DIR}/../hermesconcurrencyengine" ABSOLUTE)
            if(EXISTS "${_hce_guess}/CMakeLists.txt")
                set(HCE_DIR "${_hce_guess}")
            endif()
        endif()
    endif()

    if(NOT EXISTS "${HCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR
            "HCE not found. Set the HCE_DIR cache variable (or the HCE_DIR environment variable) "
            "to the root of your hermesconcurrencyengine checkout.")
    endif()

    # HCETHREADPOOLSCHEDULERCOUNT=0 → match CPU core count
    set(HCETHREADPOOLSCHEDULERCOUNT 0 CACHE STRING "HCE threadpool scheduler count (0 = auto/cores)" FORCE)
    add_subdirectory("${HCE_DIR}" "${CMAKE_BINARY_DIR}/hce_build" EXCLUDE_FROM_ALL)
endif()

# Make HCE headers visible to every target that includes bwgame.h
if(HCE_DIR)
  include_directories("${HCE_DIR}/inc" "${HCE_DIR}/loguru")
endif()

add_subdirectory(bwapi)
