// components/bmp280/include/bmp280_types.hpp
#pragma once

#include <cstdint>

namespace bmp280 {

enum class Bmp280Oversampling : uint8_t
{
    SKIP = 0,
    X1 = 1,
    X2 = 2,
    X4 = 3,
    X8 = 4,
    X16 = 5,
};

enum class Bmp280Filter : uint8_t
{
    OFF = 0,
    X2 = 1,
    X4 = 2,
    X8 = 3,
    X16 = 4,
};

enum class Bmp280Standby : uint8_t
{
    MS_0_5 = 0,
    MS_62_5 = 1,
    MS_125 = 2,
    MS_250 = 3,
    MS_500 = 4,
    MS_1000 = 5,
    MS_2000 = 6,
    MS_4000 = 7,
};

enum class Bmp280PowerMode : uint8_t
{
    SLEEP = 0,
    FORCED = 1,
    NORMAL = 3,
};

struct Bmp280Config
{
    uint16_t i2c_address{0x76};
    Bmp280Oversampling temperature_oversampling{Bmp280Oversampling::X2};
    Bmp280Oversampling pressure_oversampling{Bmp280Oversampling::X16};
    Bmp280Filter filter{Bmp280Filter::X4};
    Bmp280Standby standby{Bmp280Standby::MS_1000};
    Bmp280PowerMode mode{Bmp280PowerMode::NORMAL};
    int xfer_timeout_ms{100};
    uint32_t reset_delay_us{2000};
};

struct Bmp280RawSample
{
    int32_t adc_temperature{0};
    int32_t adc_pressure{0};
};

struct Bmp280Sample
{
    int32_t temperature_centi_c{0};
    int32_t pressure_pa{0};
};

constexpr int32_t BMP280_TEMPERATURE_MIN_CENTI_C = -4000;
constexpr int32_t BMP280_TEMPERATURE_MAX_CENTI_C = 8500;
constexpr int32_t BMP280_PRESSURE_MIN_PA = 30000;
constexpr int32_t BMP280_PRESSURE_MAX_PA = 110000;

} // namespace bmp280
