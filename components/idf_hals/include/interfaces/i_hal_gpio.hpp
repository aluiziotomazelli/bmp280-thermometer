// components/idf_hals/include/interfaces/i_hal_gpio.hpp
#pragma once

#include "esp_err.h"

namespace idf_hals {

/**
 * @file i_hal_gpio.hpp
 * @brief Interface for GPIO hardware abstraction.
 */

/**
 * @interface IGpioHAL
 * @brief Interface for GPIO hardware abstraction.
 */
class IGpioHAL
{
public:
    virtual ~IGpioHAL() = default;

    /** @copydoc gpio_config() */
    virtual esp_err_t config_input(int pin, bool pull_up, bool pull_down) = 0;

    /** @copydoc gpio_get_level() */
    virtual int get_level(int pin) = 0;

    /** @copydoc gpio_reset_pin() */
    virtual esp_err_t reset_pin(int pin) = 0;
};

} // namespace idf_hals
