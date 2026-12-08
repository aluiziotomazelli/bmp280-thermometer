// components/idf_hals/include/mocks/mock_hal_freertos.hpp
#pragma once

#include "gmock/gmock.h"
#include "interfaces/i_hal_freertos.hpp"

namespace idf_hals {

class MockHalFreertos : public IHalFreertos
{
public:
    MOCK_METHOD(void, task_delay, (TickType_t ticks_to_wait), (override));
    MOCK_METHOD(
        BaseType_t,
        task_create,
        (TaskFunction_t task_code,
         const char* const name,
         configSTACK_DEPTH_TYPE stack_depth,
         void* const parameters,
         UBaseType_t priority,
         TaskHandle_t* const created_task),
        (override));
    MOCK_METHOD(void, task_delete, (TaskHandle_t task_handle), (override));
    MOCK_METHOD(UBaseType_t, task_get_stack_high_water_mark, (TaskHandle_t task_handle), (override));
};

} // namespace idf_hals
