// components/button_input/src/gpio_button_input.cpp
#include "gpio_button_input.hpp"

namespace button_input {

GpioButtonInput::GpioButtonInput(idf_hals::IGpioHAL& gpio, int pin, bool active_low, ButtonConfig config)
    : gpio_(gpio)
    , pin_(pin)
    , active_low_(active_low)
    , detector_(config)
{
}

esp_err_t GpioButtonInput::init()
{
    if (initialized_) {
        return ESP_OK;
    }

    const esp_err_t err = gpio_.config_input(pin_, active_low_, !active_low_);
    if (err != ESP_OK) {
        return err;
    }

    initialized_ = true;
    return ESP_OK;
}

ButtonEvent GpioButtonInput::poll(uint32_t now_ms)
{
    if (!initialized_) {
        return ButtonEvent::NONE;
    }

    return detector_.update(read_pressed(), now_ms);
}

bool GpioButtonInput::read_pressed()
{
    const int level = gpio_.get_level(pin_);
    return active_low_ ? (level == 0) : (level == 1);
}

} // namespace button_input
