cmake_minimum_required(VERSION 3.26)
project(fastDiam VERSION 0.1.0 LANGUAGES CXX)

include(CTest)
include(GNUInstallDirs)

# cpp-utils is fetched at configure time at a pinned commit. Keep its own tests
# out of the fastDiam test tree while the subproject is configured.
include(FetchContent)
# TS 32.299 PS-Information has 74 fields; yautils reflects aggregates up to this limit.
set(CPP_UTILS_REFLECT_MAX_FIELDS 128 CACHE STRING "Maximum number of fields supported by reflect" FORCE)
set(FASTDIAM_BUILD_TESTING ${BUILD_TESTING})
set(BUILD_TESTING OFF CACHE BOOL "Temporarily disable tests for the cpp_utils subproject" FORCE)
FetchContent_Declare(
  cpp_utils
  GIT_REPOSITORY https://github.com/Wintari/yet-another-cpp-utils.git
  GIT_TAG 95a5319b5d3e615b7f2d77869c4510cda60839dc
  GIT_PROGRESS TRUE
)
FetchContent_MakeAvailable(cpp_utils)
set(BUILD_TESTING ${FASTDIAM_BUILD_TESTING} CACHE BOOL "Build fastDiam tests" FORCE)

add_library(fastdiam-codec INTERFACE)
add_library(fastdiam::codec ALIAS fastdiam-codec)
target_compile_features(fastdiam-codec INTERFACE cxx_std_20)
target_link_libraries(fastdiam-codec INTERFACE yautils::allocators yautils::intrusiveContainers yautils::expected yautils::reflect yautils::staticHash)
set(FASTDIAM_PUBLIC_INCLUDE_DIRS
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_include_directories(fastdiam-codec INTERFACE ${FASTDIAM_PUBLIC_INCLUDE_DIRS})

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(fastdiam-codec INTERFACE -fno-exceptions -fno-rtti -Wall -Wextra -Wpedantic)
endif()

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/fastdiam" DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")

# Generated message and AVP types; one-way dependency on the hand-written codec.
add_library(fastdiam-dictionary INTERFACE)
add_library(fastdiam::dictionary ALIAS fastdiam-dictionary)
target_link_libraries(fastdiam-dictionary INTERFACE fastdiam-codec)

if(BUILD_TESTING)
  set(BUILD_GMOCK OFF CACHE BOOL "Disable GoogleMock for fastDiam tests" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "Do not install GoogleTest" FORCE)
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.18.0
    GIT_SHALLOW TRUE
    GIT_PROGRESS TRUE
  )
  FetchContent_MakeAvailable(googletest)
  add_subdirectory(tests)
endif()
