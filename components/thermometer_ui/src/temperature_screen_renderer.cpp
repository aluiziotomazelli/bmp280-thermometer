// components/thermometer_ui/src/temperature_screen_renderer.cpp
#include "temperature_screen_renderer.hpp"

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

void TemperatureScreenRenderer::render(IGraphicsContext& gfx, const MeasurementView& view)
{
    gfx.set_font(&font5x7);
    gfx.draw_string(2, 2, "TEMP", 1);

    char value[16] = {};
    if (view.temperature_valid) {
        (void)MeasurementFormatter::format_temperature_deci_c(value, sizeof(value), view.temperature_centi_c);
    }
    else {
        (void)MeasurementFormatter::format_invalid_temperature(value, sizeof(value));
    }

    draw_value(gfx, value);
    gfx.set_font(&font5x7);
    gfx.draw_string(110, 30, "C", 1);
}
