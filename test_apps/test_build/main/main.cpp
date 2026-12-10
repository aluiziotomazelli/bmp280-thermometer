// test_apps/test_build/main/main.cpp
#include <memory>

#include "bmp280_calibration.hpp"
#include "bmp280_compensator.hpp"
#include "bmp280_sensor.hpp"
#include "bmp280_types.hpp"
#include "hal_freertos.hpp"
#include "hal_gpio.hpp"
#include "hal_i2c.hpp"
#include "hal_nvs.hpp"
#include "hal_sys_rom.hpp"
#include "hal_timer.hpp"
#include "history_aggregator.hpp"
#include "nvs_history_store.hpp"
#include "pressure_reducer.hpp"
#include "thermometer_app.hpp"

extern "C" void app_main(void)
{
    // Build-only app: instantiate public classes so the target build resolves
    // symbols and clangd gets a full compile_commands.json for the workspace.
    idf_hals::GpioHAL gpio;
    idf_hals::I2cHAL i2c;
    idf_hals::TimerHAL timer;
    idf_hals::SysRomHAL sys_rom;
    idf_hals::HalFreertos freertos;
    idf_hals::HalNvs nvs;

    bmp280::Bmp280Calibration calibration;
    bmp280::Bmp280Config config{};
    bmp280::Bmp280Sensor sensor(i2c, sys_rom, nullptr, config);

    history::NvsHistoryStore store(nvs);
    history::HistoryAggregator aggregator(&store);
    thermometer::PressureReducer reducer(0);
    thermometer::ThermometerApp app(sensor, aggregator);

    volatile auto parse_ref = &bmp280::Bmp280Calibration::parse;
    volatile auto temp_ref = &bmp280::Bmp280Compensator::temperature_centi_c;
    volatile auto add_ref = &history::HistoryAggregator::add;
    volatile auto reduce_ref = &thermometer::PressureReducer::to_sea_level_pa;
    volatile auto run_ref = &thermometer::ThermometerApp::run_once;

    (void)gpio;
    (void)i2c;
    (void)timer;
    (void)sys_rom;
    (void)freertos;
    (void)nvs;
    (void)calibration;
    (void)config;
    (void)sensor;
    (void)store;
    (void)aggregator;
    (void)reducer;
    (void)app;
    (void)parse_ref;
    (void)temp_ref;
    (void)add_ref;
    (void)reduce_ref;
    (void)run_ref;
}
