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
    view.valid = true;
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
    view.valid = false;

    renderer.render(gfx, view);

    EXPECT_TRUE(buffer_has_pixels(gfx));
}
