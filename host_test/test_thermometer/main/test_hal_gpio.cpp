#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "interfaces/i_hal_gpio.hpp"
#include "mocks/mock_hal_gpio.hpp"

using idf_hals::IGpioHAL;
using idf_hals::MockGpioHAL;
using ::testing::Return;

// The concrete GpioHAL is compiled only for on-target builds.
TEST(MockHalGpio, ForwardsCalls)
{
    MockGpioHAL gpio;
    EXPECT_CALL(gpio, reset_pin(10)).WillOnce(Return(ESP_OK));
    EXPECT_CALL(gpio, config_input(10, true, false)).WillOnce(Return(ESP_OK));
    EXPECT_CALL(gpio, get_level(10)).WillOnce(Return(1));

    IGpioHAL& interface = gpio;
    EXPECT_EQ(interface.reset_pin(10), ESP_OK);
    EXPECT_EQ(interface.config_input(10, true, false), ESP_OK);
    EXPECT_EQ(interface.get_level(10), 1);
}
