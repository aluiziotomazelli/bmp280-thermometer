// components/thermometer_app/include/thermometer_app.hpp
#pragma once

#include <cstdint>

#include "history_aggregator.hpp"
#include "interfaces/i_bmp280_sensor.hpp"
#include "sampling_config.hpp"

namespace thermometer {

class ThermometerApp
{
public:
    ThermometerApp(
        bmp280::IBmp280Sensor& sensor,
        history::HistoryAggregator& aggregator,
        SamplingConfig config = SamplingConfig{});

    void run_once(uint64_t now_ms);

    bool has_valid_sample() const;
    const bmp280::Bmp280Sample& last_sample() const;
    esp_err_t last_error() const;

private:
    static int32_t pressure_deci_hpa(int32_t pressure_pa);
    bool sample_due(uint64_t now_ms) const;

    bmp280::IBmp280Sensor& sensor_;
    history::HistoryAggregator& aggregator_;
    SamplingConfig config_;
    bmp280::Bmp280Sample last_sample_{};
    uint64_t last_attempt_ms_{0};
    esp_err_t last_error_{ESP_ERR_INVALID_STATE};
    bool attempted_{false};
    bool has_valid_sample_{false};
};

} // namespace thermometer
