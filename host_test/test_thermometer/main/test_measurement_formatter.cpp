#include <climits>
#include <cstring>

#include <gtest/gtest.h>

#include "measurement_formatter.hpp"

namespace {

void expect_ok_string(FormatStatus status, const char* actual, const char* expected)
{
    EXPECT_EQ(status, FormatStatus::OK);
    EXPECT_STREQ(actual, expected);
}

} // namespace

TEST(MeasurementFormatterTest, FormatsTemperatureAsDeciC)
{
    char out[16] = {};

    expect_ok_string(MeasurementFormatter::format_temperature_deci_c(out, sizeof(out), 2345), out, "23.5");
    expect_ok_string(MeasurementFormatter::format_temperature_deci_c(out, sizeof(out), 2344), out, "23.4");
    expect_ok_string(MeasurementFormatter::format_temperature_deci_c(out, sizeof(out), 0), out, "0.0");
    expect_ok_string(MeasurementFormatter::format_temperature_deci_c(out, sizeof(out), -56), out, "-0.6");
    expect_ok_string(MeasurementFormatter::format_temperature_deci_c(out, sizeof(out), -105), out, "-1.1");
}

TEST(MeasurementFormatterTest, FormatsTemperatureLimits)
{
    char out[32] = {};

    EXPECT_EQ(MeasurementFormatter::format_temperature_deci_c(out, sizeof(out), INT32_MAX), FormatStatus::OK);
    EXPECT_NE(std::strchr(out, '.'), nullptr);

    EXPECT_EQ(MeasurementFormatter::format_temperature_deci_c(out, sizeof(out), INT32_MIN), FormatStatus::OK);
    EXPECT_EQ(out[0], '-');
    EXPECT_NE(std::strchr(out, '.'), nullptr);
}

TEST(MeasurementFormatterTest, FormatsPressureAsIntegerHpa)
{
    char out[16] = {};

    expect_ok_string(MeasurementFormatter::format_pressure_hpa_int(out, sizeof(out), 101325), out, "1013");
    expect_ok_string(MeasurementFormatter::format_pressure_hpa_int(out, sizeof(out), 101375), out, "1014");
    expect_ok_string(MeasurementFormatter::format_pressure_hpa_int(out, sizeof(out), 100000), out, "1000");
    expect_ok_string(MeasurementFormatter::format_pressure_hpa_int(out, sizeof(out), 0), out, "0");
}

TEST(MeasurementFormatterTest, FormatsInvalidPlaceholders)
{
    char out[16] = {};

    expect_ok_string(MeasurementFormatter::format_invalid_temperature(out, sizeof(out)), out, "--.-");
    expect_ok_string(MeasurementFormatter::format_invalid_pressure(out, sizeof(out)), out, "----");
}

TEST(MeasurementFormatterTest, RejectsNullAndZeroBuffer)
{
    char out[8] = {};

    EXPECT_EQ(
        MeasurementFormatter::format_temperature_deci_c(nullptr, sizeof(out), 123), FormatStatus::INVALID_ARGUMENT);
    EXPECT_EQ(MeasurementFormatter::format_temperature_deci_c(out, 0, 123), FormatStatus::INVALID_ARGUMENT);
    EXPECT_EQ(MeasurementFormatter::format_pressure_hpa_int(nullptr, sizeof(out), 123), FormatStatus::INVALID_ARGUMENT);
    EXPECT_EQ(MeasurementFormatter::format_pressure_hpa_int(out, 0, 123), FormatStatus::INVALID_ARGUMENT);
}

TEST(MeasurementFormatterTest, ReportsBufferTooSmallAndNullTerminatesWhenPossible)
{
    char out[4] = {'X', 'X', 'X', 'X'};

    EXPECT_EQ(MeasurementFormatter::format_temperature_deci_c(out, sizeof(out), 2345), FormatStatus::BUFFER_TOO_SMALL);
    EXPECT_EQ(out[sizeof(out) - 1], '\0');

    char pressure_out[4] = {'X', 'X', 'X', 'X'};
    EXPECT_EQ(
        MeasurementFormatter::format_pressure_hpa_int(pressure_out, sizeof(pressure_out), 101325),
        FormatStatus::BUFFER_TOO_SMALL);
    EXPECT_EQ(pressure_out[sizeof(pressure_out) - 1], '\0');
}
