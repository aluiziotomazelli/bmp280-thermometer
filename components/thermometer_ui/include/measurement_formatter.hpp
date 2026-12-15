// components/thermometer_ui/include/measurement_formatter.hpp
#pragma once

#include <cstddef>
#include <cstdint>

enum class FormatStatus : uint8_t
{
    OK = 0,
    INVALID_ARGUMENT,
    BUFFER_TOO_SMALL,
};

class MeasurementFormatter
{
public:
    // Formats centi-degC as deci-degC with 1 decimal: "23.4", "-0.6".
    // Numeric-only output (no unit suffix) for compatibility with font14x22_num.
    // Rounding: half away from zero from centi-C to deci-C.
    static FormatStatus format_temperature_deci_c(char* out, size_t out_size, int32_t centi_c);

    // Formats pressure in Pa as integer hPa: "1013".
    // Numeric-only output (no unit suffix). Conversion is integer-only with rounding
    // half away from zero: hpa = round(pa / 100).
    static FormatStatus format_pressure_hpa_int(char* out, size_t out_size, int32_t pressure_pa);

    // Formats unavailable measurement placeholders (numeric-only).
    static FormatStatus format_invalid_temperature(char* out, size_t out_size); // "--.-"
    static FormatStatus format_invalid_pressure(char* out, size_t out_size);    // "----"
};
