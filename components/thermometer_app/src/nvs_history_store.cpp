// components/thermometer_app/src/nvs_history_store.cpp
#include <cstdio>
#include <cstring>

#include "history_aggregator.hpp"
#include "nvs_history_store.hpp"

namespace history {

namespace {

constexpr const char* kPartition = "hist";
constexpr const char* kNamespace = "hist";
constexpr const char* kMetaKey = "meta";
constexpr const char* kAllTimeKey = "at";
constexpr uint16_t kSchemaVersion = 1;

bool ring_for_key(const char* key, HistoryRing& ring)
{
    if (key == nullptr || key[0] == '\0' || key[1] == '\0') {
        return false;
    }

    switch (key[0]) {
    case 'm':
        ring = HistoryRing::MINUTES;
        return true;
    case 'h':
        ring = HistoryRing::HOURS;
        return true;
    case 'd':
        ring = HistoryRing::DAYS;
        return true;
    default:
        return false;
    }
}

} // namespace

struct NvsHistoryStore::LoadContext
{
    HistoryAggregator* aggregator;
};

NvsHistoryStore::NvsHistoryStore(idf_hals::IHalNvs& nvs)
    : nvs_(nvs)
{
}

esp_err_t NvsHistoryStore::load(HistoryAggregator& aggregator)
{
    esp_err_t err = nvs_.init_partition(kPartition);
    if (err != ESP_OK) {
        return err;
    }

    uint16_t version = 0;
    size_t version_length = sizeof(version);
    err = nvs_.read_blob(kNamespace, kMetaKey, &version, version_length);
    if (err == idf_hals::kNvsNotFound || err == idf_hals::kNvsInvalidLength) {
        return reset_schema();
    }
    if (err != ESP_OK) {
        return err;
    }
    if (version_length != sizeof(version) || version != kSchemaVersion) {
        return reset_schema();
    }

    LoadContext context{&aggregator};
    err = nvs_.for_each(kNamespace, &NvsHistoryStore::visit_entry, &context);
    if (err != ESP_OK) {
        return err;
    }

    HistoryExtremes all_time{};
    size_t all_time_length = sizeof(all_time);
    err = nvs_.read_blob(kNamespace, kAllTimeKey, &all_time, all_time_length);
    if (err == ESP_OK && all_time_length == sizeof(all_time)) {
        aggregator.restore_all_time(all_time);
    }
    else if (err != idf_hals::kNvsNotFound && err != idf_hals::kNvsInvalidLength) {
        return err;
    }

    aggregator.resume_after_restore();
    aggregator.rebuild_coarse_rings();
    if (aggregator.merge_all_time_from_rings()) {
        (void)save_all_time(aggregator.all_time());
    }
    return ESP_OK;
}

esp_err_t NvsHistoryStore::save_bucket(HistoryRing ring, uint16_t slot, const HistoryBucket& bucket)
{
    char key[8] = {};
    char prefix = '\0';
    uint16_t capacity = 0;
    int digits = 0;

    switch (ring) {
    case HistoryRing::MINUTES:
        prefix = 'm';
        capacity = kMinuteBucketCount;
        digits = 4;
        break;
    case HistoryRing::HOURS:
        prefix = 'h';
        capacity = kHourBucketCount;
        digits = 3;
        break;
    case HistoryRing::DAYS:
        prefix = 'd';
        capacity = kDayBucketCount;
        digits = 3;
        break;
    }

    if (slot >= capacity) {
        return ESP_ERR_INVALID_ARG;
    }

    const int written = std::snprintf(key, sizeof(key), "%c%0*u", prefix, digits, static_cast<unsigned>(slot));
    if (written < 0 || static_cast<size_t>(written) >= sizeof(key)) {
        return ESP_ERR_INVALID_ARG;
    }

    return nvs_.write_blob(kNamespace, key, &bucket, sizeof(bucket));
}

esp_err_t NvsHistoryStore::save_all_time(const HistoryExtremes& extremes)
{
    return nvs_.write_blob(kNamespace, kAllTimeKey, &extremes, sizeof(extremes));
}

void NvsHistoryStore::visit_entry(void* ctx, const char* key, const void* data, size_t length)
{
    auto* context = static_cast<LoadContext*>(ctx);
    if (context == nullptr || context->aggregator == nullptr) {
        return;
    }
    if (key == nullptr || data == nullptr || length != sizeof(HistoryBucket)) {
        return;
    }

    HistoryRing ring = HistoryRing::MINUTES;
    if (!ring_for_key(key, ring)) {
        return;
    }

    HistoryBucket bucket;
    std::memcpy(&bucket, data, sizeof(bucket));
    if (bucket.index == kEmptyIndex) {
        return;
    }

    context->aggregator->restore(ring, bucket);
}

esp_err_t NvsHistoryStore::reset_schema()
{
    esp_err_t err = nvs_.erase_namespace(kNamespace);
    if (err != ESP_OK) {
        return err;
    }

    const uint16_t version = kSchemaVersion;
    return nvs_.write_blob(kNamespace, kMetaKey, &version, sizeof(version));
}

} // namespace history
