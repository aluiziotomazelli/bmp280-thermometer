// components/thermometer_app/include/interfaces/i_history_store.hpp
#pragma once

#include "esp_err.h"

#include "history_types.hpp"

namespace history {

class IHistoryStore
{
public:
    virtual ~IHistoryStore() = default;

    virtual esp_err_t save_bucket(HistoryRing ring, uint16_t slot, const HistoryBucket& bucket) = 0;
    virtual esp_err_t save_all_time(const HistoryExtremes& extremes) = 0;
};

} // namespace history
