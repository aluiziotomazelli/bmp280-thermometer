#include <atomic>
#include <cstdint>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "hal_freertos.hpp"
#include "mocks/mock_hal_freertos.hpp"

using idf_hals::HalFreertos;
using idf_hals::IHalFreertos;
using idf_hals::MockHalFreertos;
using ::testing::_;
using ::testing::Return;

namespace {

std::atomic<uint32_t> task_counter{0};

void counting_task(void*)
{
    while (true) {
        task_counter.fetch_add(1, std::memory_order_relaxed);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

} // namespace

class HalFreertosTest : public ::testing::Test
{
protected:
    HalFreertos rtos_;
    TaskHandle_t task_handle_ = nullptr;

    void TearDown() override
    {
        if (task_handle_ != nullptr) {
            rtos_.task_delete(task_handle_);
            task_handle_ = nullptr;
        }
    }
};

TEST_F(HalFreertosTest, CreatesTaskAndReportsStackUsage)
{
    task_counter.store(0, std::memory_order_relaxed);

    ASSERT_EQ(rtos_.task_create(counting_task, "counting_task", 4096, nullptr, 5, &task_handle_), pdPASS);
    rtos_.task_delay(pdMS_TO_TICKS(50));

    EXPECT_GT(task_counter.load(std::memory_order_relaxed), 0U);
    EXPECT_GT(rtos_.task_get_stack_high_water_mark(task_handle_), 0U);
}

TEST(MockHalFreertos, ForwardsCalls)
{
    MockHalFreertos rtos;
    EXPECT_CALL(rtos, task_delay(10)).Times(1);
    EXPECT_CALL(rtos, task_create(_, _, _, _, _, _)).WillOnce(Return(pdPASS));
    EXPECT_CALL(rtos, task_get_stack_high_water_mark(_)).WillOnce(Return(100));
    EXPECT_CALL(rtos, task_delete(_)).Times(1);

    IHalFreertos& interface = rtos;
    interface.task_delay(10);

    TaskHandle_t handle = nullptr;
    EXPECT_EQ(interface.task_create(nullptr, "mock_task", 1024, nullptr, 1, &handle), pdPASS);
    EXPECT_EQ(interface.task_get_stack_high_water_mark(nullptr), 100);
    interface.task_delete(nullptr);
}
