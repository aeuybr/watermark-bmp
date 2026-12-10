#include "watermark.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

bmp::Bmp LoadImage(const char *filename, const char *description) {
  std::ifstream input(filename, std::ios::binary);
  if (!input.is_open()) {
    throw std::runtime_error(std::string("Не удалось открыть ") + description
                             + ": " + filename);
  }
  bmp::Bmp image;
  if (!image.Read(input)) {
    throw std::runtime_error(std::string("Неподдерживаемый или повреждённый BMP (")
                             + description + "): " + filename);
  }
  return image;
}

} // namespace

int main(int argc, char **argv) {
  if (argc == 2 && std::string(argv[1]) == "--help") {
    std::cout << "Использование: watermarkbmp <original.bmp> <watermark.bmp> <result.bmp>\n";
    return 0;
  }
  if (argc != 4) {
    std::cerr << "Использование: watermarkbmp <original.bmp> <watermark.bmp> <result.bmp>\n";
    return 1;
  }

  try {
    for (int i = 1; i <= 2; ++i) {
      std::error_code error;
      if (std::filesystem::equivalent(argv[i], argv[3], error)) {
        throw std::runtime_error("Файл результата должен отличаться от входных файлов");
      }
    }
    std::cout << "Загрузка исходного изображения...\n";
    const bmp::Bmp base = LoadImage(argv[1], "исходное изображение");
    std::cout << "Загрузка водяного знака...\n";
    const bmp::Bmp mark = LoadImage(argv[2], "водяной знак");
    std::cout << "Наложение водяного знака...\n";
    const bmp::Bmp result = watermark::ApplyWatermark(base, mark);

    std::ofstream output(argv[3], std::ios::binary);
    if (!output.is_open()) {
      throw std::runtime_error(std::string("Не удалось открыть файл результата: ") + argv[3]);
    }
    if (!result.Write(output)) {
      throw std::runtime_error("Не удалось записать BMP");
    }
    output.close();
    if (!output) {
      throw std::runtime_error("Не удалось завершить запись BMP");
    }
    std::cout << "Результат сохранён: " << argv[3] << '\n';
  } catch (const std::exception &error) {
    std::cerr << "Ошибка: " << error.what() << '\n';
    return 1;
  }

  return 0;
}
