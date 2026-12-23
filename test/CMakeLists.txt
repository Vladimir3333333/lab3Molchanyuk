set(target ${MP2_TESTS})

file(GLOB hdrs "*.h*")
file(GLOB srcs "*.c*")

add_executable(${target} ${srcs} ${hdrs})
target_include_directories(${target} PRIVATE
  "${MP2_GTEST_INCLUDES}"
  "${MP2_INCLUDES}"
)
target_link_libraries(${target} PRIVATE gtest ${MP2_LIBRARY})
target_compile_features(${target} PRIVATE cxx_std_17)

if(MSVC)
  target_compile_options(${target} PRIVATE /W4 /utf-8)
else()
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME ${target} COMMAND ${target})

set_target_properties(${target} PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
  FOLDER "tests"
)
