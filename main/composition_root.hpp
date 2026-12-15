// main/composition_root.hpp
#pragma once

#include <optional>

#include "bmp280_sensor.hpp"
#include "button_click_detector.hpp"
#include "combined_screen_renderer.hpp"
#include "framebuffer_graphics_context.hpp"
#include "gpio_button_input.hpp"
#include "hal_freertos.hpp"
#include "hal_gpio.hpp"
#include "hal_i2c.hpp"
#include "hal_nvs.hpp"
#include "hal_sys_rom.hpp"
#include "hal_timer.hpp"
#include "hal_display_ssd1306.hpp"
#include "history_aggregator.hpp"
#include "nvs_history_store.hpp"
#include "pressure_reducer.hpp"
#include "pressure_screen_renderer.hpp"
#include "screen_presenter.hpp"
#include "temperature_screen_renderer.hpp"
#include "thermometer_app.hpp"
#include "ui_controller.hpp"

class CompositionRoot
{
public:
    CompositionRoot();

    esp_err_t init();
    esp_err_t start();

private:
    static void task_entry(void* arg);
    esp_err_t init_i2c();
    esp_err_t init_display();
    esp_err_t init_button();
    void run();
    void handle_button(uint32_t now_ms);
    void update_measurement_view();
    void render_if_needed(uint32_t now_ms);

    idf_hals::HalNvs nvs_;
    history::NvsHistoryStore store_;
    history::HistoryAggregator aggregator_;
    idf_hals::TimerHAL timer_;
    idf_hals::SysRomHAL sys_rom_;
    idf_hals::HalFreertos freertos_;
    idf_hals::I2cHAL i2c_;
    idf_hals::GpioHAL gpio_;
    i2c_master_bus_handle_t bus_{nullptr};
    i2c_master_dev_handle_t sensor_device_{nullptr};
    std::optional<bmp280::Bmp280Sensor> sensor_;
    std::optional<thermometer::ThermometerApp> app_;
    thermometer::PressureReducer pressure_reducer_;
    HalDisplaySsd1306 display_;
    FramebufferGraphicsContext gfx_;
    TemperatureScreenRenderer temperature_renderer_;
    PressureScreenRenderer pressure_renderer_;
    CombinedScreenRenderer combined_renderer_;
    ScreenPresenter presenter_;
    UiController ui_controller_;
    button_input::GpioButtonInput button_input_;
    TaskHandle_t task_{nullptr};
};
