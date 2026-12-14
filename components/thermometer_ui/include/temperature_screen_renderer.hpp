// components/thermometer_ui/include/temperature_screen_renderer.hpp
#pragma once

#include "interfaces/i_screen_renderer.hpp"

class TemperatureScreenRenderer : public IScreenRenderer
{
public:
    void render(IGraphicsContext& gfx, const MeasurementView& view) override;
};
