// components/thermometer_ui/src/combined_screen_renderer.cpp
#include "combined_screen_renderer.hpp"

#include "fonts/font14x22_num.hpp"
#include "fonts/font5x7.hpp"
#include "measurement_formatter.hpp"

void CombinedScreenRenderer::render(IGraphicsContext& gfx, const MeasurementView& view)
{
    char temp[16] = {};
    char press[16] = {};
    if (view.temperature_valid) {
        (void)MeasurementFormatter::format_temperature_deci_c(temp, sizeof(temp), view.temperature_centi_c);
    }
    else {
        (void)MeasurementFormatter::format_invalid_temperature(temp, sizeof(temp));
    }

    if (view.pressure_valid) {
        (void)MeasurementFormatter::format_pressure_hpa_int(press, sizeof(press), view.sea_level_pressure_pa);
    }
    else {
        (void)MeasurementFormatter::format_invalid_pressure(press, sizeof(press));
    }

    gfx.set_font(&font5x7);
    gfx.draw_string(2, 2, "TEMP", 1);
    gfx.draw_string(2, 34, "PRESS", 1);
    gfx.draw_string(110, 8, "C", 1);
    gfx.draw_string(98, 40, "hPa", 1);

    gfx.set_font(&font14x22_num);
    gfx.draw_string(2, 10, temp, 1);
    gfx.draw_string(2, 42, press, 1);
}
