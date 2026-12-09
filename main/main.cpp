// main/main.cpp
#include "bmp280_compensator.hpp"
#include "hal_freertos.hpp"
#include "hal_gpio.hpp"
#include "hal_i2c.hpp"
#include "hal_sys_rom.hpp"
#include "hal_timer.hpp"

extern "C" void app_main(void)
{
    // Validation-only app: instantiate every concrete HAL so the linker
    // resolves its target implementation. No hardware access is performed.
    idf_hals::TimerHAL timer;
    idf_hals::SysRomHAL sys_rom;
    idf_hals::HalFreertos freertos;
    idf_hals::I2cHAL i2c;
    idf_hals::GpioHAL gpio;

    volatile auto timer_ref = &idf_hals::TimerHAL::get_time_us;
    volatile auto sys_rom_ref = &idf_hals::SysRomHAL::delay_us;
    volatile auto freertos_ref = &idf_hals::HalFreertos::task_delay;
    volatile auto i2c_ref = &idf_hals::I2cHAL::new_master_bus;
    volatile auto gpio_ref = &idf_hals::GpioHAL::config_input;
    volatile auto compensator_ref = &bmp280::Bmp280Compensator::temperature_centi_c;

    (void)timer;
    (void)sys_rom;
    (void)freertos;
    (void)i2c;
    (void)gpio;
    (void)timer_ref;
    (void)sys_rom_ref;
    (void)freertos_ref;
    (void)i2c_ref;
    (void)gpio_ref;
    (void)compensator_ref;
}
