# See https://honeytreelabs.com/posts/cmake-unity-integration

cmake_minimum_required(VERSION 3.31.6)
project("desperado" C)
include(CTest)

option(TEST "Build tests" OFF)
option(LIBONLY "Build libdesperado only" OFF)
option(WERROR "Treat compiler warnings as errors" OFF)

execute_process(
    COMMAND git rev-parse --short HEAD
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE GIT_COMMIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

# Version
add_compile_definitions("DESPERADO_VERSION=\"${GIT_COMMIT_HASH}\"")

# C Standard
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Optimize by default. Multi-config generators choose the build type when building instead.
get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT IS_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Debug, Release, RelWithDebInfo or MinSizeRel" FORCE)
endif()

add_subdirectory(src)
if(TEST)
  add_subdirectory(external)
  add_subdirectory(tools)
  add_subdirectory(test)
endif()
