// components/thermometer_ui/src/screen_mode_cycler.cpp
#include "screen_mode_cycler.hpp"

namespace {

constexpr ScreenMode kOrderedModes[] = {
    ScreenMode::TEMPERATURE,
    ScreenMode::PRESSURE,
    ScreenMode::COMBINED,
};

constexpr int kModeCount = static_cast<int>(sizeof(kOrderedModes) / sizeof(kOrderedModes[0]));

int mode_index(ScreenMode mode)
{
    for (int i = 0; i < kModeCount; ++i) {
        if (kOrderedModes[i] == mode) {
            return i;
        }
    }
    return -1;
}

} // namespace

ScreenMode ScreenModeCycler::first()
{
    return ScreenMode::TEMPERATURE;
}

ScreenMode ScreenModeCycler::next(ScreenMode mode)
{
    const int index = mode_index(mode);
    if (index < 0) {
        return first();
    }
    return kOrderedModes[(index + 1) % kModeCount];
}

ScreenMode ScreenModeCycler::previous(ScreenMode mode)
{
    const int index = mode_index(mode);
    if (index < 0) {
        return first();
    }
    return kOrderedModes[(index + (kModeCount - 1)) % kModeCount];
}
