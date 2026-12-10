#pragma once

#include "bmp.hpp"

namespace watermark {

bmp::Color BlendPixel(const bmp::Color &original, const bmp::Color &mark);

} 