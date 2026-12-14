#include <gtest/gtest.h>

#include "ui_controller.hpp"

TEST(UiControllerTest, StartsDirtyOnTemperatureMode)
{
    UiController controller;
    EXPECT_EQ(controller.mode(), ScreenMode::TEMPERATURE);
    EXPECT_TRUE(controller.is_dirty());
}

TEST(UiControllerTest, ShortPressCyclesModeAndMarksDirty)
{
    UiController controller;
    controller.mark_rendered(0);
    EXPECT_FALSE(controller.is_dirty());

    controller.on_short_press();
    EXPECT_EQ(controller.mode(), ScreenMode::PRESSURE);
    EXPECT_TRUE(controller.is_dirty());

    controller.mark_rendered(100);
    controller.on_short_press();
    EXPECT_EQ(controller.mode(), ScreenMode::COMBINED);
    EXPECT_TRUE(controller.is_dirty());
}

TEST(UiControllerTest, MeasurementMarksDirtyOnlyWhenChanged)
{
    UiController controller;
    controller.mark_rendered(0);

    MeasurementView view{};
    view.temperature_valid = true;
    view.temperature_centi_c = 2345;
    view.pressure_valid = true;
    view.sea_level_pressure_pa = 101325;

    controller.on_measurement(view);
    EXPECT_TRUE(controller.is_dirty());
    EXPECT_EQ(controller.measurement().temperature_centi_c, 2345);

    controller.mark_rendered(10);
    controller.on_measurement(view);
    EXPECT_FALSE(controller.is_dirty());

    view.sea_level_pressure_pa = 101300;
    controller.on_measurement(view);
    EXPECT_TRUE(controller.is_dirty());
}

TEST(UiControllerTest, ShouldRenderRespectsIntervalAndWrap)
{
    UiController controller;
    controller.mark_rendered(100);

    MeasurementView view{};
    view.temperature_valid = true;
    view.temperature_centi_c = 2000;
    view.pressure_valid = true;
    view.sea_level_pressure_pa = 100000;
    controller.on_measurement(view);

    EXPECT_FALSE(controller.should_render(150, 100));
    EXPECT_TRUE(controller.should_render(200, 100));

    controller.mark_rendered(0xFFFFFFF0U);
    controller.on_short_press();
    EXPECT_FALSE(controller.should_render(0xFFFFFFFAU, 20U)); // elapsed 10
    EXPECT_TRUE(controller.should_render(5U, 20U));           // elapsed 21, wrap-safe
}

TEST(UiControllerTest, PartialValidityMarksDirtyIndependently)
{
    UiController controller;
    controller.mark_rendered(0);

    MeasurementView view{};
    view.temperature_valid = true;
    view.temperature_centi_c = 2345;
    view.pressure_valid = false;
    view.sea_level_pressure_pa = 0;

    controller.on_measurement(view);
    EXPECT_TRUE(controller.is_dirty());
    EXPECT_TRUE(controller.measurement().temperature_valid);
    EXPECT_FALSE(controller.measurement().pressure_valid);

    controller.mark_rendered(10);
    view.pressure_valid = true;
    view.sea_level_pressure_pa = 101325;
    controller.on_measurement(view);
    EXPECT_TRUE(controller.is_dirty());
    EXPECT_TRUE(controller.measurement().pressure_valid);

    controller.mark_rendered(20);
    view.temperature_valid = false;
    controller.on_measurement(view);
    EXPECT_TRUE(controller.is_dirty());
    EXPECT_FALSE(controller.measurement().temperature_valid);
}
