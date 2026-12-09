// components/bmp280/include/bmp280_compensator.hpp
#pragma once

#include <cstdint>

#include "bmp280_calibration.hpp"

namespace bmp280 {

class Bmp280Compensator
{
public:
    static int32_t temperature_centi_c(int32_t adc_temperature, const Bmp280Calibration& calibration, int32_t& t_fine);

    static uint32_t pressure_q24_8_pa(int32_t adc_pressure, const Bmp280Calibration& calibration, int32_t t_fine);

    static int32_t q24_8_to_pa(uint32_t pressure_q24_8);
};

} // namespace bmp280
