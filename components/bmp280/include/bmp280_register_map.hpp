// components/bmp280/include/bmp280_register_map.hpp
#pragma once

#include <cstddef>
#include <cstdint>

namespace bmp280::reg {

constexpr uint8_t CHIP_ID = 0xD0;
constexpr uint8_t RESET = 0xE0;
constexpr uint8_t STATUS = 0xF3;
constexpr uint8_t CTRL_MEAS = 0xF4;
constexpr uint8_t CONFIG = 0xF5;
constexpr uint8_t DATA = 0xF7;
constexpr uint8_t CALIBRATION = 0x88;

constexpr uint8_t RESET_CMD = 0xB6;

constexpr uint8_t CHIP_ID_BMP280_1 = 0x56;
constexpr uint8_t CHIP_ID_BMP280_2 = 0x57;
constexpr uint8_t CHIP_ID_BMP280_3 = 0x58;

constexpr size_t CALIBRATION_LENGTH = 24;
constexpr size_t RAW_DATA_LENGTH = 6;
constexpr int32_t RAW_ADC_UNSET = 0x80000;

} // namespace bmp280::reg
