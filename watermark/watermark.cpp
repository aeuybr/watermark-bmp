#include "watermark.hpp"

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace watermark {

namespace {

void ValidateImage(const bmp::Bmp &image) {
  if (image.Width() <= 0 || image.Height() <= 0) {
    throw std::invalid_argument("Размеры изображения должны быть положительными");
  }
  const uint64_t count = static_cast<uint64_t>(image.Width()) * image.Height();
  if (image.Pixels().size() != count) {
    throw std::invalid_argument("Количество пикселей не соответствует размерам изображения");
  }
}

} // namespace

bmp::Color BlendPixel(const bmp::Color &original, const bmp::Color &mark) {
  const int red = static_cast<int>(original.r) + static_cast<int>(mark.r);
  const int green = static_cast<int>(original.g) + static_cast<int>(mark.g);
  const int blue = static_cast<int>(original.b) + static_cast<int>(mark.b);

  return bmp::Color{static_cast<uint8_t>(red / 2),
                    static_cast<uint8_t>(green / 2),
                    static_cast<uint8_t>(blue / 2)};
}

bmp::Bmp ApplyWatermark(const bmp::Bmp &base, const bmp::Bmp &mark) {
  ValidateImage(base);
  ValidateImage(mark);
  if (mark.Width() > base.Width() || mark.Height() > base.Height()) {
    throw std::invalid_argument("Водяной знак больше исходного изображения");
  }

  std::vector<bmp::Color> pixels = base.Pixels();
  const int32_t start_x = base.Width() - mark.Width();
  const int32_t start_y = base.Height() - mark.Height();

  for (int32_t y = 0; y < mark.Height(); ++y) {
    for (int32_t x = 0; x < mark.Width(); ++x) {
      const size_t base_index = static_cast<size_t>(start_y + y) * base.Width()
                                + start_x + x;
      const size_t mark_index = static_cast<size_t>(y) * mark.Width() + x;
      pixels[base_index] = BlendPixel(pixels[base_index], mark.Pixels()[mark_index]);
    }
  }

  return bmp::Bmp(base.Width(), base.Height(), pixels);
}

} // namespace watermark
