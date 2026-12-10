cmake_minimum_required(VERSION 3.20)
project(watermarkbmp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(MSVC)
  add_compile_options(/W4 /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_subdirectory(bmp)
add_subdirectory(watermark)

add_executable(watermarkbmp main.cpp)
target_link_libraries(watermarkbmp PRIVATE watermark)

include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
