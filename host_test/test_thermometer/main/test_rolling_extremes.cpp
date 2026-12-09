// host_test/test_thermometer/main/test_rolling_extremes.cpp
#include <cstdint>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "history_types.hpp"
#include "rolling_extremes.hpp"

using ::testing::UnorderedElementsAre;

namespace {

constexpr uint64_t kUsPerSecond = 1000000ULL;

uint64_t at_seconds(uint64_t seconds)
{
    return seconds * kUsPerSecond;
}

} // namespace

class RollingExtremesTest : public ::testing::Test
{
protected:
    history::RollingExtremes<4> ring_{60};
    history::HistoryBucket finalized_{};

    bool add_at(uint64_t seconds, int32_t temperature_centi_c, int32_t pressure_deci_hpa)
    {
        finalized_ = history::HistoryBucket{};
        return ring_.add(temperature_centi_c, pressure_deci_hpa, at_seconds(seconds), finalized_);
    }
};

TEST_F(RollingExtremesTest, FirstSampleStartsBucketWithoutFinalizing)
{
    EXPECT_FALSE(add_at(0, 2500, 10050));
    EXPECT_EQ(ring_.latest_index(), 0u);

    history::HistoryExtremes extremes;
    ASSERT_TRUE(ring_.extremes(1, extremes));
    EXPECT_TRUE(extremes.valid);
    EXPECT_EQ(extremes.temperature_min_centi_c, 2500);
    EXPECT_EQ(extremes.temperature_max_centi_c, 2500);
    EXPECT_EQ(extremes.pressure_min_deci_hpa, 10050);
    EXPECT_EQ(extremes.pressure_max_deci_hpa, 10050);
}

