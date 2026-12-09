// main/composition_root.cpp
#include "composition_root.hpp"

#include "esp_log.h"

namespace {

constexpr const char* kTag = "composition";
constexpr int kI2cSdaGpio = 8;
constexpr int kI2cSclGpio = 9;
constexpr uint32_t kI2cSpeedHz = 400000;
constexpr uint16_t kBmp280Address = 0x76;
constexpr uint32_t kTaskStackBytes = 4096;
constexpr UBaseType_t kTaskPriority = 5;
constexpr uint32_t kLoopPeriodMs = 20;

} // namespace

CompositionRoot::CompositionRoot()
    : store_(nvs_)
    , aggregator_(&store_)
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

    sensor_.emplace(i2c_, sys_rom_, sensor_device_);
    err = sensor_->init();
    if (err != ESP_OK) {
        ESP_LOGE(kTag, "bmp280 init failed: %s", esp_err_to_name(err));
        return err;
    }

    app_.emplace(*sensor_, aggregator_);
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

void CompositionRoot::task_entry(void* arg)
{
    static_cast<CompositionRoot*>(arg)->run();
}

void CompositionRoot::run()
{
    while (true) {
        if (app_.has_value()) {
            const uint64_t now_ms = static_cast<uint64_t>(timer_.get_time_us()) / 1000ULL;
            app_->run_once(now_ms);
        }
        freertos_.task_delay(pdMS_TO_TICKS(kLoopPeriodMs));
    }
}
