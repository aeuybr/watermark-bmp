#include "watermark.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

void Check(bool condition, const char *message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

bool SameColor(const bmp::Color &a, const bmp::Color &b) {
  return a.r == b.r && a.g == b.g && a.b == b.b;
}

void CheckImages(const bmp::Bmp &a, const bmp::Bmp &b) {
  Check(a.Width() == b.Width() && a.Height() == b.Height(), "Image dimensions differ");
  Check(a.Pixels().size() == b.Pixels().size(), "Pixel counts differ");
  for (size_t i = 0; i < a.Pixels().size(); ++i) {
    Check(SameColor(a.Pixels()[i], b.Pixels()[i]), "Pixels differ");
  }
}

std::string Encode(const bmp::Bmp &image) {
  std::ostringstream output(std::ios::binary);
  Check(image.Write(output), "Cannot write BMP");
  return output.str();
}

bmp::Bmp Decode(const std::string &bytes) {
  std::istringstream input(bytes, std::ios::binary);
  bmp::Bmp image;
  Check(image.Read(input), "Cannot read BMP");
  return image;
}

void Put32(std::string &bytes, size_t offset, uint32_t value) {
  for (size_t i = 0; i < 4; ++i) {
    bytes[offset + i] = static_cast<char>((value >> (i * 8)) & 255u);
  }
}

uint32_t Get32(const std::string &bytes, size_t offset) {
  uint32_t result = 0;
  for (size_t i = 0; i < 4; ++i) {
    result |= static_cast<uint32_t>(static_cast<unsigned char>(bytes[offset + i])) << (i * 8);
  }
  return result;
}

void Reject(const std::string &bytes) {
  std::istringstream input(bytes, std::ios::binary);
  bmp::Bmp image;
  Check(!image.Read(input), "Invalid BMP was accepted");
}

void TestBmp() {
  for (int width = 1; width <= 5; ++width) {
    std::vector<bmp::Color> pixels;
    for (int i = 0; i < width * 3; ++i) {
      pixels.push_back({static_cast<uint8_t>(i * 11), static_cast<uint8_t>(i * 7),
                        static_cast<uint8_t>(i * 3)});
    }
    const bmp::Bmp original(width, 3, pixels);
    const auto bytes = Encode(original);
    const size_t stride = (width * 3 + 3) / 4 * 4;
    Check(bytes.size() == 54 + stride * 3, "Wrong padding or file length");
    Check(Get32(bytes, 2) == bytes.size(), "Wrong bfSize");
    Check(Get32(bytes, 10) == 54 && Get32(bytes, 14) == 40, "Wrong header size");
    Check(Get32(bytes, 34) == stride * 3, "Wrong biSizeImage");
    Check(static_cast<uint8_t>(bytes[54]) == pixels[width * 2].b, "Wrong bottom-up or BGR order");
    for (size_t row = 0; row < 3; ++row) {
      for (size_t pad = width * 3; pad < stride; ++pad) {
        Check(bytes[54 + row * stride + pad] == 0, "Nonzero padding");
      }
    }
    CheckImages(original, Decode(bytes));
    auto top_down = bytes;
    Put32(top_down, 22, static_cast<uint32_t>(-3));
    for (size_t row = 0; row < 3; ++row) {
      top_down.replace(54 + row * stride, stride, bytes.substr(54 + (2 - row) * stride, stride));
    }
    CheckImages(original, Decode(top_down));
    auto offset = bytes;
    offset.insert(54, 7, '\0');
    Put32(offset, 10, 61);
    Put32(offset, 2, static_cast<uint32_t>(offset.size()));
    CheckImages(original, Decode(offset));
    auto zero_size = bytes;
    Put32(zero_size, 34, 0);
    CheckImages(original, Decode(zero_size));
    for (size_t length = 0; length < bytes.size(); ++length) {
      Reject(bytes.substr(0, length));
    }
  }
  const auto valid = Encode(bmp::Bmp(2, 2, std::vector<bmp::Color>(4, {10, 20, 30})));
  for (auto field : std::vector<std::pair<size_t, uint32_t>>{
           {0, 0}, {10, 53}, {10, 0xffffffffu}, {14, 108}, {14, 0xffffffffu},
           {18, 0}, {18, 0xffffffffu}, {18, 0x7fffffffu}, {22, 0},
           {22, 0x80000000u}, {26, 0}, {28, 32}, {30, 1}, {34, 1}}) {
    auto broken = valid;
    Put32(broken, field.first, field.second);
    Reject(broken);
  }
  std::ostringstream output;
  Check(!bmp::Bmp().Write(output), "Empty image was written");
  Check(!bmp::Bmp(2, 2, {}).Write(output), "Invalid pixel count was written");
  output.setstate(std::ios::badbit);
  Check(!bmp::Bmp(1, 1, {{0, 0, 0}}).Write(output), "Write failure was ignored");
}

void TestWatermark() {
  Check(SameColor(watermark::BlendPixel({200, 255, 0}, {100, 255, 255}),
                  {150, 255, 127}), "Blend overflow or rounding error");
  const bmp::Color color{80, 120, 200};
  const bmp::Bmp base(5, 5, std::vector<bmp::Color>(25, color));
  CheckImages(base, watermark::ApplyWatermark(base, base));
  for (const bmp::Color mark_color : {bmp::Color{255, 255, 255}, bmp::Color{0, 0, 0},
                                     bmp::Color{255, 0, 0}}) {
    const bmp::Bmp mark(2, 2, std::vector<bmp::Color>(4, mark_color));
    const auto result = watermark::ApplyWatermark(base, mark);
    for (int y = 0; y < 5; ++y) {
      for (int x = 0; x < 5; ++x) {
        const auto expected = x >= 3 && y >= 3 ? watermark::BlendPixel(color, mark_color) : color;
        Check(SameColor(result.Pixels()[y * 5 + x], expected), "Wrong watermark area");
        Check(SameColor(base.Pixels()[y * 5 + x], color), "Base was modified");
      }
    }
    CheckImages(result, Decode(Encode(result)));
  }
  const auto mixed = watermark::ApplyWatermark(
      bmp::Bmp(10, 10, std::vector<bmp::Color>(100, {0, 255, 0})),
      bmp::Bmp(5, 5, std::vector<bmp::Color>(25, {255, 0, 0})));
  Check(SameColor(mixed.Pixels()[99], {127, 127, 0}), "Red-green blend failed");
  Check(SameColor(mixed.Pixels()[0], {0, 255, 0}), "Pixel outside watermark changed");
  for (const auto &invalid : {bmp::Bmp(), bmp::Bmp(2, 2, {}),
                              bmp::Bmp(6, 1, std::vector<bmp::Color>(6)),
                              bmp::Bmp(1, 6, std::vector<bmp::Color>(6))}) {
    bool rejected = false;
    try {
      watermark::ApplyWatermark(base, invalid);
    } catch (const std::invalid_argument &) {
      rejected = true;
    }
    Check(rejected, "Invalid watermark was accepted");
  }
}

bmp::Bmp LoadExample(const char *name) {
  std::ifstream input(std::string(EXAMPLES_DIR) + "/" + name, std::ios::binary);
  bmp::Bmp image;
  Check(input.is_open() && image.Read(input), "Cannot load example");
  return image;
}

void TestExamples() {
  const auto result = watermark::ApplyWatermark(LoadExample("original.bmp"),
                                                LoadExample("watermark.bmp"));
  CheckImages(result, LoadExample("expected.bmp"));
  CheckImages(result, Decode(Encode(result)));
}

}

int main(int argc, char **argv) {
  try {
    Check(argc == 2, "Specify test name");
    const std::string name = argv[1];
    if (name == "bmp") TestBmp();
    else if (name == "watermark") TestWatermark();
    else if (name == "examples") TestExamples();
    else throw std::runtime_error("Unknown test");
  } catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
  }
  return 0;
}
