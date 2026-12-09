// components/thermometer_app/include/history_aggregator.hpp
#pragma once

#include <cstdint>

#include "history_types.hpp"
#include "interfaces/i_history_store.hpp"
#include "rolling_extremes.hpp"

namespace history {

class HistoryAggregator
{
public:
    explicit HistoryAggregator(IHistoryStore* store = nullptr);

    void add(int32_t temperature_centi_c, int32_t pressure_deci_hpa, uint64_t now_us);
    bool extremes(HistoryPeriod period, HistoryExtremes& out) const;

    void restore(HistoryRing ring, const HistoryBucket& bucket);
    void restore_all_time(const HistoryExtremes& extremes);
    void resume_after_restore();
    void rebuild_coarse_rings();
    bool merge_all_time_from_rings();
    void clear();

    const HistoryExtremes& all_time() const;

private:
    void persist_bucket(HistoryRing ring, const HistoryBucket& bucket, uint16_t capacity);
    void update_all_time(int32_t temperature_centi_c, int32_t pressure_deci_hpa);
    bool merge_all_time(const HistoryExtremes& extremes);

    RollingExtremes<kMinuteBucketCount> minutes_{kMinuteDurationS};
    RollingExtremes<kHourBucketCount> hours_{kHourDurationS};
    RollingExtremes<kDayBucketCount> days_{kDayDurationS};
    IHistoryStore* store_{nullptr};
    HistoryExtremes all_time_{};
    uint64_t time_base_us_{0};
};

} // namespace history
