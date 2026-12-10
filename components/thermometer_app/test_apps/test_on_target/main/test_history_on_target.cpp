#include <cstdint>
#include <memory>

#include "esp_err.h"
#include "unity.h"

#include "hal_nvs.hpp"
#include "history_aggregator.hpp"
#include "nvs_history_store.hpp"

namespace {

constexpr uint64_t kUsPerSecond = 1000000ULL;
constexpr uint64_t kMinuteUs = 60ULL * kUsPerSecond;

void clear_history(idf_hals::HalNvs& nvs)
{
    TEST_ASSERT_EQUAL(ESP_OK, nvs.init_partition("hist"));
    TEST_ASSERT_EQUAL(ESP_OK, nvs.erase_namespace("hist"));
}

void seed_three_finalized_minutes(history::HistoryAggregator& aggregator)
{
    aggregator.add(2300, 10100, 0ULL);
    aggregator.add(2550, 10080, 1ULL * kMinuteUs);
    aggregator.add(2100, 10130, 2ULL * kMinuteUs);
    aggregator.add(2200, 10110, 3ULL * kMinuteUs);
}

void assert_seed_extremes(const history::HistoryAggregator& aggregator)
{
    history::HistoryExtremes extremes{};
    TEST_ASSERT_TRUE(aggregator.extremes(history::HistoryPeriod::LAST_24_H, extremes));
    TEST_ASSERT_EQUAL_INT16(2100, extremes.temperature_min_centi_c);
    TEST_ASSERT_EQUAL_INT16(2550, extremes.temperature_max_centi_c);
    TEST_ASSERT_EQUAL_UINT16(10080, extremes.pressure_min_deci_hpa);
    TEST_ASSERT_EQUAL_UINT16(10130, extremes.pressure_max_deci_hpa);

    const history::HistoryExtremes& all_time = aggregator.all_time();
    TEST_ASSERT_TRUE(all_time.valid);
    TEST_ASSERT_EQUAL_INT16(2100, all_time.temperature_min_centi_c);
    TEST_ASSERT_EQUAL_INT16(2550, all_time.temperature_max_centi_c);
    TEST_ASSERT_EQUAL_UINT16(10080, all_time.pressure_min_deci_hpa);
    TEST_ASSERT_EQUAL_UINT16(10130, all_time.pressure_max_deci_hpa);
}

} // namespace

TEST_CASE("History NVS round-trip in same boot", "[history][nvs]")
{
    idf_hals::HalNvs nvs;
    clear_history(nvs);

    history::NvsHistoryStore store(nvs);
    auto aggregator = std::make_unique<history::HistoryAggregator>(&store);
    TEST_ASSERT_EQUAL(ESP_OK, store.load(*aggregator));

    seed_three_finalized_minutes(*aggregator);
    assert_seed_extremes(*aggregator);

    history::NvsHistoryStore restored_store(nvs);
    auto restored = std::make_unique<history::HistoryAggregator>(&restored_store);
    TEST_ASSERT_EQUAL(ESP_OK, restored_store.load(*restored));

    assert_seed_extremes(*restored);
}

TEST_CASE("History NVS seed for reboot or power-cycle", "[history][seed]")
{
    idf_hals::HalNvs nvs;
    clear_history(nvs);

    history::NvsHistoryStore store(nvs);
    auto aggregator = std::make_unique<history::HistoryAggregator>(&store);
    TEST_ASSERT_EQUAL(ESP_OK, store.load(*aggregator));

    seed_three_finalized_minutes(*aggregator);
    assert_seed_extremes(*aggregator);
}

TEST_CASE("History NVS restore after reboot or power-cycle", "[history][restore]")
{
    idf_hals::HalNvs nvs;
    history::NvsHistoryStore store(nvs);
    auto restored = std::make_unique<history::HistoryAggregator>(&store);

    TEST_ASSERT_EQUAL(ESP_OK, store.load(*restored));
    assert_seed_extremes(*restored);

    // First sample after restore must continue from the next bucket (no gap counted).
    restored->add(2000, 10120, 0ULL);

    history::HistoryExtremes extremes{};
    TEST_ASSERT_TRUE(restored->extremes(history::HistoryPeriod::LAST_24_H, extremes));
    TEST_ASSERT_EQUAL_INT16(2000, extremes.temperature_min_centi_c);
    TEST_ASSERT_EQUAL_INT16(2550, extremes.temperature_max_centi_c);
    TEST_ASSERT_EQUAL_UINT16(10080, extremes.pressure_min_deci_hpa);
    TEST_ASSERT_EQUAL_UINT16(10130, extremes.pressure_max_deci_hpa);
}
