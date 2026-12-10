// components/thermometer_app/src/pressure_reducer.cpp
#include "pressure_reducer.hpp"

#include <cmath>

namespace thermometer {

namespace {

constexpr int32_t kMinStationPressurePa = 30000;
constexpr int32_t kMaxStationPressurePa = 110000;
constexpr int32_t kMinTemperatureCentiC = -4000;
constexpr int32_t kMaxTemperatureCentiC = 8500;
constexpr int32_t kMinAltitudeM = -500;
constexpr int32_t kMaxAltitudeM = 9000;
constexpr int32_t kMinSeaLevelPressurePa = 30000;
constexpr int32_t kMaxSeaLevelPressurePa = 120000;

constexpr float kKelvinOffset = 273.15F;
constexpr float kLapseRateKPerM = 0.0065F;
constexpr float kIsaExponent = 5.25578F;

bool is_valid_station_pressure(int32_t station_pressure_pa)
{
    return station_pressure_pa >= kMinStationPressurePa && station_pressure_pa <= kMaxStationPressurePa;
}

bool is_valid_temperature(int32_t temperature_centi_c)
{
    return temperature_centi_c >= kMinTemperatureCentiC && temperature_centi_c <= kMaxTemperatureCentiC;
}

bool is_valid_result(int32_t sea_level_pa)
{
    return sea_level_pa >= kMinSeaLevelPressurePa && sea_level_pa <= kMaxSeaLevelPressurePa;
}

int32_t round_pa(float value)
{
    return static_cast<int32_t>(std::lroundf(value));
}

} // namespace

PressureReducer::PressureReducer(int32_t altitude_m)
    : altitude_m_(is_valid_altitude(altitude_m) ? altitude_m : 0)
    , altitude_is_valid_(is_valid_altitude(altitude_m))
{
}

esp_err_t PressureReducer::set_altitude_m(int32_t altitude_m)
{
    if (!is_valid_altitude(altitude_m)) {
        return ESP_ERR_INVALID_ARG;
    }

    altitude_m_ = altitude_m;
    altitude_is_valid_ = true;
    return ESP_OK;
}

int32_t PressureReducer::altitude_m() const
{
    return altitude_m_;
}

bool PressureReducer::altitude_is_valid() const
{
    return altitude_is_valid_ && is_valid_altitude(altitude_m_);
}

esp_err_t PressureReducer::to_sea_level_pa(
    int32_t station_pressure_pa,
    int32_t temperature_centi_c,
    int32_t& out_sea_level_pa) const
{
    if (!altitude_is_valid() || !is_valid_station_pressure(station_pressure_pa) ||
        !is_valid_temperature(temperature_centi_c)) {
        return ESP_ERR_INVALID_ARG;
    }

    const float temperature_k = (static_cast<float>(temperature_centi_c) / 100.0F) + kKelvinOffset;
    if (temperature_k <= 0.0F) {
        return ESP_ERR_INVALID_ARG;
    }

    const float ratio = (temperature_k + (kLapseRateKPerM * static_cast<float>(altitude_m_))) / temperature_k;
    if (!std::isfinite(ratio) || ratio <= 0.0F) {
        return ESP_ERR_INVALID_ARG;
    }

    const float sea_level_pa = static_cast<float>(station_pressure_pa) * std::pow(ratio, kIsaExponent);
    if (!std::isfinite(sea_level_pa)) {
        return ESP_ERR_INVALID_ARG;
    }

    const int32_t rounded_pa = round_pa(sea_level_pa);
    if (!is_valid_result(rounded_pa)) {
        return ESP_ERR_INVALID_ARG;
    }

    out_sea_level_pa = rounded_pa;
    return ESP_OK;
}

bool PressureReducer::is_valid_altitude(int32_t altitude_m)
{
    return altitude_m >= kMinAltitudeM && altitude_m <= kMaxAltitudeM;
}

} // namespace thermometer
