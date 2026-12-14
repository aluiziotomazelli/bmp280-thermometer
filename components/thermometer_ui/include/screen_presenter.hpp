// components/thermometer_ui/include/screen_presenter.hpp
#pragma once

#include "esp_err.h"

#include "i_graphics_context.hpp"
#include "interfaces/i_screen_renderer.hpp"
#include "measurement_view.hpp"
#include "screen_mode.hpp"

class ScreenPresenter
{
public:
    ScreenPresenter(
        IGraphicsContext& gfx,
        IScreenRenderer& temperature_renderer,
        IScreenRenderer& pressure_renderer,
        IScreenRenderer& combined_renderer);

    // Clears framebuffer, renders selected mode, flushes to display.
    esp_err_t present(ScreenMode mode, const MeasurementView& view);

private:
    IScreenRenderer& renderer_for(ScreenMode mode);

    IGraphicsContext& gfx_;
    IScreenRenderer& temperature_renderer_;
    IScreenRenderer& pressure_renderer_;
    IScreenRenderer& combined_renderer_;
};
