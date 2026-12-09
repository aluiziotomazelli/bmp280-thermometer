#include <cstdint>

#include "gtest/gtest.h"

#include "bmp280_calibration.hpp"
#include "bmp280_register_map.hpp"

using bmp280::Bmp280Calibration;

namespace {

constexpr uint8_t kCalibrationBytes[bmp280::reg::CALIBRATION_LENGTH] = {
    0x70, 0x6B, 0x43, 0x67, 0x18, 0xFC, 0x7D, 0x8E, 0x43, 0xD6, 0xD0, 0x0B,
    0x27, 0x0B, 0x8C, 0x00, 0xF9, 0xFF, 0x8C, 0x3C, 0xF8, 0xC6, 0x70, 0x17,
};

} // namespace

TEST(Bmp280Calibration, ParseKnownVector)
{
    Bmp280Calibration calibration;

    ASSERT_EQ(Bmp280Calibration::parse(kCalibrationBytes, sizeof(kCalibrationBytes), calibration), ESP_OK);

    EXPECT_EQ(calibration.dig_t1, 27504u);
    EXPECT_EQ(calibration.dig_t2, 26435);
    EXPECT_EQ(calibration.dig_t3, -1000);
    EXPECT_EQ(calibration.dig_p1, 36477u);
    EXPECT_EQ(calibration.dig_p2, -10685);
    EXPECT_EQ(calibration.dig_p3, 3024);
    EXPECT_EQ(calibration.dig_p4, 2855);
    EXPECT_EQ(calibration.dig_p5, 140);
    EXPECT_EQ(calibration.dig_p6, -7);
    EXPECT_EQ(calibration.dig_p7, 15500);
    EXPECT_EQ(calibration.dig_p8, -14600);
    EXPECT_EQ(calibration.dig_p9, 6000);
}

TEST(Bmp280Calibration, ParseRejectsShortBuffer)
{
    Bmp280Calibration calibration;

    EXPECT_EQ(
        Bmp280Calibration::parse(kCalibrationBytes, bmp280::reg::CALIBRATION_LENGTH - 1, calibration),
        ESP_ERR_INVALID_SIZE);
}

TEST(Bmp280Calibration, ParseRejectsNullBuffer)
{
    Bmp280Calibration calibration;

    EXPECT_EQ(Bmp280Calibration::parse(nullptr, bmp280::reg::CALIBRATION_LENGTH, calibration), ESP_ERR_INVALID_SIZE);
}

TEST(Bmp280Calibration, RejectsZeroP1)
{
    Bmp280Calibration calibration;
    calibration.dig_p1 = 0;

    EXPECT_FALSE(calibration.is_valid());
}

TEST(Bmp280Calibration, AcceptsNonZeroP1)
{
    Bmp280Calibration calibration;
    calibration.dig_p1 = 36477;

    EXPECT_TRUE(calibration.is_valid());
}
