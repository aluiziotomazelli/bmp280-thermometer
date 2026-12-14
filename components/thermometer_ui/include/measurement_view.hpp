// components/thermometer_ui/include/measurement_view.hpp
#pragma once

#include <cstdint>

struct MeasurementView
{
    bool temperature_valid{false};
    int32_t temperature_centi_c{0}; // centi-degrees Celsius (e.g. 2345 = 23.45 C)
    bool pressure_valid{false};
    int32_t sea_level_pressure_pa{0}; // pressure to display, in Pa (sea-level reduced)
};
