// host_test/test_thermometer/main/test_nvs_history_store.cpp
#include <cstdint>
#include <cstring>
#include <memory>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "history_aggregator.hpp"
#include "mocks/mock_hal_nvs.hpp"
#include "nvs_history_store.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::StrEq;

namespace {

history::HistoryBucket make_bucket(
    uint32_t index,
    int32_t temperature_min_centi_c,
    int32_t temperature_max_centi_c,
    uint16_t pressure_min_deci_hpa,
    uint16_t pressure_max_deci_hpa)
{
    history::HistoryBucket bucket;
    bucket.index = index;
    bucket.temperature_min_centi_c = static_cast<int16_t>(temperature_min_centi_c);
    bucket.temperature_max_centi_c = static_cast<int16_t>(temperature_max_centi_c);
    bucket.pressure_min_deci_hpa = pressure_min_deci_hpa;
    bucket.pressure_max_deci_hpa = pressure_max_deci_hpa;
    return bucket;
}

void seed_schema(NiceMock<idf_hals::MockHalNvs>& nvs, uint16_t version = 1)
{
    nvs.seed_blob("hist", "meta", &version, sizeof(version));
}

} // namespace

class NvsHistoryStoreTest : public ::testing::Test
{
protected:
    NiceMock<idf_hals::MockHalNvs> nvs_;
    std::unique_ptr<history::NvsHistoryStore> store_;
    std::unique_ptr<history::HistoryAggregator> aggregator_;

    void SetUp() override
    {
        store_ = std::make_unique<history::NvsHistoryStore>(nvs_);
        aggregator_ = std::make_unique<history::HistoryAggregator>(store_.get());
    }

    void TearDown() override
    {
        aggregator_.reset();
        store_.reset();
    }
};

TEST_F(NvsHistoryStoreTest, LoadInitializesPartitionAndCreatesSchema)
{
    EXPECT_CALL(nvs_, init_partition(StrEq("hist"))).WillOnce(Return(ESP_OK));
    EXPECT_CALL(nvs_, erase_namespace(StrEq("hist"))).Times(1);
    EXPECT_CALL(nvs_, write_blob(StrEq("hist"), StrEq("meta"), _, sizeof(uint16_t))).Times(1);

    EXPECT_EQ(store_->load(*aggregator_), ESP_OK);
    EXPECT_TRUE(nvs_.has_blob("hist", "meta"));
}

TEST_F(NvsHistoryStoreTest, LoadRejectsDifferentSchemaAndClearsData)
{
    seed_schema(nvs_, 99);
    const history::HistoryBucket bucket = make_bucket(5, 2000, 2100, 10000, 10100);
    nvs_.seed_blob("hist", "m0005", &bucket, sizeof(bucket));

    EXPECT_CALL(nvs_, erase_namespace(StrEq("hist"))).Times(1);

    EXPECT_EQ(store_->load(*aggregator_), ESP_OK);
    EXPECT_FALSE(aggregator_->all_time().valid);

    history::HistoryExtremes extremes;
    EXPECT_FALSE(aggregator_->extremes(history::HistoryPeriod::LAST_24_H, extremes));
    EXPECT_TRUE(nvs_.has_blob("hist", "meta"));
    EXPECT_EQ(nvs_.blob_count("hist"), 1u);
}

TEST_F(NvsHistoryStoreTest, LoadRestoresBucketsAllTimeAndRebuilds)
{
    seed_schema(nvs_);

    const history::HistoryBucket minute = make_bucket(60, 2500, 2600, 10050, 10060);
    nvs_.seed_blob("hist", "m0060", &minute, sizeof(minute));

    history::HistoryExtremes stored;
    stored.valid = true;
    stored.temperature_min_centi_c = 1000;
    stored.temperature_max_centi_c = 1000;
    stored.pressure_min_deci_hpa = 9000;
    stored.pressure_max_deci_hpa = 9000;
    nvs_.seed_blob("hist", "at", &stored, sizeof(stored));

    EXPECT_EQ(store_->load(*aggregator_), ESP_OK);

    const history::HistoryExtremes& all_time = aggregator_->all_time();
    EXPECT_TRUE(all_time.valid);
    EXPECT_EQ(all_time.temperature_min_centi_c, 1000);
    EXPECT_EQ(all_time.temperature_max_centi_c, 2600);
    EXPECT_EQ(all_time.pressure_min_deci_hpa, 9000);
    EXPECT_EQ(all_time.pressure_max_deci_hpa, 10060);

    history::HistoryExtremes day;
    ASSERT_TRUE(aggregator_->extremes(history::HistoryPeriod::LAST_24_H, day));
    EXPECT_EQ(day.temperature_min_centi_c, 2500);
    EXPECT_EQ(day.temperature_max_centi_c, 2600);

    history::HistoryExtremes month;
    ASSERT_TRUE(aggregator_->extremes(history::HistoryPeriod::LAST_30_D, month));
    EXPECT_EQ(month.temperature_min_centi_c, 2500);
    EXPECT_EQ(month.temperature_max_centi_c, 2600);
}

