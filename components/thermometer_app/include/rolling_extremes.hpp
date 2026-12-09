// components/thermometer_app/include/rolling_extremes.hpp
#pragma once

#include <cstdint>

#include "history_types.hpp"

namespace history {

template <uint16_t N> class RollingExtremes
{
public:
    static_assert(N > 0, "RollingExtremes needs at least one slot");

    explicit RollingExtremes(uint32_t bucket_duration_s)
        : bucket_duration_us_(static_cast<uint64_t>(bucket_duration_s) * 1000000ULL)
    {
    }

    bool add(int32_t temperature_centi_c, int32_t pressure_deci_hpa, uint64_t absolute_us, HistoryBucket& finalized)
    {
        const uint32_t index = static_cast<uint32_t>(absolute_us / bucket_duration_us_);

        if (!started_) {
            clear_buckets();
            current_index_ = index;
            head_ = static_cast<uint16_t>(index % N);
            started_ = true;
        }
        else if (index < current_index_) {
            return false;
        }
        else if (index != current_index_) {
            const uint32_t delta = index - current_index_;
            if (delta >= N) {
                clear_buckets();
                current_index_ = index;
                head_ = static_cast<uint16_t>(index % N);
            }
            else {
                bool has_finalized = false;
                if (buckets_[head_].index != kEmptyIndex) {
                    finalized = buckets_[head_];
                    has_finalized = true;
                }

                const uint16_t old_head = head_;
                head_ = static_cast<uint16_t>((head_ + delta) % N);
                for (uint16_t step = 1; step <= delta; ++step) {
                    const uint16_t slot = static_cast<uint16_t>((old_head + step) % N);
                    buckets_[slot] = HistoryBucket{};
                }
                current_index_ = index;

                update_current(temperature_centi_c, pressure_deci_hpa);
                return has_finalized;
            }
        }

        update_current(temperature_centi_c, pressure_deci_hpa);
        return false;
    }

    bool extremes(uint16_t bucket_count, HistoryExtremes& out) const
    {
        out = HistoryExtremes{};
        if (!started_ || bucket_count == 0) {
            return false;
        }

        if (bucket_count > N) {
            bucket_count = N;
        }

        bool any = false;
        for (uint16_t offset = 0; offset < bucket_count; ++offset) {
            const uint16_t slot = static_cast<uint16_t>((head_ + N - offset) % N);
            const HistoryBucket& bucket = buckets_[slot];
            if (bucket.index == kEmptyIndex || bucket.index > current_index_) {
                continue;
            }
            if (current_index_ - bucket.index >= bucket_count) {
                continue;
            }
            merge_extremes(out, bucket, any);
        }

        out.valid = any;
        return any;
    }

    uint32_t latest_index() const { return started_ ? current_index_ : kEmptyIndex; }

    void merge(const HistoryBucket& bucket)
    {
        if (bucket.index == kEmptyIndex) {
            return;
        }

        const uint16_t slot = static_cast<uint16_t>(bucket.index % N);
        HistoryBucket& existing = buckets_[slot];
        if (existing.index == kEmptyIndex || existing.index == bucket.index) {
            merge_bucket(existing, bucket);
        }
        else if (bucket.index > existing.index) {
            existing = bucket;
        }

        if (!started_ || bucket.index > current_index_) {
            current_index_ = bucket.index;
            head_ = static_cast<uint16_t>(current_index_ % N);
        }
        started_ = true;
    }

    void clear()
    {
        clear_buckets();
        current_index_ = 0;
        head_ = 0;
        started_ = false;
    }

    template <typename Fn> void for_each_valid(Fn&& fn) const
    {
        for (const auto& bucket : buckets_) {
            if (bucket.index != kEmptyIndex) {
                fn(bucket);
            }
        }
    }

private:
    static void merge_bucket(HistoryBucket& target, const HistoryBucket& source)
    {
        if (target.index == kEmptyIndex) {
            target = source;
            return;
        }

        if (source.temperature_min_centi_c < target.temperature_min_centi_c) {
            target.temperature_min_centi_c = source.temperature_min_centi_c;
        }
        if (source.temperature_max_centi_c > target.temperature_max_centi_c) {
            target.temperature_max_centi_c = source.temperature_max_centi_c;
        }
        if (source.pressure_min_deci_hpa < target.pressure_min_deci_hpa) {
            target.pressure_min_deci_hpa = source.pressure_min_deci_hpa;
        }
        if (source.pressure_max_deci_hpa > target.pressure_max_deci_hpa) {
            target.pressure_max_deci_hpa = source.pressure_max_deci_hpa;
        }
    }

    static void merge_extremes(HistoryExtremes& out, const HistoryBucket& bucket, bool& any)
    {
        if (!any) {
            out.temperature_min_centi_c = bucket.temperature_min_centi_c;
            out.temperature_max_centi_c = bucket.temperature_max_centi_c;
            out.pressure_min_deci_hpa = bucket.pressure_min_deci_hpa;
            out.pressure_max_deci_hpa = bucket.pressure_max_deci_hpa;
            any = true;
            return;
        }

        if (bucket.temperature_min_centi_c < out.temperature_min_centi_c) {
            out.temperature_min_centi_c = bucket.temperature_min_centi_c;
        }
        if (bucket.temperature_max_centi_c > out.temperature_max_centi_c) {
            out.temperature_max_centi_c = bucket.temperature_max_centi_c;
        }
        if (bucket.pressure_min_deci_hpa < out.pressure_min_deci_hpa) {
            out.pressure_min_deci_hpa = bucket.pressure_min_deci_hpa;
        }
        if (bucket.pressure_max_deci_hpa > out.pressure_max_deci_hpa) {
            out.pressure_max_deci_hpa = bucket.pressure_max_deci_hpa;
        }
    }

    void clear_buckets()
    {
        for (auto& bucket : buckets_) {
            bucket = HistoryBucket{};
        }
    }

    void update_current(int32_t temperature_centi_c, int32_t pressure_deci_hpa)
    {
        const int16_t temperature = clamp_temperature_centi_c(temperature_centi_c);
        const uint16_t pressure = clamp_pressure_deci_hpa(pressure_deci_hpa);
        HistoryBucket& bucket = buckets_[head_];

        if (bucket.index == kEmptyIndex) {
            bucket.index = current_index_;
            bucket.temperature_min_centi_c = temperature;
            bucket.temperature_max_centi_c = temperature;
            bucket.pressure_min_deci_hpa = pressure;
            bucket.pressure_max_deci_hpa = pressure;
            return;
        }

        if (temperature < bucket.temperature_min_centi_c) {
            bucket.temperature_min_centi_c = temperature;
        }
        if (temperature > bucket.temperature_max_centi_c) {
            bucket.temperature_max_centi_c = temperature;
        }
        if (pressure < bucket.pressure_min_deci_hpa) {
            bucket.pressure_min_deci_hpa = pressure;
        }
        if (pressure > bucket.pressure_max_deci_hpa) {
            bucket.pressure_max_deci_hpa = pressure;
        }
    }

    HistoryBucket buckets_[N]{};
    uint64_t bucket_duration_us_{0};
    uint32_t current_index_{0};
    uint16_t head_{0};
    bool started_{false};
};

} // namespace history
