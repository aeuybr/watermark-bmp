#include "test_image.hpp"

#include <cstddef>
#include <vector>

namespace examples {

bmp::Bmp MakeTestImage() {
  const int width = 4;
  const int height = 4;
  std::vector<bmp::Color> pixels(static_cast<size_t>(width) * height);

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const bmp::Color color{static_cast<uint8_t>(x * 64),
                             static_cast<uint8_t>(y * 64),
                             static_cast<uint8_t>(128)};
      pixels[static_cast<size_t>(y) * width + x] = color;
    }
  }

  return bmp::Bmp(width, height, pixels);
}

} // namespace examples
