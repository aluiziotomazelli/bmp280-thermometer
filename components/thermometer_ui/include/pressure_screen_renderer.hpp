// components/thermometer_ui/include/pressure_screen_renderer.hpp
#pragma once

#include "interfaces/i_screen_renderer.hpp"

class PressureScreenRenderer : public IScreenRenderer
{
public:
    void render(IGraphicsContext& gfx, const MeasurementView& view) override;
};
