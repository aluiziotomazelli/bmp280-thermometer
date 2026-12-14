// components/button_input/include/interfaces/i_button_input.hpp
#pragma once

#include <cstdint>

#include "button_event.hpp"
#include "esp_err.h"

namespace button_input {

class IButtonInput
{
public:
    virtual ~IButtonInput() = default;

    virtual esp_err_t init() = 0;
    virtual ButtonEvent poll(uint32_t now_ms) = 0;
};

} // namespace button_input
