#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "framebuffer_graphics_context.hpp"
#include "mocks/mock_hal_display.hpp"
#include "mocks/mock_screen_renderer.hpp"
#include "screen_presenter.hpp"

using ::testing::_;
using ::testing::NiceMock;
using ::testing::Ref;
using ::testing::Return;

TEST(ScreenPresenterTest, PresentClearsRendersAndFlushes)
{
    NiceMock<MockHalDisplay> display;
    FramebufferGraphicsContext gfx(display);
    MockScreenRenderer temp_renderer;
    MockScreenRenderer pressure_renderer;
    MockScreenRenderer combined_renderer;
    ScreenPresenter presenter(gfx, temp_renderer, pressure_renderer, combined_renderer);

    MeasurementView view{};
    view.temperature_valid = true;
    view.pressure_valid = true;
    view.temperature_centi_c = 2345;
    view.sea_level_pressure_pa = 101325;

    EXPECT_CALL(temp_renderer, render(Ref(gfx), _)).Times(1);
    EXPECT_CALL(pressure_renderer, render(_, _)).Times(0);
    EXPECT_CALL(combined_renderer, render(_, _)).Times(0);
    EXPECT_CALL(display, flush_buffer(_, gfx.get_buffer_size())).WillOnce(Return(ESP_OK));

    EXPECT_EQ(presenter.present(ScreenMode::TEMPERATURE, view), ESP_OK);
}

TEST(ScreenPresenterTest, PresentSelectsRendererByMode)
{
    NiceMock<MockHalDisplay> display;
    FramebufferGraphicsContext gfx(display);
    MockScreenRenderer temp_renderer;
    MockScreenRenderer pressure_renderer;
    MockScreenRenderer combined_renderer;
    ScreenPresenter presenter(gfx, temp_renderer, pressure_renderer, combined_renderer);
    MeasurementView view{};

    EXPECT_CALL(temp_renderer, render(_, _)).Times(0);
    EXPECT_CALL(pressure_renderer, render(Ref(gfx), _)).Times(1);
    EXPECT_CALL(combined_renderer, render(_, _)).Times(0);
    EXPECT_CALL(display, flush_buffer(_, _)).WillOnce(Return(ESP_OK));
    EXPECT_EQ(presenter.present(ScreenMode::PRESSURE, view), ESP_OK);
}

TEST(ScreenPresenterTest, PresentPropagatesFlushError)
{
    NiceMock<MockHalDisplay> display;
    FramebufferGraphicsContext gfx(display);
    MockScreenRenderer temp_renderer;
    MockScreenRenderer pressure_renderer;
    MockScreenRenderer combined_renderer;
    ScreenPresenter presenter(gfx, temp_renderer, pressure_renderer, combined_renderer);
    MeasurementView view{};

    EXPECT_CALL(combined_renderer, render(_, _)).Times(1);
    EXPECT_CALL(display, flush_buffer(_, _)).WillOnce(Return(ESP_FAIL));
    EXPECT_EQ(presenter.present(ScreenMode::COMBINED, view), ESP_FAIL);
}

TEST(ScreenPresenterTest, InvalidModeFallsBackToTemperatureRenderer)
{
    NiceMock<MockHalDisplay> display;
    FramebufferGraphicsContext gfx(display);
    MockScreenRenderer temp_renderer;
    MockScreenRenderer pressure_renderer;
    MockScreenRenderer combined_renderer;
    ScreenPresenter presenter(gfx, temp_renderer, pressure_renderer, combined_renderer);
    MeasurementView view{};

    EXPECT_CALL(temp_renderer, render(_, _)).Times(1);
    EXPECT_CALL(pressure_renderer, render(_, _)).Times(0);
    EXPECT_CALL(combined_renderer, render(_, _)).Times(0);
    EXPECT_CALL(display, flush_buffer(_, _)).WillOnce(Return(ESP_OK));

    const auto invalid = static_cast<ScreenMode>(99);
    EXPECT_EQ(presenter.present(invalid, view), ESP_OK);
}
