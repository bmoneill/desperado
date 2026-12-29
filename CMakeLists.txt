# See https://honeytreelabs.com/posts/cmake-unity-integration

cmake_minimum_required(VERSION 3.31.6)
project("desperado" VERSION 0.1.0 LANGUAGES C)
include(CTest)

option(TEST "Build tests" OFF)
option(LIBONLY "Build libdesperado only" OFF)
option(WERROR "Treat compiler warnings as errors" OFF)

# Version, with the commit if this is a Git checkout. A source archive may be unpacked inside of
# another repository, whose commit would be wrong.
set(DESPERADO_VERSION ${PROJECT_VERSION})
if(EXISTS "${PROJECT_SOURCE_DIR}/.git")
  execute_process(
      COMMAND git rev-parse --short HEAD
      WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
      OUTPUT_VARIABLE GIT_COMMIT_HASH
      OUTPUT_STRIP_TRAILING_WHITESPACE
      ERROR_QUIET
  )
  if(GIT_COMMIT_HASH)
    set(DESPERADO_VERSION "${PROJECT_VERSION}+${GIT_COMMIT_HASH}")
  endif()
endif()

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
