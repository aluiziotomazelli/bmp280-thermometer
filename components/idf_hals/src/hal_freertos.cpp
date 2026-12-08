// components/idf_hals/src/hal_freertos.cpp
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "hal_freertos.hpp"

namespace idf_hals {

void HalFreertos::task_delay(TickType_t ticks_to_wait)
{
    vTaskDelay(ticks_to_wait);
}

BaseType_t HalFreertos::task_create(
    TaskFunction_t task_code,
    const char* const name,
    configSTACK_DEPTH_TYPE stack_depth,
    void* const parameters,
    UBaseType_t priority,
    TaskHandle_t* const created_task)
{
    return xTaskCreate(task_code, name, stack_depth, parameters, priority, created_task);
}

void HalFreertos::task_delete(TaskHandle_t task_handle)
{
    vTaskDelete(task_handle);
}

UBaseType_t HalFreertos::task_get_stack_high_water_mark(TaskHandle_t task_handle)
{
    return uxTaskGetStackHighWaterMark(task_handle);
}

} // namespace idf_hals
