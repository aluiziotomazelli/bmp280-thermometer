// components/thermometer_app/include/history_types.hpp
#pragma once

#include <cstdint>

namespace history {

constexpr uint32_t kEmptyIndex = 0xFFFFFFFFu;

constexpr uint16_t kMinuteBucketCount = 1440;
constexpr uint16_t kWeekHourBucketCount = 168;
constexpr uint16_t kHourBucketCount = 720;
constexpr uint16_t kDayBucketCount = 365;

constexpr uint32_t kMinuteDurationS = 60;
constexpr uint32_t kHourDurationS = 3600;
constexpr uint32_t kDayDurationS = 86400;

struct HistoryBucket
{
    int16_t temperature_min_centi_c{0};
    int16_t temperature_max_centi_c{0};
    uint16_t pressure_min_deci_hpa{0};
    uint16_t pressure_max_deci_hpa{0};
    uint32_t index{kEmptyIndex};
};

static_assert(sizeof(HistoryBucket) == 12, "HistoryBucket must stay 12 bytes");

enum class HistoryPeriod : uint8_t
{
    LAST_24_H,
    LAST_7_D,
    LAST_30_D,
    LAST_365_D,
};

enum class HistoryRing : uint8_t
{
    MINUTES,
    HOURS,
    DAYS,
};

struct HistoryExtremes
{
    bool valid{false};
    int16_t temperature_min_centi_c{0};
    int16_t temperature_max_centi_c{0};
    uint16_t pressure_min_deci_hpa{0};
    uint16_t pressure_max_deci_hpa{0};
};

inline int16_t clamp_temperature_centi_c(int32_t value)
{
    if (value < INT16_MIN) {
        return INT16_MIN;
    }
    if (value > INT16_MAX) {
        return INT16_MAX;
    }
    return static_cast<int16_t>(value);
}

inline uint16_t clamp_pressure_deci_hpa(int32_t value)
{
    if (value < 0) {
        return 0;
    }
    if (value > UINT16_MAX) {
        return UINT16_MAX;
    }
    return static_cast<uint16_t>(value);
}

} // namespace history
