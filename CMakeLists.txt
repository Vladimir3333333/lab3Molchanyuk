cmake_minimum_required(VERSION 3.16)

# Google Mock не нужен: используются только Google-тесты.
option(BUILD_GMOCK "Builds the googlemock subproject" OFF)
option(BUILD_SAMPLES "Builds the sample calculator" ON)

project(translator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
enable_testing()

set(MP2_LIBRARY "translator")
set(MP2_TESTS "test_translator")
set(MP2_INCLUDES "${PROJECT_SOURCE_DIR}/include")

add_subdirectory(src)

if(BUILD_SAMPLES)
  add_subdirectory(samples)
endif()

if(BUILD_TESTING)
  # GoogleTest 1.18.0 лежит в репозитории, поэтому сеть при сборке не нужна.
  add_subdirectory("${PROJECT_SOURCE_DIR}/gtest/googletest-1.18.0")
  set(MP2_GTEST_INCLUDES "${gtest_SOURCE_DIR}/include/gtest")
  add_subdirectory(test)
endif()

message(STATUS "")
message(STATUS "General configuration for translator")
message(STATUS "======================================")
message(STATUS "   C++ standard: 17")
message(STATUS "   Build tests:  ${BUILD_TESTING}")
message(STATUS "   Build samples: ${BUILD_SAMPLES}")
message(STATUS "")
