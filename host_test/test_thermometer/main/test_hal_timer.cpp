#include <cstdint>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "hal_timer.hpp"
#include "mocks/mock_hal_timer.hpp"

using idf_hals::ITimerHAL;
using idf_hals::MockTimerHAL;
using idf_hals::TimerHAL;
using ::testing::Return;

TEST(HalTimer, ReturnsNonDecreasingTime)
{
    TimerHAL timer;
    const int64_t first = timer.get_time_us();
    const int64_t second = timer.get_time_us();
    EXPECT_GE(second, first);
}

TEST(MockHalTimer, ReturnsConfiguredTime)
{
    MockTimerHAL timer;
    EXPECT_CALL(timer, get_time_us()).WillOnce(Return(12345));
    ITimerHAL& interface = timer;
    EXPECT_EQ(interface.get_time_us(), 12345);
}
