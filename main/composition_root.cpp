// main/composition_root.cpp
#include "composition_root.hpp"

#include "esp_log.h"

namespace {

constexpr const char* kTag = "composition";
constexpr int kI2cSdaGpio = 8;
constexpr int kI2cSclGpio = 9;
constexpr uint32_t kI2cSpeedHz = 400000;
constexpr uint16_t kBmp280Address = 0x76;
constexpr uint8_t kDisplayAddress = 0x3C;
constexpr int kButtonGpio = 10;
constexpr int32_t kAltitudeMeters = 0;
constexpr uint32_t kTaskStackBytes = 4096;
constexpr UBaseType_t kTaskPriority = 5;
constexpr uint32_t kLoopPeriodMs = 20;
constexpr uint32_t kRenderMinIntervalMs = 250;

Ssd1306Config make_display_config(i2c_master_bus_handle_t bus)
{
    Ssd1306Config config{};
    config.i2c_bus = bus;
    config.i2c_address = kDisplayAddress;
    config.width = 128;
    config.height = 64;
    config.rst_gpio = -1;
    config.i2c_clk_speed_hz = kI2cSpeedHz;
    return config;
}

} // namespace

CompositionRoot::CompositionRoot()
    : store_(nvs_)
    , aggregator_(&store_)
    , pressure_reducer_(kAltitudeMeters)
    , display_(make_display_config(nullptr))
    , gfx_(display_)
    , presenter_(gfx_, temperature_renderer_, pressure_renderer_, combined_renderer_)
    , button_input_(gpio_, kButtonGpio, true)
{
}

esp_err_t CompositionRoot::init()
{
    esp_err_t err = store_.load(aggregator_);
    if (err != ESP_OK) {
        ESP_LOGE(kTag, "history load failed: %s", esp_err_to_name(err));
        return err;
    }

    err = init_i2c();
    if (err != ESP_OK) {
        return err;
    }

    err = init_display();
    if (err != ESP_OK) {
        return err;
    }

    err = init_button();
    if (err != ESP_OK) {
        return err;
    }

    sensor_.emplace(i2c_, sys_rom_, sensor_device_);
    err = sensor_->init();
    if (err != ESP_OK) {
        ESP_LOGE(kTag, "bmp280 init failed: %s", esp_err_to_name(err));
        return err;
    }

    app_.emplace(*sensor_, aggregator_);
    render_if_needed(static_cast<uint32_t>(timer_.get_time_us() / 1000ULL));
    return ESP_OK;
}

esp_err_t CompositionRoot::start()
{
    const BaseType_t created = freertos_.task_create(
        &CompositionRoot::task_entry, "thermometer", kTaskStackBytes, this, kTaskPriority, &task_);
    if (created != pdPASS) {
        ESP_LOGE(kTag, "task creation failed");
        return ESP_FAIL;
    }
    return ESP_OK;
}

esp_err_t CompositionRoot::init_i2c()
{
    i2c_master_bus_config_t bus_config{};
    bus_config.i2c_port = I2C_NUM_0;
    bus_config.sda_io_num = static_cast<gpio_num_t>(kI2cSdaGpio);
    bus_config.scl_io_num = static_cast<gpio_num_t>(kI2cSclGpio);
    bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_config.glitch_ignore_cnt = 7;
    bus_config.flags.enable_internal_pullup = 1;

    esp_err_t err = i2c_.new_master_bus(&bus_config, &bus_);
    if (err != ESP_OK) {
        ESP_LOGE(kTag, "i2c bus init failed: %s", esp_err_to_name(err));
        return err;
    }

    i2c_device_config_t device_config{};
    device_config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    device_config.device_address = kBmp280Address;
    device_config.scl_speed_hz = kI2cSpeedHz;

    err = i2c_.master_bus_add_device(bus_, &device_config, &sensor_device_);
    if (err != ESP_OK) {
        ESP_LOGE(kTag, "bmp280 device add failed: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t CompositionRoot::init_display()
{
    display_ = HalDisplaySsd1306(make_display_config(bus_));
    const esp_err_t err = display_.init();
    if (err != ESP_OK) {
        ESP_LOGE(kTag, "display init failed: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t CompositionRoot::init_button()
{
    const esp_err_t err = button_input_.init();
    if (err != ESP_OK) {
        ESP_LOGE(kTag, "button init failed: %s", esp_err_to_name(err));
    }
    return err;
}

void CompositionRoot::task_entry(void* arg)
{
    static_cast<CompositionRoot*>(arg)->run();
}

void CompositionRoot::run()
{
    while (true) {
        const uint32_t now_ms = static_cast<uint32_t>(timer_.get_time_us() / 1000ULL);
        handle_button(now_ms);

        if (app_.has_value()) {
            app_->run_once(now_ms);
            update_measurement_view();
        }

        render_if_needed(now_ms);
        freertos_.task_delay(pdMS_TO_TICKS(kLoopPeriodMs));
    }
}

void CompositionRoot::handle_button(uint32_t now_ms)
{
    const button_input::ButtonEvent event = button_input_.poll(now_ms);
    if (event == button_input::ButtonEvent::SHORT_PRESS) {
        ui_controller_.on_short_press();
    }
}

void CompositionRoot::update_measurement_view()
{
    if (!app_.has_value() || !app_->has_valid_sample()) {
        return;
    }

    const bmp280::Bmp280Sample& sample = app_->last_sample();
    MeasurementView view{};
    view.temperature_valid = true;
    view.temperature_centi_c = sample.temperature_centi_c;

    int32_t sea_level_pa = 0;
    const esp_err_t err =
        pressure_reducer_.to_sea_level_pa(sample.pressure_pa, sample.temperature_centi_c, sea_level_pa);
    if (err == ESP_OK) {
        view.pressure_valid = true;
        view.sea_level_pressure_pa = sea_level_pa;
    }
    else {
        // Keep station sample in history/domain; only pressure display is unavailable.
        ESP_LOGW(kTag, "pressure conversion failed: %s", esp_err_to_name(err));
    }

    ui_controller_.on_measurement(view);
}

void CompositionRoot::render_if_needed(uint32_t now_ms)
{
    if (!ui_controller_.should_render(now_ms, kRenderMinIntervalMs)) {
        return;
    }

    const esp_err_t err = presenter_.present(ui_controller_.mode(), ui_controller_.measurement());
    if (err == ESP_OK) {
        ui_controller_.mark_rendered(now_ms);
        return;
    }

    ESP_LOGW(kTag, "display render failed: %s", esp_err_to_name(err));
}
