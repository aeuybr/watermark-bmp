#pragma once

#include <cstdint>
#include <istream>
#include <ostream>
#include <vector>

namespace bmp {

struct Color {
  uint8_t r;
  uint8_t g;
  uint8_t b;
};

class Bmp {
public:
  Bmp();
  Bmp(int32_t width, int32_t height, const std::vector<Color> &pixels);

  bool Read(std::istream &input);
  bool Write(std::ostream &output) const;

  static bool Write(std::ostream &output, int32_t width, int32_t height,
                    const std::vector<Color> &pixels);

  int32_t Width() const;
  int32_t Height() const;
  const std::vector<Color> &Pixels() const;

private:
  int32_t width_;
  int32_t height_;
  std::vector<Color> pixels_;
};

} // namespace bmp
