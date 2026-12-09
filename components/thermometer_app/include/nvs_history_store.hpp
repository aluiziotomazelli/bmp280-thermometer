// components/thermometer_app/include/nvs_history_store.hpp
#pragma once

#include "interfaces/i_hal_nvs.hpp"
#include "interfaces/i_history_store.hpp"

namespace history {

class HistoryAggregator;

class NvsHistoryStore final : public IHistoryStore
{
public:
    explicit NvsHistoryStore(idf_hals::IHalNvs& nvs);

    esp_err_t load(HistoryAggregator& aggregator);

    esp_err_t save_bucket(HistoryRing ring, uint16_t slot, const HistoryBucket& bucket) override;
    esp_err_t save_all_time(const HistoryExtremes& extremes) override;

private:
    struct LoadContext;

    static void visit_entry(void* ctx, const char* key, const void* data, size_t length);
    esp_err_t reset_schema();

    idf_hals::IHalNvs& nvs_;
};

} // namespace history
