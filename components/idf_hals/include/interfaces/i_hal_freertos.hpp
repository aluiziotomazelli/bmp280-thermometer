// components/idf_hals/include/interfaces/i_hal_freertos.hpp
#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace idf_hals {

/**
 * @file i_hal_freertos.hpp
 * @brief Interface for FreeRTOS task services.
 */

/**
 * @interface IHalFreertos
 * @brief Interface for FreeRTOS task services.
 */
class IHalFreertos
{
public:
    virtual ~IHalFreertos() = default;

    /** @copydoc vTaskDelay() */
    virtual void task_delay(TickType_t ticks_to_wait) = 0;

    /** @copydoc xTaskCreate() */
    virtual BaseType_t task_create(
        TaskFunction_t task_code,
        const char* const name,
        configSTACK_DEPTH_TYPE stack_depth,
        void* const parameters,
        UBaseType_t priority,
        TaskHandle_t* const created_task) = 0;

    /** @copydoc vTaskDelete() */
    virtual void task_delete(TaskHandle_t task_handle) = 0;

    /** @copydoc uxTaskGetStackHighWaterMark() */
    virtual UBaseType_t task_get_stack_high_water_mark(TaskHandle_t task_handle) = 0;
};

} // namespace idf_hals
