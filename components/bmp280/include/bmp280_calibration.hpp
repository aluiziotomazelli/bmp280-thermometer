// components/bmp280/include/bmp280_calibration.hpp
#pragma once

#include <cstddef>
#include <cstdint>

#include "esp_err.h"

namespace bmp280 {

struct Bmp280Calibration
{
    uint16_t dig_t1{0};
    int16_t dig_t2{0};
    int16_t dig_t3{0};
    uint16_t dig_p1{0};
    int16_t dig_p2{0};
    int16_t dig_p3{0};
    int16_t dig_p4{0};
    int16_t dig_p5{0};
    int16_t dig_p6{0};
    int16_t dig_p7{0};
    int16_t dig_p8{0};
    int16_t dig_p9{0};

    static esp_err_t parse(const uint8_t* data, size_t length, Bmp280Calibration& out);
    bool is_valid() const;
};

} // namespace bmp280
