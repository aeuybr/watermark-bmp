#include "bmp.hpp"

#include <fstream>
#include <iostream>
#include <vector>

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: watermarkbmp <output.bmp>\n";
    return 1;
  }

  const int width = 4;
  const int height = 4;
  std::vector<bmp::Color> pixels((size_t)width * (size_t)height);

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      bmp::Color color;
      color.r = (uint8_t)(x * 64);
      color.g = (uint8_t)(y * 64);
      color.b = (uint8_t)128;
      pixels[(size_t)y * (size_t)width + (size_t)x] = color;
    }
  }

  std::ofstream output(argv[1], std::ios::binary);
  if (!output.is_open()) {
    std::cerr << "cannot open output file\n";
    return 1;
  }

  if (!bmp::Bmp::Write(output, width, height, pixels)) {
    std::cerr << "cannot write bmp\n";
    return 1;
  }

  return 0;
}
