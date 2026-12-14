// components/thermometer_ui/src/measurement_formatter.cpp
#include "measurement_formatter.hpp"

#include <cstdio>

namespace {

uint32_t abs_u32_from_i32(int32_t value)
{
    if (value >= 0) {
        return static_cast<uint32_t>(value);
    }
    // Avoid negating INT32_MIN in signed arithmetic.
    const uint32_t magnitude = static_cast<uint32_t>(-(value + 1));
    return magnitude + 1U;
}

FormatStatus write_text(char* out, size_t out_size, const char* text)
{
    if (out == nullptr || out_size == 0) {
        return FormatStatus::INVALID_ARGUMENT;
    }

    int written = std::snprintf(out, out_size, "%s", text);
    if (written < 0) {
        out[0] = '\0';
        return FormatStatus::INVALID_ARGUMENT;
    }
    if (static_cast<size_t>(written) >= out_size) {
        out[out_size - 1] = '\0';
        return FormatStatus::BUFFER_TOO_SMALL;
    }
    return FormatStatus::OK;
}

FormatStatus format_signed_decimal(char* out, size_t out_size, bool negative, uint32_t magnitude)
{
    if (out == nullptr || out_size == 0) {
        return FormatStatus::INVALID_ARGUMENT;
    }

    int written = 0;
    if (negative) {
        written = std::snprintf(out, out_size, "-%lu", static_cast<unsigned long>(magnitude));
    }
    else {
        written = std::snprintf(out, out_size, "%lu", static_cast<unsigned long>(magnitude));
    }

    if (written < 0) {
        out[0] = '\0';
        return FormatStatus::INVALID_ARGUMENT;
    }
    if (static_cast<size_t>(written) >= out_size) {
        out[out_size - 1] = '\0';
        return FormatStatus::BUFFER_TOO_SMALL;
    }
    return FormatStatus::OK;
}

FormatStatus format_signed_fixed1(char* out, size_t out_size, bool negative, uint32_t abs_deci)
{
    if (out == nullptr || out_size == 0) {
        return FormatStatus::INVALID_ARGUMENT;
    }

    const uint32_t integer_part = abs_deci / 10U;
    const uint32_t frac_part = abs_deci % 10U;
    int written = 0;
    if (negative) {
        written = std::snprintf(
            out, out_size, "-%lu.%lu", static_cast<unsigned long>(integer_part), static_cast<unsigned long>(frac_part));
    }
    else {
        written = std::snprintf(
            out, out_size, "%lu.%lu", static_cast<unsigned long>(integer_part), static_cast<unsigned long>(frac_part));
    }

    if (written < 0) {
        out[0] = '\0';
        return FormatStatus::INVALID_ARGUMENT;
    }
    if (static_cast<size_t>(written) >= out_size) {
        out[out_size - 1] = '\0';
        return FormatStatus::BUFFER_TOO_SMALL;
    }
    return FormatStatus::OK;
}

} // namespace

FormatStatus MeasurementFormatter::format_temperature_deci_c(char* out, size_t out_size, int32_t centi_c)
{
    const bool negative = centi_c < 0;
    const uint32_t abs_centi = abs_u32_from_i32(centi_c);
    const uint32_t abs_deci = (abs_centi + 5U) / 10U; // half away from zero
    return format_signed_fixed1(out, out_size, negative && (abs_deci != 0U), abs_deci);
}

FormatStatus MeasurementFormatter::format_pressure_hpa_int(char* out, size_t out_size, int32_t pressure_pa)
{
    const bool negative = pressure_pa < 0;
    const uint32_t abs_pa = abs_u32_from_i32(pressure_pa);
    const uint32_t abs_hpa = (abs_pa + 50U) / 100U; // half away from zero
    return format_signed_decimal(out, out_size, negative && (abs_hpa != 0U), abs_hpa);
}

FormatStatus MeasurementFormatter::format_invalid_temperature(char* out, size_t out_size)
{
    return write_text(out, out_size, "--.-");
}

FormatStatus MeasurementFormatter::format_invalid_pressure(char* out, size_t out_size)
{
    return write_text(out, out_size, "----");
}
