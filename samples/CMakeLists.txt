file(GLOB samples_list RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *.cpp)

foreach(sample_filename ${samples_list})
  get_filename_component(sample ${sample_filename} NAME_WE)

  add_executable(${sample} ${sample_filename})
  target_include_directories(${sample} PRIVATE "${MP2_INCLUDES}")
  target_link_libraries(${sample} PRIVATE ${MP2_LIBRARY})
  target_compile_features(${sample} PRIVATE cxx_std_17)

  if(MSVC)
    target_compile_options(${sample} PRIVATE /W4 /utf-8)
  else()
    target_compile_options(${sample} PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  set_target_properties(${sample} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    FOLDER "samples"
  )
endforeach()
