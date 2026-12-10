add_library(watermark watermark.cpp)
target_include_directories(watermark PUBLIC .)
target_link_libraries(watermark PUBLIC bmp)
