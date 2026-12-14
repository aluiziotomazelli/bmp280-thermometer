// components/thermometer_ui/src/screen_presenter.cpp
#include "screen_presenter.hpp"

ScreenPresenter::ScreenPresenter(
    IGraphicsContext& gfx,
    IScreenRenderer& temperature_renderer,
    IScreenRenderer& pressure_renderer,
    IScreenRenderer& combined_renderer)
    : gfx_(gfx)
    , temperature_renderer_(temperature_renderer)
    , pressure_renderer_(pressure_renderer)
    , combined_renderer_(combined_renderer)
{
}

esp_err_t ScreenPresenter::present(ScreenMode mode, const MeasurementView& view)
{
    gfx_.clear(0);
    renderer_for(mode).render(gfx_, view);
    return gfx_.flush();
}

IScreenRenderer& ScreenPresenter::renderer_for(ScreenMode mode)
{
    switch (mode) {
    case ScreenMode::TEMPERATURE:
        return temperature_renderer_;
    case ScreenMode::PRESSURE:
        return pressure_renderer_;
    case ScreenMode::COMBINED:
        return combined_renderer_;
    default:
        return temperature_renderer_;
    }
}
