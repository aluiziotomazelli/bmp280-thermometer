// components/button_input/include/gpio_button_input.hpp
#pragma once

#include "button_click_detector.hpp"
#include "button_config.hpp"
#include "interfaces/i_button_input.hpp"
#include "interfaces/i_hal_gpio.hpp"

namespace button_input {

class GpioButtonInput : public IButtonInput
{
public:
    GpioButtonInput(idf_hals::IGpioHAL& gpio, int pin, bool active_low, ButtonConfig config = ButtonConfig{});

    esp_err_t init() override;
    ButtonEvent poll(uint32_t now_ms) override;

private:
    bool read_pressed();

    idf_hals::IGpioHAL& gpio_;
    int pin_;
    bool active_low_;
    ButtonClickDetector detector_;
    bool initialized_{false};
};

} // namespace button_input
