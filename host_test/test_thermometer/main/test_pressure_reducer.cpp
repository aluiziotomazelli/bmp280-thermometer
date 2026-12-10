#include <cstdint>

#include "gtest/gtest.h"

#include "pressure_reducer.hpp"

namespace {

constexpr int32_t kStationPressurePa = 101325;
constexpr int32_t kTemperature15CentiC = 1500;
constexpr int32_t kAltitude0M = 0;

} // namespace

TEST(PressureReducerTest, ZeroAltitudeReturnsStationPressure)
{
    thermometer::PressureReducer reducer(0);

    int32_t sea_level_pa = 0;
    const esp_err_t err = reducer.to_sea_level_pa(kStationPressurePa, kTemperature15CentiC, sea_level_pa);

    EXPECT_EQ(err, ESP_OK);
    EXPECT_EQ(sea_level_pa, kStationPressurePa);
}

TEST(PressureReducerTest, KnownReferenceAtSeaLevel)
{
    thermometer::PressureReducer reducer(kAltitude0M);

    int32_t sea_level_pa = -1;
    EXPECT_EQ(reducer.to_sea_level_pa(97725, 2500, sea_level_pa), ESP_OK);
    EXPECT_EQ(sea_level_pa, 97725);
}

TEST(PressureReducerTest, PositiveAltitudeKnownReference)
{
    thermometer::PressureReducer reducer(500);

    int32_t sea_level_pa = 0;
    const esp_err_t err = reducer.to_sea_level_pa(95461, kTemperature15CentiC, sea_level_pa);

    EXPECT_EQ(err, ESP_OK);
    EXPECT_NEAR(sea_level_pa, 101257, 2);
}

TEST(PressureReducerTest, NegativeAltitudeKnownReference)
{
    thermometer::PressureReducer reducer(-100);

    int32_t sea_level_pa = 0;
    const esp_err_t err = reducer.to_sea_level_pa(kStationPressurePa, kTemperature15CentiC, sea_level_pa);

    EXPECT_EQ(err, ESP_OK);
    EXPECT_NEAR(sea_level_pa, 100129, 2);
}

TEST(PressureReducerTest, SetAltitudeUpdatesConfiguration)
{
    thermometer::PressureReducer reducer(0);

    EXPECT_EQ(reducer.altitude_m(), 0);
    EXPECT_EQ(reducer.set_altitude_m(650), ESP_OK);
    EXPECT_EQ(reducer.altitude_m(), 650);
    EXPECT_TRUE(reducer.altitude_is_valid());

    int32_t sea_level_pa = 0;
    EXPECT_EQ(reducer.to_sea_level_pa(94000, 2000, sea_level_pa), ESP_OK);
    EXPECT_GT(sea_level_pa, 94000);
}

TEST(PressureReducerTest, SetAltitudeRejectsOutOfRangeAndKeepsPrevious)
{
    thermometer::PressureReducer reducer(120);

    EXPECT_EQ(reducer.set_altitude_m(9001), ESP_ERR_INVALID_ARG);
    EXPECT_EQ(reducer.altitude_m(), 120);
    EXPECT_TRUE(reducer.altitude_is_valid());

    EXPECT_EQ(reducer.set_altitude_m(-501), ESP_ERR_INVALID_ARG);
    EXPECT_EQ(reducer.altitude_m(), 120);
}

TEST(PressureReducerTest, RejectsStationPressureOutOfRange)
{
    thermometer::PressureReducer reducer(100);

    int32_t sea_level_pa = 777;
    EXPECT_EQ(reducer.to_sea_level_pa(29999, kTemperature15CentiC, sea_level_pa), ESP_ERR_INVALID_ARG);
    EXPECT_EQ(sea_level_pa, 777);

    sea_level_pa = 777;
    EXPECT_EQ(reducer.to_sea_level_pa(110001, kTemperature15CentiC, sea_level_pa), ESP_ERR_INVALID_ARG);
    EXPECT_EQ(sea_level_pa, 777);
}

TEST(PressureReducerTest, RejectsTemperatureOutOfRange)
{
    thermometer::PressureReducer reducer(100);

    int32_t sea_level_pa = 555;
    EXPECT_EQ(reducer.to_sea_level_pa(kStationPressurePa, -4001, sea_level_pa), ESP_ERR_INVALID_ARG);
    EXPECT_EQ(sea_level_pa, 555);

    sea_level_pa = 555;
    EXPECT_EQ(reducer.to_sea_level_pa(kStationPressurePa, 8501, sea_level_pa), ESP_ERR_INVALID_ARG);
    EXPECT_EQ(sea_level_pa, 555);
}

TEST(PressureReducerTest, RejectsInvalidAltitudeAtConstruction)
{
    thermometer::PressureReducer reducer(9001);

    EXPECT_FALSE(reducer.altitude_is_valid());
    EXPECT_EQ(reducer.altitude_m(), 0);

    int32_t sea_level_pa = 333;
    EXPECT_EQ(reducer.to_sea_level_pa(kStationPressurePa, kTemperature15CentiC, sea_level_pa), ESP_ERR_INVALID_ARG);
    EXPECT_EQ(sea_level_pa, 333);
}

TEST(PressureReducerTest, RejectsImplausibleResult)
{
    thermometer::PressureReducer reducer(9000);

    int32_t sea_level_pa = 444;
    EXPECT_EQ(reducer.to_sea_level_pa(kStationPressurePa, kTemperature15CentiC, sea_level_pa), ESP_ERR_INVALID_ARG);
    EXPECT_EQ(sea_level_pa, 444);
}

TEST(PressureReducerTest, AcceptsAltitudeBoundaries)
{
    thermometer::PressureReducer low(-500);
    thermometer::PressureReducer high(9000);

    int32_t sea_level_pa = 0;
    EXPECT_EQ(low.to_sea_level_pa(kStationPressurePa, kTemperature15CentiC, sea_level_pa), ESP_OK);
    EXPECT_NEAR(sea_level_pa, 95461, 2);

    sea_level_pa = 0;
    EXPECT_EQ(high.to_sea_level_pa(32000, -2000, sea_level_pa), ESP_OK);
    EXPECT_GT(sea_level_pa, 32000);
    EXPECT_LE(sea_level_pa, 120000);
}
