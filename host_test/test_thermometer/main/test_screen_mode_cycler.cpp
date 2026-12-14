#include <gtest/gtest.h>

#include "screen_mode_cycler.hpp"

TEST(ScreenModeCyclerTest, FirstReturnsTemperature)
{
    EXPECT_EQ(ScreenModeCycler::first(), ScreenMode::TEMPERATURE);
}

TEST(ScreenModeCyclerTest, NextCyclesThroughModes)
{
    EXPECT_EQ(ScreenModeCycler::next(ScreenMode::TEMPERATURE), ScreenMode::PRESSURE);
    EXPECT_EQ(ScreenModeCycler::next(ScreenMode::PRESSURE), ScreenMode::COMBINED);
    EXPECT_EQ(ScreenModeCycler::next(ScreenMode::COMBINED), ScreenMode::TEMPERATURE);
}

TEST(ScreenModeCyclerTest, PreviousCyclesThroughModes)
{
    EXPECT_EQ(ScreenModeCycler::previous(ScreenMode::TEMPERATURE), ScreenMode::COMBINED);
    EXPECT_EQ(ScreenModeCycler::previous(ScreenMode::COMBINED), ScreenMode::PRESSURE);
    EXPECT_EQ(ScreenModeCycler::previous(ScreenMode::PRESSURE), ScreenMode::TEMPERATURE);
}

TEST(ScreenModeCyclerTest, InvalidModeFallsBackToFirst)
{
    const auto invalid = static_cast<ScreenMode>(99);
    EXPECT_EQ(ScreenModeCycler::next(invalid), ScreenMode::TEMPERATURE);
    EXPECT_EQ(ScreenModeCycler::previous(invalid), ScreenMode::TEMPERATURE);
}
