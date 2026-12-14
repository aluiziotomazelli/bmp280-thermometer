// components/thermometer_ui/include/screen_mode_cycler.hpp
#pragma once

#include "screen_mode.hpp"

class ScreenModeCycler
{
public:
    static ScreenMode first();
    static ScreenMode next(ScreenMode mode);
    static ScreenMode previous(ScreenMode mode);
};
