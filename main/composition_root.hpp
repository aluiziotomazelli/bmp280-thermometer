// main/composition_root.hpp
#pragma once

#include <optional>

#include "bmp280_sensor.hpp"
#include "hal_freertos.hpp"
#include "hal_i2c.hpp"
#include "hal_nvs.hpp"
#include "hal_sys_rom.hpp"
#include "hal_timer.hpp"
#include "history_aggregator.hpp"
#include "nvs_history_store.hpp"
#include "thermometer_app.hpp"

class CompositionRoot
{
public:
    CompositionRoot();

    esp_err_t init();
    esp_err_t start();

private:
    static void task_entry(void* arg);
    esp_err_t init_i2c();
    void run();

    idf_hals::HalNvs nvs_;
    history::NvsHistoryStore store_;
    history::HistoryAggregator aggregator_;
    idf_hals::TimerHAL timer_;
    idf_hals::SysRomHAL sys_rom_;
    idf_hals::HalFreertos freertos_;
    idf_hals::I2cHAL i2c_;
    i2c_master_bus_handle_t bus_{nullptr};
    i2c_master_dev_handle_t sensor_device_{nullptr};
    std::optional<bmp280::Bmp280Sensor> sensor_;
    std::optional<thermometer::ThermometerApp> app_;
    TaskHandle_t task_{nullptr};
};
