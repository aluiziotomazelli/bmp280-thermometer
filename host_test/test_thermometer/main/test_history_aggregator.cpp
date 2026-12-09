// host_test/test_thermometer/main/test_history_aggregator.cpp
#include <cstdint>
#include <memory>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "history_aggregator.hpp"
#include "mocks/mock_history_store.hpp"

using ::testing::_;
using ::testing::NiceMock;

namespace {

constexpr uint64_t kUsPerSecond = 1000000ULL;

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

} // namespace

class HistoryAggregatorTest : public ::testing::Test
{
protected:
    NiceMock<history::MockHistoryStore> store_;
    std::unique_ptr<history::HistoryAggregator> aggregator_;

    void SetUp() override { aggregator_ = std::make_unique<history::HistoryAggregator>(&store_); }

    void TearDown() override { aggregator_.reset(); }

    void add_at(uint64_t seconds, int32_t temperature_centi_c, int32_t pressure_deci_hpa)
    {
        aggregator_->add(temperature_centi_c, pressure_deci_hpa, seconds * kUsPerSecond);
    }
};

TEST_F(HistoryAggregatorTest, EmptyPeriodsReturnFalse)
{
    history::HistoryExtremes extremes;
    EXPECT_FALSE(aggregator_->extremes(history::HistoryPeriod::LAST_24_H, extremes));
    EXPECT_FALSE(extremes.valid);
    EXPECT_FALSE(aggregator_->extremes(history::HistoryPeriod::LAST_7_D, extremes));
    EXPECT_FALSE(aggregator_->extremes(history::HistoryPeriod::LAST_30_D, extremes));
    EXPECT_FALSE(aggregator_->extremes(history::HistoryPeriod::LAST_365_D, extremes));
}

