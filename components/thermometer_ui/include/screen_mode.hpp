// components/thermometer_ui/include/screen_mode.hpp
#pragma once

#include <cstdint>

enum class ScreenMode : uint8_t
{
    TEMPERATURE = 0,
    PRESSURE,
    COMBINED,
};
