#include "watermark.hpp"

namespace watermark {

bmp::Color BlendPixel(const bmp::Color &original, const bmp::Color &mark) {
  const int red = static_cast<int>(original.r) + static_cast<int>(mark.r);
  const int green = static_cast<int>(original.g) + static_cast<int>(mark.g);
  const int blue = static_cast<int>(original.b) + static_cast<int>(mark.b);

  return bmp::Color{static_cast<uint8_t>(red / 2),
                    static_cast<uint8_t>(green / 2),
                    static_cast<uint8_t>(blue / 2)};
}

} // namespace watermark
