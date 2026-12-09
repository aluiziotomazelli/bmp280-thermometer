// components/thermometer_app/src/history_aggregator.cpp
#include "history_aggregator.hpp"

namespace history {

namespace {

constexpr uint64_t kUsPerSecond = 1000000ULL;

} // namespace

HistoryAggregator::HistoryAggregator(IHistoryStore* store)
    : store_(store)
{
}

void HistoryAggregator::add(int32_t temperature_centi_c, int32_t pressure_deci_hpa, uint64_t now_us)
{
    const uint64_t absolute_us = time_base_us_ + now_us;
    HistoryBucket finalized{};

    if (minutes_.add(temperature_centi_c, pressure_deci_hpa, absolute_us, finalized)) {
        persist_bucket(HistoryRing::MINUTES, finalized, kMinuteBucketCount);
    }
    if (hours_.add(temperature_centi_c, pressure_deci_hpa, absolute_us, finalized)) {
        persist_bucket(HistoryRing::HOURS, finalized, kHourBucketCount);
    }
    if (days_.add(temperature_centi_c, pressure_deci_hpa, absolute_us, finalized)) {
        persist_bucket(HistoryRing::DAYS, finalized, kDayBucketCount);
    }

    update_all_time(temperature_centi_c, pressure_deci_hpa);
}

bool HistoryAggregator::extremes(HistoryPeriod period, HistoryExtremes& out) const
{
    switch (period) {
    case HistoryPeriod::LAST_24_H:
        return minutes_.extremes(kMinuteBucketCount, out);
    case HistoryPeriod::LAST_7_D:
        return hours_.extremes(kWeekHourBucketCount, out);
    case HistoryPeriod::LAST_30_D:
        return hours_.extremes(kHourBucketCount, out);
    case HistoryPeriod::LAST_365_D:
        return days_.extremes(kDayBucketCount, out);
    }

    out = HistoryExtremes{};
    return false;
}

void HistoryAggregator::restore(HistoryRing ring, const HistoryBucket& bucket)
{
    switch (ring) {
    case HistoryRing::MINUTES:
        minutes_.merge(bucket);
        break;
    case HistoryRing::HOURS:
        hours_.merge(bucket);
        break;
    case HistoryRing::DAYS:
        days_.merge(bucket);
        break;
    }
}

void HistoryAggregator::restore_all_time(const HistoryExtremes& extremes)
{
    all_time_ = extremes;
}

void HistoryAggregator::resume_after_restore()
{
    const uint32_t minute_index = minutes_.latest_index();
    if (minute_index != kEmptyIndex) {
        time_base_us_ = (static_cast<uint64_t>(minute_index) + 1) * kMinuteDurationS * kUsPerSecond;
        return;
    }

    const uint32_t hour_index = hours_.latest_index();
    if (hour_index != kEmptyIndex) {
        time_base_us_ = (static_cast<uint64_t>(hour_index) + 1) * kHourDurationS * kUsPerSecond;
        return;
    }

    const uint32_t day_index = days_.latest_index();
    if (day_index != kEmptyIndex) {
        time_base_us_ = (static_cast<uint64_t>(day_index) + 1) * kDayDurationS * kUsPerSecond;
        return;
    }

    time_base_us_ = 0;
}

void HistoryAggregator::rebuild_coarse_rings()
{
    minutes_.for_each_valid([this](const HistoryBucket& minute) {
        HistoryBucket hour = minute;
        hour.index = minute.index / 60u;
        hours_.merge(hour);
    });

    hours_.for_each_valid([this](const HistoryBucket& hour) {
        HistoryBucket day = hour;
        day.index = hour.index / 24u;
        days_.merge(day);
    });
}

bool HistoryAggregator::merge_all_time_from_rings()
{
    bool changed = false;
    HistoryExtremes ring_extremes;

    if (minutes_.extremes(kMinuteBucketCount, ring_extremes)) {
        changed = merge_all_time(ring_extremes) || changed;
    }
    if (hours_.extremes(kHourBucketCount, ring_extremes)) {
        changed = merge_all_time(ring_extremes) || changed;
    }
    if (days_.extremes(kDayBucketCount, ring_extremes)) {
        changed = merge_all_time(ring_extremes) || changed;
    }

    return changed;
}

void HistoryAggregator::clear()
{
    minutes_.clear();
    hours_.clear();
    days_.clear();
    all_time_ = HistoryExtremes{};
    time_base_us_ = 0;
}

const HistoryExtremes& HistoryAggregator::all_time() const
{
    return all_time_;
}

void HistoryAggregator::persist_bucket(HistoryRing ring, const HistoryBucket& bucket, uint16_t capacity)
{
    if (store_ == nullptr) {
        return;
    }

    const uint16_t slot = static_cast<uint16_t>(bucket.index % capacity);
    (void)store_->save_bucket(ring, slot, bucket);
}

void HistoryAggregator::update_all_time(int32_t temperature_centi_c, int32_t pressure_deci_hpa)
{
    const int16_t temperature = clamp_temperature_centi_c(temperature_centi_c);
    const uint16_t pressure = clamp_pressure_deci_hpa(pressure_deci_hpa);
    bool changed = false;

    if (!all_time_.valid) {
        all_time_.valid = true;
        all_time_.temperature_min_centi_c = temperature;
        all_time_.temperature_max_centi_c = temperature;
        all_time_.pressure_min_deci_hpa = pressure;
        all_time_.pressure_max_deci_hpa = pressure;
        changed = true;
    }
    else {
        if (temperature < all_time_.temperature_min_centi_c) {
            all_time_.temperature_min_centi_c = temperature;
            changed = true;
        }
        if (temperature > all_time_.temperature_max_centi_c) {
            all_time_.temperature_max_centi_c = temperature;
            changed = true;
        }
        if (pressure < all_time_.pressure_min_deci_hpa) {
            all_time_.pressure_min_deci_hpa = pressure;
            changed = true;
        }
        if (pressure > all_time_.pressure_max_deci_hpa) {
            all_time_.pressure_max_deci_hpa = pressure;
            changed = true;
        }
    }

    if (changed && store_ != nullptr) {
        (void)store_->save_all_time(all_time_);
    }
}

bool HistoryAggregator::merge_all_time(const HistoryExtremes& extremes)
{
    if (!extremes.valid) {
        return false;
    }

    if (!all_time_.valid) {
        all_time_ = extremes;
        return true;
    }

    bool changed = false;
    if (extremes.temperature_min_centi_c < all_time_.temperature_min_centi_c) {
        all_time_.temperature_min_centi_c = extremes.temperature_min_centi_c;
        changed = true;
    }
    if (extremes.temperature_max_centi_c > all_time_.temperature_max_centi_c) {
        all_time_.temperature_max_centi_c = extremes.temperature_max_centi_c;
        changed = true;
    }
    if (extremes.pressure_min_deci_hpa < all_time_.pressure_min_deci_hpa) {
        all_time_.pressure_min_deci_hpa = extremes.pressure_min_deci_hpa;
        changed = true;
    }
    if (extremes.pressure_max_deci_hpa > all_time_.pressure_max_deci_hpa) {
        all_time_.pressure_max_deci_hpa = extremes.pressure_max_deci_hpa;
        changed = true;
    }

    return changed;
}

} // namespace history
