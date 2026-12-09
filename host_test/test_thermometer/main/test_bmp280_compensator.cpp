#include <cstdint>

#include "gtest/gtest.h"

#include "bmp280_calibration.hpp"
#include "bmp280_compensator.hpp"

using bmp280::Bmp280Calibration;
using bmp280::Bmp280Compensator;

namespace {

constexpr uint8_t kCalibrationBytes[24] = {
    0x70, 0x6B, 0x43, 0x67, 0x18, 0xFC, 0x7D, 0x8E, 0x43, 0xD6, 0xD0, 0x0B,
    0x27, 0x0B, 0x8C, 0x00, 0xF9, 0xFF, 0x8C, 0x3C, 0xF8, 0xC6, 0x70, 0x17,
};

} // namespace

class Bmp280CompensatorTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ASSERT_EQ(Bmp280Calibration::parse(kCalibrationBytes, sizeof(kCalibrationBytes), calibration_), ESP_OK);
    }

    Bmp280Calibration calibration_;
};

TEST_F(Bmp280CompensatorTest, DatasheetTemperature)
{
    int32_t t_fine = 0;

    const int32_t temperature = Bmp280Compensator::temperature_centi_c(519888, calibration_, t_fine);

    EXPECT_EQ(t_fine, 128422);
    EXPECT_EQ(temperature, 2508);
}

TEST_F(Bmp280CompensatorTest, DatasheetPressure)
{
    const uint32_t pressure_q24_8 = Bmp280Compensator::pressure_q24_8_pa(415148, calibration_, 128422);

    EXPECT_EQ(pressure_q24_8, 25767233u);
    EXPECT_EQ(Bmp280Compensator::q24_8_to_pa(pressure_q24_8), 100653);
}

TEST_F(Bmp280CompensatorTest, PressureGuardZeroP1)
{
    Bmp280Calibration calibration = calibration_;
    calibration.dig_p1 = 0;

    EXPECT_EQ(Bmp280Compensator::pressure_q24_8_pa(415148, calibration, 128422), 0u);
}

TEST_F(Bmp280CompensatorTest, NegativeTemperatureUsesArithmeticShift)
{
    int32_t t_fine = 0;

    const int32_t temperature = Bmp280Compensator::temperature_centi_c(0, calibration_, t_fine);

    EXPECT_EQ(t_fine, -721301);
    EXPECT_EQ(temperature, -14088);
}
