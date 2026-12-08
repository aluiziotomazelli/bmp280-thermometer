// components/idf_hals/include/mocks/mock_hal_gpio.hpp
#pragma once

#include "gmock/gmock.h"
#include "interfaces/i_hal_gpio.hpp"

namespace idf_hals {

class MockGpioHAL : public IGpioHAL
{
public:
    MOCK_METHOD(esp_err_t, config_input, (int pin, bool pull_up, bool pull_down), (override));
    MOCK_METHOD(int, get_level, (int pin), (override));
    MOCK_METHOD(esp_err_t, reset_pin, (int pin), (override));
};

} // namespace idf_hals
