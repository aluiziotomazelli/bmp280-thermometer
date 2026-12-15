#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "framebuffer_graphics_context.hpp"
#include "mocks/mock_hal_display.hpp"
#include "temperature_screen_renderer.hpp"

using ::testing::NiceMock;

namespace {

bool buffer_has_pixels(const FramebufferGraphicsContext& gfx)
{
    const uint8_t* buffer = gfx.get_buffer();
    for (size_t i = 0; i < gfx.get_buffer_size(); ++i) {
        if (buffer[i] != 0) {
            return true;
        }
    }
    return false;
}

} // namespace

TEST(TemperatureScreenRendererTest, RendersValidTemperatureValue)
{
    NiceMock<MockHalDisplay> display;
    FramebufferGraphicsContext gfx(display);
    TemperatureScreenRenderer renderer;

    MeasurementView view{};
    view.temperature_valid = true;
    view.pressure_valid = true;
    view.temperature_centi_c = 2345;
    view.sea_level_pressure_pa = 101325;

    renderer.render(gfx, view);

    EXPECT_TRUE(buffer_has_pixels(gfx));
    EXPECT_EQ(gfx.get_pixel(2, 2), 1); // "TEMP" label area
}

TEST(TemperatureScreenRendererTest, RendersInvalidPlaceholder)
{
    NiceMock<MockHalDisplay> display;
    FramebufferGraphicsContext gfx(display);
    TemperatureScreenRenderer renderer;

    MeasurementView view{};
    view.temperature_valid = false;
    view.pressure_valid = false;

    renderer.render(gfx, view);

    EXPECT_TRUE(buffer_has_pixels(gfx));
}

TEST(TemperatureScreenRendererTest, RendersTemperatureWhenPressureInvalid)
{
    NiceMock<MockHalDisplay> display;
    FramebufferGraphicsContext gfx_valid(display);
    FramebufferGraphicsContext gfx_partial(display);
    FramebufferGraphicsContext gfx_invalid(display);
    TemperatureScreenRenderer renderer;

    MeasurementView valid{};
    valid.temperature_valid = true;
    valid.pressure_valid = true;
    valid.temperature_centi_c = 2345;
    valid.sea_level_pressure_pa = 101325;
    renderer.render(gfx_valid, valid);

    MeasurementView partial = valid;
    partial.pressure_valid = false;
    renderer.render(gfx_partial, partial);

    MeasurementView invalid{};
    invalid.temperature_valid = false;
    invalid.pressure_valid = false;
    renderer.render(gfx_invalid, invalid);

    // Temperature rendering should not depend on pressure validity.
    const auto* a = gfx_valid.get_buffer();
    const auto* b = gfx_partial.get_buffer();
    bool same = true;
    for (size_t i = 0; i < gfx_valid.get_buffer_size(); ++i) {
        if (a[i] != b[i]) {
            same = false;
            break;
        }
    }
    EXPECT_TRUE(same);

    bool differs = false;
    const auto* c = gfx_invalid.get_buffer();
    for (size_t i = 0; i < gfx_partial.get_buffer_size(); ++i) {
        if (b[i] != c[i]) {
            differs = true;
            break;
        }
    }
    EXPECT_TRUE(differs);
}
