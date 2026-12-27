cmake_minimum_required(VERSION 3.26)
project(fastDiam VERSION 0.1.0 LANGUAGES CXX)

include(CTest)

# cpp-utils is fetched at configure time at a pinned commit. Keep its own tests
# out of the fastDiam test tree while the subproject is configured.
include(FetchContent)
set(FASTDIAM_BUILD_TESTING ${BUILD_TESTING})
set(BUILD_TESTING OFF CACHE BOOL "Temporarily disable tests for the cpp_utils subproject" FORCE)
FetchContent_Declare(
  cpp_utils
  GIT_REPOSITORY https://github.com/Wintari/yet-another-cpp-utils.git
  GIT_TAG 30293ea0b6307eac3cda7cfd4a4f11faa1e7286c
  GIT_PROGRESS TRUE
)
FetchContent_MakeAvailable(cpp_utils)
set(BUILD_TESTING ${FASTDIAM_BUILD_TESTING} CACHE BOOL "Build fastDiam tests" FORCE)

add_library(fastdiamCore INTERFACE)
add_library(fastdiam::core ALIAS fastdiamCore)
target_compile_features(fastdiamCore INTERFACE cxx_std_20)
target_link_libraries(fastdiamCore INTERFACE yautils::allocators yautils::intrusiveContainers yautils::expected yautils::reflect yautils::staticHash)
target_include_directories(fastdiamCore INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/core/include>")

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(fastdiamCore INTERFACE -fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic)
endif()

add_library(fastdiamGenerated INTERFACE)
add_library(fastdiam::generated ALIAS fastdiamGenerated)
target_link_libraries(fastdiamGenerated INTERFACE fastdiamCore)
target_include_directories(fastdiamGenerated INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/generated/include>")

if(BUILD_TESTING)
  add_subdirectory(core/tests)
  add_subdirectory(generated/tests)
endif()
