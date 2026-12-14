// components/thermometer_ui/include/ui_controller.hpp
#pragma once

#include <cstdint>

#include "measurement_view.hpp"
#include "screen_mode.hpp"

class UiController
{
public:
    explicit UiController(ScreenMode initial_mode = ScreenMode::TEMPERATURE);

    void on_short_press();                            // cycles mode and marks dirty
    void on_measurement(const MeasurementView& view); // stores view; marks dirty when value changes
    bool should_render(uint32_t now_ms, uint32_t min_interval_ms) const;
    void mark_rendered(uint32_t now_ms); // clears dirty and stores render timestamp

    ScreenMode mode() const;
    const MeasurementView& measurement() const;
    bool is_dirty() const;

private:
    static bool measurement_changed(const MeasurementView& a, const MeasurementView& b);

    ScreenMode mode_;
    MeasurementView view_{};
    bool dirty_{true}; // first frame should render
    bool has_rendered_{false};
    uint32_t last_render_ms_{0};
};
