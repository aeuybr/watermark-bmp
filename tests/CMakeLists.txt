add_executable(watermark_tests test_main.cpp)
target_link_libraries(watermark_tests PRIVATE watermark)
target_compile_definitions(watermark_tests PRIVATE EXAMPLES_DIR="${PROJECT_SOURCE_DIR}/examples")

foreach(test_name bmp watermark examples)
  add_test(NAME ${test_name} COMMAND watermark_tests ${test_name})
endforeach()

add_test(NAME cli COMMAND ${CMAKE_COMMAND}
  -DPROGRAM=$<TARGET_FILE:watermarkbmp>
  -DEXAMPLES_DIR=${PROJECT_SOURCE_DIR}/examples
  -DTEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/cli
  -P ${CMAKE_CURRENT_SOURCE_DIR}/cli.cmake)
