// components/button_input/include/mocks/mock_button_input.hpp
#pragma once

#include "gmock/gmock.h"
#include "interfaces/i_button_input.hpp"

namespace button_input {

class MockButtonInput : public IButtonInput
{
public:
    MOCK_METHOD(esp_err_t, init, (), (override));
    MOCK_METHOD(ButtonEvent, poll, (uint32_t now_ms), (override));
};

} // namespace button_input
