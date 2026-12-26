cmake_minimum_required(VERSION 3.26)
project(fastDiam VERSION 0.1.0 LANGUAGES CXX)

find_package(cpp_utils CONFIG REQUIRED)

add_library(fastdiamCore INTERFACE)
add_library(fastdiam::core ALIAS fastdiamCore)
target_compile_features(fastdiamCore INTERFACE cxx_std_20)
target_link_libraries(fastdiamCore INTERFACE yautils::allocators yautils::reflect)
target_include_directories(fastdiamCore INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/libs/core/include>")

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(fastdiamCore INTERFACE -fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
  add_subdirectory(libs/core/tests)
endif()

option(FASTDIAM_BUILD_BENCHMARKS "Build synthetic fastDiam benchmarks" OFF)
if(FASTDIAM_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()
