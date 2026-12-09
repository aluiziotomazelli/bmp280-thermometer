// components/bmp280/test_apps/test_build/main/main.cpp
#include "bmp280_calibration.hpp"
#include "bmp280_compensator.hpp"
#include "bmp280_sensor.hpp"
#include "bmp280_types.hpp"
#include "hal_i2c.hpp"
#include "hal_sys_rom.hpp"

extern "C" void app_main(void)
{
    // Build-only app: instantiate every public class so the linker resolves
    // the target implementation. No hardware access or business logic runs.
    idf_hals::I2cHAL i2c;
    idf_hals::SysRomHAL delay;
    i2c_master_dev_handle_t device = nullptr;
    bmp280::Bmp280Config config{};
    bmp280::Bmp280Calibration calibration;
    bmp280::Bmp280Sensor sensor(i2c, delay, device, config);

    volatile auto parse_ref = &bmp280::Bmp280Calibration::parse;
    volatile auto valid_ref = &bmp280::Bmp280Calibration::is_valid;
    volatile auto temperature_ref = &bmp280::Bmp280Compensator::temperature_centi_c;
    volatile auto pressure_ref = &bmp280::Bmp280Compensator::pressure_q24_8_pa;
    volatile auto to_pa_ref = &bmp280::Bmp280Compensator::q24_8_to_pa;
    volatile auto init_ref = &bmp280::Bmp280Sensor::init;
    volatile auto read_ref = &bmp280::Bmp280Sensor::read;

    (void)i2c;
    (void)delay;
    (void)device;
    (void)config;
    (void)calibration;
    (void)sensor;
    (void)parse_ref;
    (void)valid_ref;
    (void)temperature_ref;
    (void)pressure_ref;
    (void)to_pa_ref;
    (void)init_ref;
    (void)read_ref;
}