TEST_F(HistoryAggregatorTest, Last24HUsesMinuteRingWindow)
{
    aggregator_->restore(history::HistoryRing::MINUTES, make_bucket(1441, 500, 500, 10000, 10000));
    aggregator_->restore(history::HistoryRing::MINUTES, make_bucket(0, 1000, 1000, 9000, 9000));

    history::HistoryExtremes extremes;
    ASSERT_TRUE(aggregator_->extremes(history::HistoryPeriod::LAST_24_H, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 500);
    EXPECT_EQ(extremes.temperature_max_centi_c, 500);
    EXPECT_EQ(extremes.pressure_min_deci_hpa, 10000);
    EXPECT_EQ(extremes.pressure_max_deci_hpa, 10000);
}

TEST_F(HistoryAggregatorTest, Last7DAndLast30DUseHourRing)
{
    aggregator_->restore(history::HistoryRing::HOURS, make_bucket(0, 1000, 1000, 9000, 9000));
    aggregator_->restore(history::HistoryRing::HOURS, make_bucket(167, 2000, 2000, 10000, 10000));
    aggregator_->restore(history::HistoryRing::HOURS, make_bucket(168, 3000, 3000, 10100, 10100));

    history::HistoryExtremes week;
    ASSERT_TRUE(aggregator_->extremes(history::HistoryPeriod::LAST_7_D, week));
    EXPECT_EQ(week.temperature_min_centi_c, 2000);
    EXPECT_EQ(week.temperature_max_centi_c, 3000);

    history::HistoryExtremes month;
    ASSERT_TRUE(aggregator_->extremes(history::HistoryPeriod::LAST_30_D, month));
    EXPECT_EQ(month.temperature_min_centi_c, 1000);
    EXPECT_EQ(month.temperature_max_centi_c, 3000);
}

TEST_F(HistoryAggregatorTest, Last365DUsesDayRingWindow)
{
    aggregator_->restore(history::HistoryRing::DAYS, make_bucket(366, 700, 700, 10000, 10000));
    aggregator_->restore(history::HistoryRing::DAYS, make_bucket(0, 900, 900, 9000, 9000));

    history::HistoryExtremes extremes;
    ASSERT_TRUE(aggregator_->extremes(history::HistoryPeriod::LAST_365_D, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 700);
    EXPECT_EQ(extremes.temperature_max_centi_c, 700);
}

TEST_F(HistoryAggregatorTest, AddPersistsFinalizedMinuteBucket)
{
    EXPECT_CALL(store_, save_bucket(history::HistoryRing::MINUTES, 0, _)).Times(1);

    add_at(0, 2500, 10050);
    add_at(60, 2600, 10060);
}

TEST_F(HistoryAggregatorTest, AddPersistsFinalizedHourAndDayBuckets)
{
    EXPECT_CALL(store_, save_bucket(history::HistoryRing::MINUTES, _, _)).Times(testing::AnyNumber());
    EXPECT_CALL(store_, save_bucket(history::HistoryRing::HOURS, 0, _)).Times(1);
    EXPECT_CALL(store_, save_bucket(history::HistoryRing::HOURS, 1, _)).Times(1);
    EXPECT_CALL(store_, save_bucket(history::HistoryRing::DAYS, 0, _)).Times(1);

    add_at(0, 2500, 10050);
    add_at(3600, 2600, 10060);
    add_at(86400, 2700, 10070);
}

TEST_F(HistoryAggregatorTest, AllTimePersistsOnlyWhenARecordChanges)
{
    EXPECT_CALL(store_, save_all_time(_)).Times(2);

    add_at(0, 2500, 10050);
    add_at(60, 2600, 10060);
    add_at(120, 2550, 10055);

    const history::HistoryExtremes& all_time = aggregator_->all_time();
    EXPECT_TRUE(all_time.valid);
    EXPECT_EQ(all_time.temperature_min_centi_c, 2500);
    EXPECT_EQ(all_time.temperature_max_centi_c, 2600);
    EXPECT_EQ(all_time.pressure_min_deci_hpa, 10050);
    EXPECT_EQ(all_time.pressure_max_deci_hpa, 10060);
}

TEST_F(HistoryAggregatorTest, ResumeAfterRestoreContinuesFromNextMinute)
{
    aggregator_->restore(history::HistoryRing::MINUTES, make_bucket(100, 2000, 2100, 9000, 9100));
    aggregator_->resume_after_restore();

    EXPECT_CALL(store_, save_bucket(history::HistoryRing::MINUTES, 100, _)).Times(1);

    add_at(0, 2500, 10050);
}

TEST_F(HistoryAggregatorTest, RebuildCoarseRingsMergesMinutesIntoHoursAndDays)
{
    aggregator_->restore(history::HistoryRing::MINUTES, make_bucket(60, 2000, 2000, 10000, 10000));
    aggregator_->restore(history::HistoryRing::MINUTES, make_bucket(61, 2500, 2500, 10050, 10050));
    aggregator_->restore(history::HistoryRing::MINUTES, make_bucket(120, 3000, 3000, 10100, 10100));

    aggregator_->rebuild_coarse_rings();

    history::HistoryExtremes month;
    ASSERT_TRUE(aggregator_->extremes(history::HistoryPeriod::LAST_30_D, month));
    EXPECT_EQ(month.temperature_min_centi_c, 2000);
    EXPECT_EQ(month.temperature_max_centi_c, 3000);
    EXPECT_EQ(month.pressure_min_deci_hpa, 10000);
    EXPECT_EQ(month.pressure_max_deci_hpa, 10100);

    history::HistoryExtremes year;
    ASSERT_TRUE(aggregator_->extremes(history::HistoryPeriod::LAST_365_D, year));
    EXPECT_EQ(year.temperature_min_centi_c, 2000);
    EXPECT_EQ(year.temperature_max_centi_c, 3000);
}

TEST_F(HistoryAggregatorTest, MergeAllTimeFromRingsPreservesOlderRecords)
{
    history::HistoryExtremes stored;
    stored.valid = true;
    stored.temperature_min_centi_c = 1000;
    stored.temperature_max_centi_c = 1000;
    stored.pressure_min_deci_hpa = 9000;
    stored.pressure_max_deci_hpa = 9000;
    aggregator_->restore_all_time(stored);

    aggregator_->restore(history::HistoryRing::MINUTES, make_bucket(60, 2000, 2100, 10050, 10060));
    aggregator_->rebuild_coarse_rings();

    EXPECT_TRUE(aggregator_->merge_all_time_from_rings());

    const history::HistoryExtremes& all_time = aggregator_->all_time();
    EXPECT_EQ(all_time.temperature_min_centi_c, 1000);
    EXPECT_EQ(all_time.temperature_max_centi_c, 2100);
    EXPECT_EQ(all_time.pressure_min_deci_hpa, 9000);
    EXPECT_EQ(all_time.pressure_max_deci_hpa, 10060);

    EXPECT_FALSE(aggregator_->merge_all_time_from_rings());
}

TEST_F(HistoryAggregatorTest, ClearResetsRingsAndAllTime)
{
    add_at(0, 2500, 10050);

    aggregator_->clear();

    EXPECT_FALSE(aggregator_->all_time().valid);
    history::HistoryExtremes extremes;
    EXPECT_FALSE(aggregator_->extremes(history::HistoryPeriod::LAST_24_H, extremes));

    add_at(0, 2600, 10060);
    ASSERT_TRUE(aggregator_->extremes(history::HistoryPeriod::LAST_24_H, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2600);
}

TEST_F(HistoryAggregatorTest, WorksWithoutStore)
{
    auto aggregator = std::make_unique<history::HistoryAggregator>(nullptr);
    aggregator->add(2500, 10050, 0);

    history::HistoryExtremes extremes;
    ASSERT_TRUE(aggregator->extremes(history::HistoryPeriod::LAST_24_H, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2500);
}