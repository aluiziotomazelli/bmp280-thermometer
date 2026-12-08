// components/idf_hals/src/hal_gpio.cpp
#include "driver/gpio.h"

#include "hal_gpio.hpp"

namespace idf_hals {

esp_err_t GpioHAL::config_input(int pin, bool pull_up, bool pull_down)
{
    gpio_config_t config = {};
    config.pin_bit_mask = 1ULL << pin;
    config.mode = GPIO_MODE_INPUT;
    config.pull_up_en = pull_up ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE;
    config.pull_down_en = pull_down ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;

    return gpio_config(&config);
}

int GpioHAL::get_level(int pin)
{
    return gpio_get_level(static_cast<gpio_num_t>(pin));
}

esp_err_t GpioHAL::reset_pin(int pin)
{
    return gpio_reset_pin(static_cast<gpio_num_t>(pin));
}

} // namespace idf_hals
