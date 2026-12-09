// components/thermometer_app/include/sampling_config.hpp
#pragma once

#include <cstdint>

namespace thermometer {

struct SamplingConfig
{
    uint32_t sample_period_ms{5000};
};

} // namespace thermometer
