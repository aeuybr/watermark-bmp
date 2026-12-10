#pragma once

#include "bmp.hpp"

namespace watermark {

bmp::Color BlendPixel(const bmp::Color &original, const bmp::Color &mark);

// Возвращает копию основы со знаком справа внизу; alpha = 0.5.
// Бросает std::invalid_argument для некорректных изображений
// или если знак не помещается на основе. Исходные изображения не меняются.
bmp::Bmp ApplyWatermark(const bmp::Bmp &base, const bmp::Bmp &mark);

} // namespace watermark
