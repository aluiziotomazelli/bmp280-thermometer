#include <cstdint>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "button_config.hpp"
#include "button_event.hpp"
#include "gpio_button_input.hpp"
#include "mocks/mock_hal_gpio.hpp"

using ::testing::NiceMock;
using ::testing::Return;

namespace {

using button_input::ButtonConfig;
using button_input::ButtonEvent;
using button_input::GpioButtonInput;

constexpr int kButtonPin = 10;
constexpr ButtonConfig kConfig{20, 1000};

} // namespace

TEST(GpioButtonInputTest, InitConfiguresPullUpForActiveLow)
{
    NiceMock<idf_hals::MockGpioHAL> gpio;
    GpioButtonInput button(gpio, kButtonPin, true, kConfig);

    EXPECT_CALL(gpio, config_input(kButtonPin, true, false)).WillOnce(Return(ESP_OK));
    EXPECT_EQ(button.init(), ESP_OK);

    // Subsequent init() is a no-op and returns ESP_OK.
    EXPECT_CALL(gpio, config_input(kButtonPin, true, false)).Times(0);
    EXPECT_EQ(button.init(), ESP_OK);
}

TEST(GpioButtonInputTest, InitConfiguresPullDownForActiveHigh)
{
    NiceMock<idf_hals::MockGpioHAL> gpio;
    GpioButtonInput button(gpio, kButtonPin, false, kConfig);

    EXPECT_CALL(gpio, config_input(kButtonPin, false, true)).WillOnce(Return(ESP_OK));
    EXPECT_EQ(button.init(), ESP_OK);
}

TEST(GpioButtonInputTest, InitErrorPropagatesAndLeavesButtonUninitialized)
{
    NiceMock<idf_hals::MockGpioHAL> gpio;
    GpioButtonInput button(gpio, kButtonPin, true, kConfig);

    EXPECT_CALL(gpio, config_input(kButtonPin, true, false)).WillOnce(Return(ESP_ERR_INVALID_ARG));
    EXPECT_EQ(button.init(), ESP_ERR_INVALID_ARG);

    EXPECT_CALL(gpio, get_level(kButtonPin)).Times(0);
    EXPECT_EQ(button.poll(100), ButtonEvent::NONE);
}

TEST(GpioButtonInputTest, PollBeforeInitReturnsNoneWithoutReadingGpio)
{
    NiceMock<idf_hals::MockGpioHAL> gpio;
    GpioButtonInput button(gpio, kButtonPin, true, kConfig);

    EXPECT_CALL(gpio, get_level(kButtonPin)).Times(0);
    EXPECT_EQ(button.poll(100), ButtonEvent::NONE);
}

TEST(GpioButtonInputTest, ActiveLowShortPressSequence)
{
    NiceMock<idf_hals::MockGpioHAL> gpio;
    GpioButtonInput button(gpio, kButtonPin, true, kConfig);

    EXPECT_CALL(gpio, config_input(kButtonPin, true, false)).WillOnce(Return(ESP_OK));
    ASSERT_EQ(button.init(), ESP_OK);

    EXPECT_CALL(gpio, get_level(kButtonPin))
        .WillOnce(Return(0))  // t=100: pressed
        .WillOnce(Return(0))  // t=120: debounced pressed
        .WillOnce(Return(1))  // t=200: released
        .WillOnce(Return(1)); // t=220: debounced release -> SHORT_PRESS

    EXPECT_EQ(button.poll(100), ButtonEvent::NONE);
    EXPECT_EQ(button.poll(120), ButtonEvent::NONE);
    EXPECT_EQ(button.poll(200), ButtonEvent::NONE);
    EXPECT_EQ(button.poll(220), ButtonEvent::SHORT_PRESS);
}

TEST(GpioButtonInputTest, ActiveHighLongPressSequence)
{
    NiceMock<idf_hals::MockGpioHAL> gpio;
    GpioButtonInput button(gpio, kButtonPin, false, kConfig);

    EXPECT_CALL(gpio, config_input(kButtonPin, false, true)).WillOnce(Return(ESP_OK));
    ASSERT_EQ(button.init(), ESP_OK);

    EXPECT_CALL(gpio, get_level(kButtonPin))
        .WillOnce(Return(1))  // t=100: pressed
        .WillOnce(Return(1))  // t=120: debounced pressed
        .WillOnce(Return(1))  // t=1100: long press threshold -> LONG_PRESS
        .WillOnce(Return(0))  // t=1200: released
        .WillOnce(Return(0)); // t=1220: debounced release -> NONE

    EXPECT_EQ(button.poll(100), ButtonEvent::NONE);
    EXPECT_EQ(button.poll(120), ButtonEvent::NONE);
    EXPECT_EQ(button.poll(1100), ButtonEvent::LONG_PRESS);
    EXPECT_EQ(button.poll(1200), ButtonEvent::NONE);
    EXPECT_EQ(button.poll(1220), ButtonEvent::NONE);
}

TEST(GpioButtonInputTest, InitRetriesAfterFailure)
{
    NiceMock<idf_hals::MockGpioHAL> gpio;
    GpioButtonInput button(gpio, kButtonPin, true, kConfig);

    EXPECT_CALL(gpio, config_input(kButtonPin, true, false))
        .WillOnce(Return(ESP_ERR_INVALID_STATE))
        .WillOnce(Return(ESP_OK));

    EXPECT_EQ(button.init(), ESP_ERR_INVALID_STATE);
    EXPECT_EQ(button.init(), ESP_OK);

    EXPECT_CALL(gpio, get_level(kButtonPin))
        .WillOnce(Return(0))  // t=100: pressed
        .WillOnce(Return(0))  // t=120: debounced pressed
        .WillOnce(Return(1))  // t=200: released
        .WillOnce(Return(1)); // t=220: debounced release -> SHORT_PRESS

    EXPECT_EQ(button.poll(100), ButtonEvent::NONE);
    EXPECT_EQ(button.poll(120), ButtonEvent::NONE);
    EXPECT_EQ(button.poll(200), ButtonEvent::NONE);
    EXPECT_EQ(button.poll(220), ButtonEvent::SHORT_PRESS);
}
