// components/thermometer_ui/src/pressure_screen_renderer.cpp
#include "pressure_screen_renderer.hpp"

#include "fonts/font14x22_num.hpp"
#include "fonts/font5x7.hpp"
#include "measurement_formatter.hpp"

namespace {

void draw_value(IGraphicsContext& gfx, const char* value)
{
    gfx.set_font(&font14x22_num);
    gfx.draw_string_centered(24, value, 1);
}

} // namespace

void PressureScreenRenderer::render(IGraphicsContext& gfx, const MeasurementView& view)
{
    gfx.set_font(&font5x7);
    gfx.draw_string(2, 2, "PRESS", 1);

    char value[16] = {};
    if (view.pressure_valid) {
        (void)MeasurementFormatter::format_pressure_hpa_int(value, sizeof(value), view.sea_level_pressure_pa);
    }
    else {
        (void)MeasurementFormatter::format_invalid_pressure(value, sizeof(value));
    }

    draw_value(gfx, value);
    gfx.set_font(&font5x7);
    gfx.draw_string(98, 52, "hPa", 1);
}
