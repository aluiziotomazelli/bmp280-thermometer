#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "combined_screen_renderer.hpp"
#include "framebuffer_graphics_context.hpp"
#include "mocks/mock_hal_display.hpp"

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

bool buffers_differ(const FramebufferGraphicsContext& a, const FramebufferGraphicsContext& b)
{
    if (a.get_buffer_size() != b.get_buffer_size()) {
        return true;
    }
    const uint8_t* ba = a.get_buffer();
    const uint8_t* bb = b.get_buffer();
    for (size_t i = 0; i < a.get_buffer_size(); ++i) {
        if (ba[i] != bb[i]) {
            return true;
        }
    }
    return false;
}

} // namespace

TEST(CombinedScreenRendererTest, RendersTemperatureAndPressure)
{
    NiceMock<MockHalDisplay> display;
    FramebufferGraphicsContext gfx(display);
    CombinedScreenRenderer renderer;

    MeasurementView view{};
    view.temperature_valid = true;
    view.pressure_valid = true;
    view.temperature_centi_c = 2345;
    view.sea_level_pressure_pa = 101325;

    renderer.render(gfx, view);

    EXPECT_TRUE(buffer_has_pixels(gfx));
}

TEST(CombinedScreenRendererTest, RendersInvalidPlaceholders)
{
    NiceMock<MockHalDisplay> display;
    FramebufferGraphicsContext gfx(display);
    CombinedScreenRenderer renderer;

    MeasurementView view{};
    view.temperature_valid = false;
    view.pressure_valid = false;

    renderer.render(gfx, view);

    EXPECT_TRUE(buffer_has_pixels(gfx));
}

TEST(CombinedScreenRendererTest, RendersTemperatureWhenPressureInvalid)
{
    NiceMock<MockHalDisplay> display;
    FramebufferGraphicsContext gfx_both(display);
    FramebufferGraphicsContext gfx_partial(display);
    FramebufferGraphicsContext gfx_none(display);
    CombinedScreenRenderer renderer;

    MeasurementView both{};
    both.temperature_valid = true;
    both.pressure_valid = true;
    both.temperature_centi_c = 2345;
    both.sea_level_pressure_pa = 101325;
    renderer.render(gfx_both, both);

    MeasurementView partial = both;
    partial.pressure_valid = false;
    renderer.render(gfx_partial, partial);

    MeasurementView none{};
    none.temperature_valid = false;
    none.pressure_valid = false;
    renderer.render(gfx_none, none);

    EXPECT_TRUE(buffers_differ(gfx_partial, gfx_both));
    EXPECT_TRUE(buffers_differ(gfx_partial, gfx_none));
}

TEST(CombinedScreenRendererTest, RendersPressureWhenTemperatureInvalid)
{
    NiceMock<MockHalDisplay> display;
    FramebufferGraphicsContext gfx_both(display);
    FramebufferGraphicsContext gfx_partial(display);
    FramebufferGraphicsContext gfx_none(display);
    CombinedScreenRenderer renderer;

    MeasurementView both{};
    both.temperature_valid = true;
    both.pressure_valid = true;
    both.temperature_centi_c = 2345;
    both.sea_level_pressure_pa = 101325;
    renderer.render(gfx_both, both);

    MeasurementView partial = both;
    partial.temperature_valid = false;
    renderer.render(gfx_partial, partial);

    MeasurementView none{};
    none.temperature_valid = false;
    none.pressure_valid = false;
    renderer.render(gfx_none, none);

    EXPECT_TRUE(buffers_differ(gfx_partial, gfx_both));
    EXPECT_TRUE(buffers_differ(gfx_partial, gfx_none));
}
