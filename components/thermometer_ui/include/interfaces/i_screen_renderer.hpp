// components/thermometer_ui/include/interfaces/i_screen_renderer.hpp
#pragma once

#include "i_graphics_context.hpp"
#include "measurement_view.hpp"

class IScreenRenderer
{
public:
    virtual ~IScreenRenderer() = default;

    // Draws the screen content into gfx. Does not clear/flush; presenter owns that.
    virtual void render(IGraphicsContext& gfx, const MeasurementView& view) = 0;
};
