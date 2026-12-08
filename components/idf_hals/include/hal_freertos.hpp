// components/idf_hals/include/hal_freertos.hpp
#pragma once

#include "interfaces/i_hal_freertos.hpp"

namespace idf_hals {

/**
 * @file hal_freertos.hpp
 * @brief Thin wrapper for FreeRTOS task functions.
 */
class HalFreertos : public IHalFreertos
{
public:
    /** @copydoc IHalFreertos::task_delay() */
    void task_delay(TickType_t ticks_to_wait) override;

    /** @copydoc IHalFreertos::task_create() */
    BaseType_t task_create(
        TaskFunction_t task_code,
        const char* const name,
        configSTACK_DEPTH_TYPE stack_depth,
        void* const parameters,
        UBaseType_t priority,
        TaskHandle_t* const created_task) override;

    /** @copydoc IHalFreertos::task_delete() */
    void task_delete(TaskHandle_t task_handle) override;

    /** @copydoc IHalFreertos::task_get_stack_high_water_mark() */
    UBaseType_t task_get_stack_high_water_mark(TaskHandle_t task_handle) override;
};

} // namespace idf_hals
