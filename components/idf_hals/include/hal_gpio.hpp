// components/idf_hals/include/hal_gpio.hpp
#pragma once

#include "interfaces/i_hal_gpio.hpp"

namespace idf_hals {

/**
 * @file hal_gpio.hpp
 * @brief Thin wrapper for ESP-IDF GPIO functions.
 */
class GpioHAL : public IGpioHAL
{
public:
    /** @copydoc IGpioHAL::config_input() */
    esp_err_t config_input(int pin, bool pull_up, bool pull_down) override;

    /** @copydoc IGpioHAL::get_level() */
    int get_level(int pin) override;

    /** @copydoc IGpioHAL::reset_pin() */
    esp_err_t reset_pin(int pin) override;
};

} // namespace idf_hals
