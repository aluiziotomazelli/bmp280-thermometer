// components/thermometer_app/include/mocks/mock_history_store.hpp
#pragma once

#include <gmock/gmock.h>

#include "interfaces/i_history_store.hpp"

namespace history {

class MockHistoryStore : public IHistoryStore
{
public:
    MOCK_METHOD(esp_err_t, save_bucket, (HistoryRing ring, uint16_t slot, const HistoryBucket& bucket), (override));
    MOCK_METHOD(esp_err_t, save_all_time, (const HistoryExtremes& extremes), (override));
};

} // namespace history
