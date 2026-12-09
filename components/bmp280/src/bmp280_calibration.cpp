// components/bmp280/src/bmp280_calibration.cpp
#include "bmp280_calibration.hpp"

#include "bmp280_register_map.hpp"

namespace bmp280 {

namespace {

uint16_t read_u16(const uint8_t* data, size_t index)
{
    return static_cast<uint16_t>(static_cast<uint16_t>(data[index + 1]) << 8 | data[index]);
}

} // namespace

esp_err_t Bmp280Calibration::parse(const uint8_t* data, size_t length, Bmp280Calibration& out)
{
    if (data == nullptr || length < reg::CALIBRATION_LENGTH) {
        return ESP_ERR_INVALID_SIZE;
    }

    Bmp280Calibration parsed;
    parsed.dig_t1 = read_u16(data, 0);
    parsed.dig_t2 = static_cast<int16_t>(read_u16(data, 2));
    parsed.dig_t3 = static_cast<int16_t>(read_u16(data, 4));
    parsed.dig_p1 = read_u16(data, 6);
    parsed.dig_p2 = static_cast<int16_t>(read_u16(data, 8));
    parsed.dig_p3 = static_cast<int16_t>(read_u16(data, 10));
    parsed.dig_p4 = static_cast<int16_t>(read_u16(data, 12));
    parsed.dig_p5 = static_cast<int16_t>(read_u16(data, 14));
    parsed.dig_p6 = static_cast<int16_t>(read_u16(data, 16));
    parsed.dig_p7 = static_cast<int16_t>(read_u16(data, 18));
    parsed.dig_p8 = static_cast<int16_t>(read_u16(data, 20));
    parsed.dig_p9 = static_cast<int16_t>(read_u16(data, 22));

    out = parsed;
    return ESP_OK;
}

bool Bmp280Calibration::is_valid() const
{
    return dig_p1 != 0;
}

} // namespace bmp280
