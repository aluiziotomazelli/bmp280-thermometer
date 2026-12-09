// components/bmp280/include/interfaces/i_bmp280_sensor.hpp
#pragma once

#include "bmp280_types.hpp"
#include "esp_err.h"

namespace bmp280 {

class IBmp280Sensor
{
public:
    virtual ~IBmp280Sensor() = default;

    virtual esp_err_t init() = 0;
    virtual esp_err_t read(Bmp280Sample& out) = 0;
};

} // namespace bmp280
