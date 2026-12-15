// components/thermometer_ui/src/ui_controller.cpp
#include "ui_controller.hpp"

#include "screen_mode_cycler.hpp"

UiController::UiController(ScreenMode initial_mode)
    : mode_(initial_mode)
{
}

void UiController::on_short_press()
{
    mode_ = ScreenModeCycler::next(mode_);
    dirty_ = true;
}

void UiController::on_measurement(const MeasurementView& view)
{
    if (measurement_changed(view_, view)) {
        view_ = view;
        dirty_ = true;
        return;
    }
    view_ = view;
}

bool UiController::should_render(uint32_t now_ms, uint32_t min_interval_ms) const
{
    if (!dirty_) {
        return false;
    }
    if (!has_rendered_) {
        return true;
    }
    const uint32_t elapsed_ms = static_cast<uint32_t>(now_ms - last_render_ms_);
    return elapsed_ms >= min_interval_ms;
}

void UiController::mark_rendered(uint32_t now_ms)
{
    dirty_ = false;
    has_rendered_ = true;
    last_render_ms_ = now_ms;
}

ScreenMode UiController::mode() const
{
    return mode_;
}

const MeasurementView& UiController::measurement() const
{
    return view_;
}

bool UiController::is_dirty() const
{
    return dirty_;
}

bool UiController::measurement_changed(const MeasurementView& a, const MeasurementView& b)
{
    return (a.temperature_valid != b.temperature_valid) || (a.temperature_centi_c != b.temperature_centi_c) ||
           (a.pressure_valid != b.pressure_valid) || (a.sea_level_pressure_pa != b.sea_level_pressure_pa);
}
