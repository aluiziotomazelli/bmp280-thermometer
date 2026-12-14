// components/thermometer_ui/include/combined_screen_renderer.hpp
#pragma once

#include "interfaces/i_screen_renderer.hpp"

class CombinedScreenRenderer : public IScreenRenderer
{
public:
    void render(IGraphicsContext& gfx, const MeasurementView& view) override;
};
