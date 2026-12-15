// components/button_input/include/button_config.hpp
#pragma once

#include <cstdint>

namespace button_input {

struct ButtonConfig
{
    uint32_t debounce_ms{20};
    uint32_t long_press_ms{1000};
};

} // namespace button_input
