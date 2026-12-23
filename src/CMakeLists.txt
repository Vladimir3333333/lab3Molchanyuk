set(target ${MP2_LIBRARY})

file(GLOB hdrs "*.h*" "${MP2_INCLUDES}/*.h*")
file(GLOB srcs "*.c*")

add_library(${target} STATIC ${srcs} ${hdrs})
target_include_directories(${target} PUBLIC "${MP2_INCLUDES}")
target_compile_features(${target} PUBLIC cxx_std_17)

if(MSVC)
  target_compile_options(${target} PRIVATE /W4 /utf-8)
else()
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endif()
