// components/bmp280/src/bmp280_compensator.cpp
#include "bmp280_compensator.hpp"

namespace bmp280 {

// The datasheet algorithm relies on arithmetic right shift for negative
// values. GCC on ESP-IDF and on the Linux host implements it that way.
int32_t
Bmp280Compensator::temperature_centi_c(int32_t adc_temperature, const Bmp280Calibration& calibration, int32_t& t_fine)
{
    const int32_t dig_t1 = static_cast<int32_t>(calibration.dig_t1);
    const int32_t dig_t2 = static_cast<int32_t>(calibration.dig_t2);
    const int32_t dig_t3 = static_cast<int32_t>(calibration.dig_t3);

    const int32_t var1 = ((((adc_temperature >> 3) - (dig_t1 << 1))) * dig_t2) >> 11;
    const int32_t var2 =
        (((((adc_temperature >> 4) - dig_t1) * ((adc_temperature >> 4) - dig_t1)) >> 12) * dig_t3) >> 14;

    t_fine = var1 + var2;
    return (t_fine * 5 + 128) >> 8;
}

uint32_t
Bmp280Compensator::pressure_q24_8_pa(int32_t adc_pressure, const Bmp280Calibration& calibration, int32_t t_fine)
{
    const int64_t dig_p1 = static_cast<int64_t>(calibration.dig_p1);
    const int64_t dig_p2 = static_cast<int64_t>(calibration.dig_p2);
    const int64_t dig_p3 = static_cast<int64_t>(calibration.dig_p3);
    const int64_t dig_p4 = static_cast<int64_t>(calibration.dig_p4);
    const int64_t dig_p5 = static_cast<int64_t>(calibration.dig_p5);
    const int64_t dig_p6 = static_cast<int64_t>(calibration.dig_p6);
    const int64_t dig_p7 = static_cast<int64_t>(calibration.dig_p7);
    const int64_t dig_p8 = static_cast<int64_t>(calibration.dig_p8);
    const int64_t dig_p9 = static_cast<int64_t>(calibration.dig_p9);

    int64_t var1 = static_cast<int64_t>(t_fine) - 128000;
    int64_t var2 = var1 * var1 * dig_p6;
    var2 = var2 + ((var1 * dig_p5) << 17);
    var2 = var2 + (dig_p4 << 35);
    var1 = ((var1 * var1 * dig_p3) >> 8) + ((var1 * dig_p2) << 12);
    var1 = (((static_cast<int64_t>(1) << 47) + var1) * dig_p1) >> 33;

    if (var1 == 0) {
        return 0;
    }

    int64_t pressure = 1048576 - adc_pressure;
    pressure = (((pressure << 31) - var2) * 3125) / var1;

    const int64_t var1_pressure = (dig_p9 * (pressure >> 13) * (pressure >> 13)) >> 25;
    const int64_t var2_pressure = (dig_p8 * pressure) >> 19;
    pressure = ((pressure + var1_pressure + var2_pressure) >> 8) + (dig_p7 << 4);

    return static_cast<uint32_t>(pressure);
}

int32_t Bmp280Compensator::q24_8_to_pa(uint32_t pressure_q24_8)
{
    return static_cast<int32_t>(pressure_q24_8 >> 8);
}

} // namespace bmp280
