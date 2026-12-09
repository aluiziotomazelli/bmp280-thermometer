// components/thermometer_app/src/thermometer_app.cpp
#include "thermometer_app.hpp"

namespace thermometer {

ThermometerApp::ThermometerApp(
    bmp280::IBmp280Sensor& sensor,
    history::HistoryAggregator& aggregator,
    SamplingConfig config)
    : sensor_(sensor)
    , aggregator_(aggregator)
    , config_(config)
{
}

void ThermometerApp::run_once(uint64_t now_ms)
{
    if (!sample_due(now_ms)) {
        return;
    }

    attempted_ = true;
    last_attempt_ms_ = now_ms;

    bmp280::Bmp280Sample sample{};
    last_error_ = sensor_.read(sample);
    if (last_error_ != ESP_OK) {
        return;
    }

    last_sample_ = sample;
    has_valid_sample_ = true;
    aggregator_.add(sample.temperature_centi_c, pressure_deci_hpa(sample.pressure_pa), now_ms * 1000ULL);
}

bool ThermometerApp::has_valid_sample() const
{
    return has_valid_sample_;
}

const bmp280::Bmp280Sample& ThermometerApp::last_sample() const
{
    return last_sample_;
}

esp_err_t ThermometerApp::last_error() const
{
    return last_error_;
}

int32_t ThermometerApp::pressure_deci_hpa(int32_t pressure_pa)
{
    if (pressure_pa >= 0) {
        return (pressure_pa + 5) / 10;
    }
    return (pressure_pa - 5) / 10;
}

bool ThermometerApp::sample_due(uint64_t now_ms) const
{
    if (!attempted_) {
        return true;
    }
    if (now_ms < last_attempt_ms_) {
        return true;
    }
    return (now_ms - last_attempt_ms_) >= config_.sample_period_ms;
}

} // namespace thermometer
