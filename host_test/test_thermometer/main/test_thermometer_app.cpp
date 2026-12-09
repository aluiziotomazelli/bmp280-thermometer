// host_test/test_thermometer/main/test_thermometer_app.cpp
#include <memory>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "history_aggregator.hpp"
#include "mocks/mock_bmp280_sensor.hpp"
#include "mocks/mock_history_store.hpp"
#include "thermometer_app.hpp"

namespace {

using ::testing::_;
using ::testing::DoAll;
using ::testing::InSequence;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::SetArgReferee;

bmp280::Bmp280Sample sample_of(int32_t temperature_centi_c, int32_t pressure_pa)
{
    bmp280::Bmp280Sample sample{};
    sample.temperature_centi_c = temperature_centi_c;
    sample.pressure_pa = pressure_pa;
    return sample;
}

class ThermometerAppTest : public ::testing::Test
{
protected:
    void SetUp() override { aggregator_ = std::make_unique<history::HistoryAggregator>(&store_); }

    NiceMock<history::MockHistoryStore> store_;
    std::unique_ptr<history::HistoryAggregator> aggregator_;
    NiceMock<bmp280::MockBmp280Sensor> sensor_;
};

TEST_F(ThermometerAppTest, SamplesImmediatelyOnFirstRun)
{
    const auto sample = sample_of(2508, 100653);
    EXPECT_CALL(sensor_, read(_)).WillOnce(DoAll(SetArgReferee<0>(sample), Return(ESP_OK)));

    thermometer::ThermometerApp app(sensor_, *aggregator_);
    app.run_once(0);

    EXPECT_TRUE(app.has_valid_sample());
    EXPECT_EQ(app.last_sample().temperature_centi_c, 2508);
    EXPECT_EQ(app.last_sample().pressure_pa, 100653);

    history::HistoryExtremes extremes;
    ASSERT_TRUE(aggregator_->extremes(history::HistoryPeriod::LAST_24_H, extremes));
    EXPECT_EQ(extremes.temperature_min_centi_c, 2508);
    EXPECT_EQ(extremes.temperature_max_centi_c, 2508);
    EXPECT_EQ(extremes.pressure_min_deci_hpa, 10065);
    EXPECT_EQ(extremes.pressure_max_deci_hpa, 10065);
}

TEST_F(ThermometerAppTest, DoesNotSampleBeforePeriod)
{
    const auto sample = sample_of(2508, 100653);
    EXPECT_CALL(sensor_, read(_)).Times(1).WillOnce(DoAll(SetArgReferee<0>(sample), Return(ESP_OK)));

    thermometer::ThermometerApp app(sensor_, *aggregator_);
    app.run_once(0);
    app.run_once(4999);
}

TEST_F(ThermometerAppTest, SamplesWhenPeriodElapsed)
{
    const auto sample = sample_of(2508, 100653);
    InSequence sequence;
    EXPECT_CALL(sensor_, read(_)).WillOnce(DoAll(SetArgReferee<0>(sample), Return(ESP_OK)));
    EXPECT_CALL(sensor_, read(_)).WillOnce(DoAll(SetArgReferee<0>(sample), Return(ESP_OK)));

    thermometer::ThermometerApp app(sensor_, *aggregator_);
    app.run_once(0);
    app.run_once(5000);
}

TEST_F(ThermometerAppTest, FailedReadDoesNotUpdateHistory)
{
    EXPECT_CALL(sensor_, read(_)).WillOnce(Return(ESP_FAIL));

    thermometer::ThermometerApp app(sensor_, *aggregator_);
    app.run_once(0);

    EXPECT_FALSE(app.has_valid_sample());
    EXPECT_EQ(app.last_error(), ESP_FAIL);

    history::HistoryExtremes extremes;
    EXPECT_FALSE(aggregator_->extremes(history::HistoryPeriod::LAST_24_H, extremes));
}

TEST_F(ThermometerAppTest, FailedReadStillDelaysNextAttempt)
{
    const auto sample = sample_of(2508, 100653);
    InSequence sequence;
    EXPECT_CALL(sensor_, read(_)).WillOnce(Return(ESP_FAIL));
    EXPECT_CALL(sensor_, read(_)).WillOnce(DoAll(SetArgReferee<0>(sample), Return(ESP_OK)));

    thermometer::ThermometerApp app(sensor_, *aggregator_);
    app.run_once(0);
    app.run_once(4999);
    app.run_once(5000);

    EXPECT_TRUE(app.has_valid_sample());
}

TEST_F(ThermometerAppTest, PersistsFinalizedMinuteBucket)
{
    const auto sample = sample_of(2508, 100653);
    EXPECT_CALL(sensor_, read(_)).Times(3).WillRepeatedly(DoAll(SetArgReferee<0>(sample), Return(ESP_OK)));
    EXPECT_CALL(store_, save_bucket(history::HistoryRing::MINUTES, 0, _)).Times(1);

    thermometer::ThermometerApp app(sensor_, *aggregator_);
    app.run_once(0);
    app.run_once(5000);
    app.run_once(60000);
}

TEST_F(ThermometerAppTest, RoundsPressureToDeciHectopascal)
{
    const auto sample = sample_of(2508, 100655);
    EXPECT_CALL(sensor_, read(_)).WillOnce(DoAll(SetArgReferee<0>(sample), Return(ESP_OK)));

    thermometer::ThermometerApp app(sensor_, *aggregator_);
    app.run_once(0);

    EXPECT_EQ(aggregator_->all_time().pressure_min_deci_hpa, 10066);
}

TEST_F(ThermometerAppTest, RetriesOnClockGoingBackwards)
{
    const auto sample = sample_of(2508, 100653);
    InSequence sequence;
    EXPECT_CALL(sensor_, read(_)).WillOnce(DoAll(SetArgReferee<0>(sample), Return(ESP_OK)));
    EXPECT_CALL(sensor_, read(_)).WillOnce(DoAll(SetArgReferee<0>(sample), Return(ESP_OK)));

    thermometer::ThermometerApp app(sensor_, *aggregator_);
    app.run_once(10000);
    app.run_once(1000);
}

} // namespace