TEST_F(RollingExtremesTest, SameBucketUpdatesMinAndMax)
{
    add_at(0, 2500, 10050);
    add_at(30, 2400, 10060);
    add_at(59, 2600, 10040);

    history::HistoryExtremes extremes;
    ASSERT_TRUE(ring_.extremes(1, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2400);
    EXPECT_EQ(extremes.temperature_max_centi_c, 2600);
    EXPECT_EQ(extremes.pressure_min_deci_hpa, 10040);
    EXPECT_EQ(extremes.pressure_max_deci_hpa, 10060);
}

TEST_F(RollingExtremesTest, RolloverFinalizesPreviousBucket)
{
    add_at(0, 2500, 10050);
    add_at(59, 2600, 10060);

    ASSERT_TRUE(add_at(60, 2400, 10040));
    EXPECT_EQ(finalized_.index, 0u);
    EXPECT_EQ(finalized_.temperature_min_centi_c, 2500);
    EXPECT_EQ(finalized_.temperature_max_centi_c, 2600);
    EXPECT_EQ(finalized_.pressure_min_deci_hpa, 10050);
    EXPECT_EQ(finalized_.pressure_max_deci_hpa, 10060);
    EXPECT_EQ(ring_.latest_index(), 1u);

    history::HistoryExtremes current;
    ASSERT_TRUE(ring_.extremes(1, current));
    EXPECT_EQ(current.temperature_min_centi_c, 2400);
    EXPECT_EQ(current.temperature_max_centi_c, 2400);

    history::HistoryExtremes last_two;
    ASSERT_TRUE(ring_.extremes(2, last_two));
    EXPECT_EQ(last_two.temperature_min_centi_c, 2400);
    EXPECT_EQ(last_two.temperature_max_centi_c, 2600);
}

TEST_F(RollingExtremesTest, IgnoresNonMonotonicTime)
{
    add_at(60, 2500, 10050);

    EXPECT_FALSE(add_at(0, 2000, 9000));
    EXPECT_EQ(ring_.latest_index(), 1u);

    history::HistoryExtremes extremes;
    ASSERT_TRUE(ring_.extremes(2, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2500);
    EXPECT_EQ(extremes.temperature_max_centi_c, 2500);
}

TEST_F(RollingExtremesTest, LargeGapClearsRingWithoutFinalizing)
{
    add_at(0, 2500, 10050);

    EXPECT_FALSE(add_at(5 * 60, 2600, 10060));
    EXPECT_EQ(finalized_.index, history::kEmptyIndex);
    EXPECT_EQ(ring_.latest_index(), 5u);

    history::HistoryExtremes extremes;
    ASSERT_TRUE(ring_.extremes(4, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2600);
    EXPECT_EQ(extremes.temperature_max_centi_c, 2600);
}

TEST_F(RollingExtremesTest, SmallGapFinalizesAndKeepsNeighbors)
{
    add_at(0, 2500, 10050);

    ASSERT_TRUE(add_at(3 * 60, 2600, 10060));
    EXPECT_EQ(finalized_.index, 0u);
    EXPECT_EQ(ring_.latest_index(), 3u);

    history::HistoryExtremes extremes;
    ASSERT_TRUE(ring_.extremes(4, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2500);
    EXPECT_EQ(extremes.temperature_max_centi_c, 2600);
    EXPECT_EQ(extremes.pressure_min_deci_hpa, 10050);
    EXPECT_EQ(extremes.pressure_max_deci_hpa, 10060);
}

TEST_F(RollingExtremesTest, WrapKeepsOnlyLastCapacityBuckets)
{
    for (uint32_t index = 0; index < 5; ++index) {
        add_at(index * 60ULL, 2500 + static_cast<int32_t>(index * 10), 10000 + static_cast<int32_t>(index * 10));
    }

    EXPECT_EQ(ring_.latest_index(), 4u);

    history::HistoryExtremes extremes;
    ASSERT_TRUE(ring_.extremes(4, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2510);
    EXPECT_EQ(extremes.temperature_max_centi_c, 2540);
    EXPECT_EQ(extremes.pressure_min_deci_hpa, 10010);
    EXPECT_EQ(extremes.pressure_max_deci_hpa, 10040);
}

TEST_F(RollingExtremesTest, ExtremesReturnsFalseWhenEmpty)
{
    history::HistoryExtremes extremes;
    EXPECT_FALSE(ring_.extremes(1, extremes));
    EXPECT_FALSE(extremes.valid);
}

TEST_F(RollingExtremesTest, ExtremesClampsBucketCountToCapacity)
{
    for (uint32_t index = 0; index < 5; ++index) {
        add_at(index * 60ULL, 2500 + static_cast<int32_t>(index * 10), 10000 + static_cast<int32_t>(index * 10));
    }

    history::HistoryExtremes extremes;
    ASSERT_TRUE(ring_.extremes(10, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2510);
    EXPECT_EQ(extremes.temperature_max_centi_c, 2540);
}

TEST_F(RollingExtremesTest, MergeRestoresOutOfOrderBuckets)
{
    history::HistoryBucket bucket;
    bucket.index = 5;
    bucket.temperature_min_centi_c = 2500;
    bucket.temperature_max_centi_c = 2600;
    bucket.pressure_min_deci_hpa = 10050;
    bucket.pressure_max_deci_hpa = 10060;
    ring_.merge(bucket);

    bucket.index = 3;
    bucket.temperature_min_centi_c = 2400;
    bucket.temperature_max_centi_c = 2700;
    bucket.pressure_min_deci_hpa = 10040;
    bucket.pressure_max_deci_hpa = 10070;
    ring_.merge(bucket);

    EXPECT_EQ(ring_.latest_index(), 5u);

    history::HistoryExtremes extremes;
    ASSERT_TRUE(ring_.extremes(3, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2400);
    EXPECT_EQ(extremes.temperature_max_centi_c, 2700);
    EXPECT_EQ(extremes.pressure_min_deci_hpa, 10040);
    EXPECT_EQ(extremes.pressure_max_deci_hpa, 10070);

    bucket.index = 5;
    bucket.temperature_min_centi_c = 2300;
    bucket.temperature_max_centi_c = 2650;
    bucket.pressure_min_deci_hpa = 10030;
    bucket.pressure_max_deci_hpa = 10080;
    ring_.merge(bucket);

    ASSERT_TRUE(ring_.extremes(3, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2300);
    EXPECT_EQ(extremes.temperature_max_centi_c, 2700);
    EXPECT_EQ(extremes.pressure_min_deci_hpa, 10030);
    EXPECT_EQ(extremes.pressure_max_deci_hpa, 10080);
}

TEST_F(RollingExtremesTest, MergeIgnoresOlderBucketReusingASlot)
{
    history::HistoryBucket newer;
    newer.index = 4;
    newer.temperature_min_centi_c = 2500;
    newer.temperature_max_centi_c = 2600;
    ring_.merge(newer);

    history::HistoryBucket older;
    older.index = 0;
    older.temperature_min_centi_c = 1000;
    older.temperature_max_centi_c = 1000;
    ring_.merge(older);

    EXPECT_EQ(ring_.latest_index(), 4u);

    history::HistoryExtremes extremes;
    ASSERT_TRUE(ring_.extremes(4, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2500);
    EXPECT_EQ(extremes.temperature_max_centi_c, 2600);
}

TEST_F(RollingExtremesTest, LatestIndexIsEmptyBeforeFirstSample)
{
    EXPECT_EQ(ring_.latest_index(), history::kEmptyIndex);
}

TEST_F(RollingExtremesTest, ClearResetsRingAndAllowsRestart)
{
    add_at(0, 2500, 10050);
    ring_.clear();

    EXPECT_EQ(ring_.latest_index(), history::kEmptyIndex);

    history::HistoryExtremes extremes;
    EXPECT_FALSE(ring_.extremes(1, extremes));

    EXPECT_FALSE(add_at(60, 2600, 10060));
    EXPECT_EQ(ring_.latest_index(), 1u);
}

TEST_F(RollingExtremesTest, ClampsTemperatureAndPressureAtTheEdges)
{
    add_at(0, -40000, -100);
    add_at(60, 40000, 70000);

    history::HistoryExtremes extremes;
    ASSERT_TRUE(ring_.extremes(2, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, INT16_MIN);
    EXPECT_EQ(extremes.temperature_max_centi_c, INT16_MAX);
    EXPECT_EQ(extremes.pressure_min_deci_hpa, 0);
    EXPECT_EQ(extremes.pressure_max_deci_hpa, UINT16_MAX);
}

TEST_F(RollingExtremesTest, ForEachValidVisitsOnlyNonEmptyBuckets)
{
    add_at(0, 2500, 10050);
    add_at(3 * 60, 2600, 10060);

    std::vector<uint32_t> indices;
    ring_.for_each_valid([&indices](const history::HistoryBucket& bucket) { indices.push_back(bucket.index); });

    EXPECT_THAT(indices, UnorderedElementsAre(0u, 3u));
}