TEST_F(NvsHistoryStoreTest, LoadIgnoresCorruptBlobs)
{
    seed_schema(nvs_);

    const uint8_t short_blob[3] = {1, 2, 3};
    nvs_.seed_blob("hist", "m0000", short_blob, sizeof(short_blob));

    const history::HistoryBucket empty = make_bucket(history::kEmptyIndex, 0, 0, 0, 0);
    nvs_.seed_blob("hist", "h000", &empty, sizeof(empty));
    nvs_.seed_blob("hist", "at", short_blob, sizeof(short_blob));

    EXPECT_EQ(store_->load(*aggregator_), ESP_OK);

    history::HistoryExtremes extremes;
    EXPECT_FALSE(aggregator_->extremes(history::HistoryPeriod::LAST_24_H, extremes));
    EXPECT_FALSE(aggregator_->all_time().valid);
}

TEST_F(NvsHistoryStoreTest, SaveBucketWritesRingKeys)
{
    const history::HistoryBucket bucket = make_bucket(7, 2500, 2600, 10050, 10060);

    EXPECT_CALL(nvs_, write_blob(StrEq("hist"), StrEq("m0007"), _, sizeof(history::HistoryBucket)))
        .WillOnce(Return(ESP_OK));
    EXPECT_EQ(store_->save_bucket(history::HistoryRing::MINUTES, 7, bucket), ESP_OK);

    EXPECT_CALL(nvs_, write_blob(StrEq("hist"), StrEq("h019"), _, sizeof(history::HistoryBucket)))
        .WillOnce(Return(ESP_OK));
    EXPECT_EQ(store_->save_bucket(history::HistoryRing::HOURS, 19, bucket), ESP_OK);

    EXPECT_CALL(nvs_, write_blob(StrEq("hist"), StrEq("d364"), _, sizeof(history::HistoryBucket)))
        .WillOnce(Return(ESP_OK));
    EXPECT_EQ(store_->save_bucket(history::HistoryRing::DAYS, 364, bucket), ESP_OK);

    EXPECT_EQ(store_->save_bucket(history::HistoryRing::MINUTES, 1440, bucket), ESP_ERR_INVALID_ARG);
}

TEST_F(NvsHistoryStoreTest, SaveBucketFailureIsReturned)
{
    const history::HistoryBucket bucket = make_bucket(0, 2500, 2600, 10050, 10060);

    EXPECT_CALL(nvs_, write_blob(StrEq("hist"), StrEq("m0000"), _, sizeof(history::HistoryBucket)))
        .WillOnce(Return(ESP_FAIL));
    EXPECT_EQ(store_->save_bucket(history::HistoryRing::MINUTES, 0, bucket), ESP_FAIL);
}

TEST_F(NvsHistoryStoreTest, SaveAllTimeWritesAtKey)
{
    history::HistoryExtremes extremes;
    extremes.valid = true;
    extremes.temperature_min_centi_c = 1000;
    extremes.temperature_max_centi_c = 2600;
    extremes.pressure_min_deci_hpa = 9000;
    extremes.pressure_max_deci_hpa = 10060;

    EXPECT_CALL(nvs_, write_blob(StrEq("hist"), StrEq("at"), _, sizeof(history::HistoryExtremes)))
        .WillOnce(Return(ESP_OK));
    EXPECT_EQ(store_->save_all_time(extremes), ESP_OK);
}

TEST_F(NvsHistoryStoreTest, LoadFailsWhenPartitionInitFails)
{
    EXPECT_CALL(nvs_, init_partition(StrEq("hist"))).WillOnce(Return(ESP_FAIL));
    EXPECT_EQ(store_->load(*aggregator_), ESP_FAIL);
}
