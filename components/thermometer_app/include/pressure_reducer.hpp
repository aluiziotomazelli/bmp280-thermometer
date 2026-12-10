// components/thermometer_app/include/pressure_reducer.hpp
#pragma once

#include <cstdint>

#include "esp_err.h"

namespace thermometer {

class PressureReducer
{
public:
    explicit PressureReducer(int32_t altitude_m = 0);

    esp_err_t set_altitude_m(int32_t altitude_m);
    int32_t altitude_m() const;
    bool altitude_is_valid() const;

    esp_err_t
    to_sea_level_pa(int32_t station_pressure_pa, int32_t temperature_centi_c, int32_t& out_sea_level_pa) const;

private:
    static bool is_valid_altitude(int32_t altitude_m);

    int32_t altitude_m_{0};
    bool altitude_is_valid_{true};
};

} // namespace thermometer
