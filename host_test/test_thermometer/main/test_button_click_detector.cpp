#include <cstdint>
#include <limits>

#include "gtest/gtest.h"

#include "button_click_detector.hpp"

namespace {

using button_input::ButtonClickDetector;
using button_input::ButtonConfig;
using button_input::ButtonEvent;

constexpr uint32_t kDebounceMs = 20;
constexpr uint32_t kLongPressMs = 1000;

} // namespace

TEST(ButtonClickDetectorTest, IdleWithoutPressReturnsNone)
{
    ButtonClickDetector detector(ButtonConfig{kDebounceMs, kLongPressMs});

    EXPECT_EQ(detector.update(false, 0), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 5000), ButtonEvent::NONE);
}

TEST(ButtonClickDetectorTest, InitialPressReturnsNoneUntilDebounceAndReleaseConfirm)
{
    ButtonClickDetector detector(ButtonConfig{kDebounceMs, kLongPressMs});

    EXPECT_EQ(detector.update(true, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 119), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 120), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 200), ButtonEvent::NONE);
}

TEST(ButtonClickDetectorTest, PressGlitchShorterThanDebounceReturnsToIdleWithoutEvent)
{
    ButtonClickDetector detector(ButtonConfig{kDebounceMs, kLongPressMs});

    EXPECT_EQ(detector.update(true, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 119), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 120), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 200), ButtonEvent::NONE);
}

TEST(ButtonClickDetectorTest, ShortPressEmittedAfterReleaseDebounce)
{
    ButtonClickDetector detector(ButtonConfig{kDebounceMs, kLongPressMs});

    EXPECT_EQ(detector.update(true, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 120), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 200), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 219), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 220), ButtonEvent::SHORT_PRESS);
    EXPECT_EQ(detector.update(false, 240), ButtonEvent::NONE);
}

TEST(ButtonClickDetectorTest, LongPressEmittedOnceWhenCrossingThresholdWhilePressed)
{
    ButtonClickDetector detector(ButtonConfig{kDebounceMs, kLongPressMs});

    EXPECT_EQ(detector.update(true, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 120), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 1099), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 1100), ButtonEvent::LONG_PRESS);
    EXPECT_EQ(detector.update(true, 1120), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 2000), ButtonEvent::NONE);
}

TEST(ButtonClickDetectorTest, LongPressFollowedByReleaseDoesNotEmitShortPress)
{
    ButtonClickDetector detector(ButtonConfig{kDebounceMs, kLongPressMs});

    EXPECT_EQ(detector.update(true, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 120), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 1100), ButtonEvent::LONG_PRESS);
    EXPECT_EQ(detector.update(false, 1200), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 1220), ButtonEvent::NONE);

    // Subsequent short press still works cleanly after long press release.
    EXPECT_EQ(detector.update(true, 1300), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 1320), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 1400), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 1420), ButtonEvent::SHORT_PRESS);
}

TEST(ButtonClickDetectorTest, BounceDuringDebounceReleaseReturnsToPressedKeepingPressStart)
{
    ButtonClickDetector detector(ButtonConfig{kDebounceMs, kLongPressMs});

    EXPECT_EQ(detector.update(true, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 120), ButtonEvent::NONE);

    // Release starts at 500, bounces back to pressed at 510 before 20ms debounce expires.
    EXPECT_EQ(detector.update(false, 500), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 510), ButtonEvent::NONE);

    // Long press threshold still measured from original press_start_ms_ (100 + 1000 = 1100).
    EXPECT_EQ(detector.update(true, 1099), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 1100), ButtonEvent::LONG_PRESS);
}

TEST(ButtonClickDetectorTest, ExactDebounceBoundaryIsAccepted)
{
    ButtonClickDetector detector(ButtonConfig{kDebounceMs, kLongPressMs});

    EXPECT_EQ(detector.update(true, 1000), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 1020), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 1040), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 1060), ButtonEvent::SHORT_PRESS);
}

TEST(ButtonClickDetectorTest, ZeroDebounceAndZeroLongPressEdgeCase)
{
    ButtonClickDetector detector(ButtonConfig{0, 0});

    EXPECT_EQ(detector.update(true, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 100), ButtonEvent::LONG_PRESS);
    EXPECT_EQ(detector.update(false, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 100), ButtonEvent::NONE);
}

TEST(ButtonClickDetectorTest, ZeroDebounceShortPress)
{
    ButtonClickDetector detector(ButtonConfig{0, 1000});

    EXPECT_EQ(detector.update(true, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 200), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 200), ButtonEvent::SHORT_PRESS);
}

TEST(ButtonClickDetectorTest, HandlesUint32WrapAround)
{
    ButtonClickDetector detector(ButtonConfig{kDebounceMs, kLongPressMs});
    constexpr uint32_t kStart = std::numeric_limits<uint32_t>::max() - 10;

    EXPECT_EQ(detector.update(true, kStart), ButtonEvent::NONE);
    // kStart + 20 wraps past UINT32_MAX to 9
    EXPECT_EQ(detector.update(true, kStart + 20), ButtonEvent::NONE);
    // kStart + 1000 wraps past UINT32_MAX to 989
    EXPECT_EQ(detector.update(true, kStart + 999), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, kStart + 1000), ButtonEvent::LONG_PRESS);
    EXPECT_EQ(detector.update(false, kStart + 1050), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, kStart + 1070), ButtonEvent::NONE);
}

TEST(ButtonClickDetectorTest, ResetClearsStateAndLatch)
{
    ButtonClickDetector detector(ButtonConfig{kDebounceMs, kLongPressMs});

    EXPECT_EQ(detector.update(true, 100), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 120), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 1100), ButtonEvent::LONG_PRESS);

    detector.reset();

    // After reset, releasing or starting a new press behaves as fresh IDLE.
    EXPECT_EQ(detector.update(false, 1200), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 1300), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(true, 1320), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 1400), ButtonEvent::NONE);
    EXPECT_EQ(detector.update(false, 1420), ButtonEvent::SHORT_PRESS);
}
