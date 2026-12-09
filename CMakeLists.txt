cmake_minimum_required(VERSION 3.10)
project(watermarkbmp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(bmp)

add_executable(watermarkbmp main.cpp)
target_link_libraries(watermarkbmp PRIVATE bmp)
