#include "bmp.hpp"

#include <limits>

namespace bmp {

namespace {

bool WriteU16(std::ostream &output, uint16_t value) {
  char b0 = (char)(value & 0xFFu);
  char b1 = (char)((value >> 8u) & 0xFFu);
  output.put(b0);
  output.put(b1);
  return output.good();
}

bool WriteU32(std::ostream &output, uint32_t value) {
  char b0 = (char)(value & 0xFFu);
  char b1 = (char)((value >> 8u) & 0xFFu);
  char b2 = (char)((value >> 16u) & 0xFFu);
  char b3 = (char)((value >> 24u) & 0xFFu);
  output.put(b0);
  output.put(b1);
  output.put(b2);
  output.put(b3);
  return output.good();
}

bool ReadU16(std::istream &input, uint16_t *value) {
  int b0 = input.get();
  int b1 = input.get();
  if (b0 == std::char_traits<char>::eof() ||
      b1 == std::char_traits<char>::eof()) {
    return false;
  }
  *value = (uint16_t)(((uint16_t)b0) | ((uint16_t)b1 << 8u));
  return true;
}

bool ReadU32(std::istream &input, uint32_t *value) {
  int b0 = input.get();
  int b1 = input.get();
  int b2 = input.get();
  int b3 = input.get();
  if (b0 == std::char_traits<char>::eof() ||
      b1 == std::char_traits<char>::eof() ||
      b2 == std::char_traits<char>::eof() ||
      b3 == std::char_traits<char>::eof()) {
    return false;
  }
  *value = (uint32_t)(((uint32_t)b0) | ((uint32_t)b1 << 8u) |
                      ((uint32_t)b2 << 16u) | ((uint32_t)b3 << 24u));
  return true;
}

bool ReadI32(std::istream &input, int32_t *value) {
  uint32_t raw = 0;
  if (!ReadU32(input, &raw)) {
    return false;
  }
  *value = (int32_t)raw;
  return true;
}

} // namespace

Bmp::Bmp() : width_(0), height_(0), pixels_() {}

Bmp::Bmp(int32_t width, int32_t height, const std::vector<Color> &pixels)
    : width_(width), height_(height), pixels_(pixels) {}

bool Bmp::Read(std::istream &input) {
  width_ = 0;
  height_ = 0;
  pixels_.clear();

  uint16_t file_type = 0;
  if (!ReadU16(input, &file_type) || file_type != 0x4D42u) {
    return false;
  }

  uint32_t file_size = 0;
  uint16_t reserved1 = 0;
  uint16_t reserved2 = 0;
  uint32_t data_offset = 0;
  if (!ReadU32(input, &file_size) || !ReadU16(input, &reserved1) ||
      !ReadU16(input, &reserved2) || !ReadU32(input, &data_offset)) {
    return false;
  }

  uint32_t dib_size = 0;
  if (!ReadU32(input, &dib_size) || dib_size != 40u) {
    return false;
  }

  int32_t width = 0;
  int32_t height = 0;
  uint16_t planes = 0;
  uint16_t bits_per_pixel = 0;
  uint32_t compression = 0;
  uint32_t image_size = 0;
  uint32_t x_ppm = 0;
  uint32_t y_ppm = 0;
  uint32_t colors_used = 0;
  uint32_t colors_important = 0;

  if (!ReadI32(input, &width) || !ReadI32(input, &height) ||
      !ReadU16(input, &planes) || !ReadU16(input, &bits_per_pixel) ||
      !ReadU32(input, &compression) || !ReadU32(input, &image_size) ||
      !ReadU32(input, &x_ppm) || !ReadU32(input, &y_ppm) ||
      !ReadU32(input, &colors_used) || !ReadU32(input, &colors_important)) {
    return false;
  }

  if (planes != 1u || bits_per_pixel != 24u || compression != 0u ||
      width <= 0 || height == 0 ||
      height == std::numeric_limits<int32_t>::min()) {
    return false;
  }

  int32_t rows = height > 0 ? height : -height;
  uint32_t width_u32 = (uint32_t)width;
  uint32_t rows_u32 = (uint32_t)rows;

  if (width_u32 > std::numeric_limits<uint32_t>::max() / 3u) {
    return false;
  }
  uint32_t row_pixels_size = width_u32 * 3u;
  uint32_t row_padding = (4u - (row_pixels_size % 4u)) % 4u;
  uint32_t row_size = row_pixels_size + row_padding;
  if (rows_u32 != 0u &&
      row_size > std::numeric_limits<uint32_t>::max() / rows_u32) {
    return false;
  }
  uint32_t total_size = row_size * rows_u32;

  if (image_size != 0u && image_size != total_size) {
    return false;
  }
  const auto pixel_start = input.tellg();
  input.seekg(0, std::ios::end);
  const auto file_end = input.tellg();
  if (!input || file_end < pixel_start ||
      static_cast<uint64_t>(file_end - pixel_start) + 54u <
          static_cast<uint64_t>(data_offset) + total_size) {
    return false;
  }
  input.seekg(pixel_start);
  if (!input) {
    return false;
  }

  uint32_t header_size = 14u + dib_size;
  if (data_offset < header_size) {
    return false;
  }
  uint32_t skip_size = data_offset - header_size;
  for (uint32_t i = 0; i < skip_size; ++i) {
    if (input.get() == std::char_traits<char>::eof()) {
      return false;
    }
  }

  size_t pixel_count = (size_t)width_u32 * (size_t)rows_u32;
  pixels_.assign(pixel_count, Color{0u, 0u, 0u});

  for (int32_t src_row = 0; src_row < rows; ++src_row) {
    int32_t dst_row = height > 0 ? (rows - 1 - src_row) : src_row;
    for (int32_t x = 0; x < width; ++x) {
      int b = input.get();
      int g = input.get();
      int r = input.get();
      if (b == std::char_traits<char>::eof() ||
          g == std::char_traits<char>::eof() ||
          r == std::char_traits<char>::eof()) {
        return false;
      }
      size_t index = (size_t)dst_row * (size_t)width + (size_t)x;
      pixels_[index] = Color{(uint8_t)r, (uint8_t)g, (uint8_t)b};
    }
    for (uint32_t pad = 0; pad < row_padding; ++pad) {
      if (input.get() == std::char_traits<char>::eof()) {
        return false;
      }
    }
  }

  if (image_size != 0u && image_size != total_size) {
    return false;
  }

  width_ = width;
  height_ = rows;
  return true;
}

bool Bmp::Write(std::ostream &output) const {
  return Write(output, width_, height_, pixels_);
}

bool Bmp::Write(std::ostream &output, int32_t width, int32_t height,
                const std::vector<Color> &pixels) {
  if (width <= 0 || height <= 0) {
    return false;
  }

  size_t expected_count = (size_t)width * (size_t)height;
  if (pixels.size() != expected_count) {
    return false;
  }

  uint32_t width_u32 = (uint32_t)width;
  uint32_t height_u32 = (uint32_t)height;
  if (width_u32 > std::numeric_limits<uint32_t>::max() / 3u) {
    return false;
  }

  uint32_t row_pixels_size = width_u32 * 3u;
  uint32_t row_padding = (4u - (row_pixels_size % 4u)) % 4u;
  uint32_t row_size = row_pixels_size + row_padding;
  if (height_u32 != 0u &&
      row_size > std::numeric_limits<uint32_t>::max() / height_u32) {
    return false;
  }

  uint32_t image_size = row_size * height_u32;
  if (image_size > std::numeric_limits<uint32_t>::max() - 54u) {
    return false;
  }
  uint32_t file_size = 14u + 40u + image_size;

  if (!WriteU16(output, 0x4D42u) || !WriteU32(output, file_size) ||
      !WriteU16(output, 0u) || !WriteU16(output, 0u) ||
      !WriteU32(output, 54u) || !WriteU32(output, 40u) ||
      !WriteU32(output, width_u32) || !WriteU32(output, height_u32) ||
      !WriteU16(output, 1u) || !WriteU16(output, 24u) ||
      !WriteU32(output, 0u) || !WriteU32(output, image_size) ||
      !WriteU32(output, 0u) || !WriteU32(output, 0u) || !WriteU32(output, 0u) ||
      !WriteU32(output, 0u)) {
    return false;
  }

  for (int32_t y = height - 1; y >= 0; --y) {
    for (int32_t x = 0; x < width; ++x) {
      size_t index = (size_t)y * (size_t)width + (size_t)x;
      const Color &color = pixels[index];
      output.put((char)color.b);
      output.put((char)color.g);
      output.put((char)color.r);
      if (!output.good()) {
        return false;
      }
    }
    for (uint32_t pad = 0; pad < row_padding; ++pad) {
      output.put(0);
      if (!output.good()) {
        return false;
      }
    }
  }

  return output.good();
}

int32_t Bmp::Width() const { return width_; }

int32_t Bmp::Height() const { return height_; }

const std::vector<Color> &Bmp::Pixels() const { return pixels_; }

} // namespace bmp
