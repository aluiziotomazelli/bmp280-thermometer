#include <chrono>
#include <cstdint>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "hal_sys_rom.hpp"
#include "mocks/mock_hal_sys_rom.hpp"

using idf_hals::ISysRomHAL;
using idf_hals::MockSysRomHAL;
using idf_hals::SysRomHAL;

TEST(HalSysRom, DelaysForRequestedTime)
{
    SysRomHAL sys_rom;
    const auto start = std::chrono::steady_clock::now();
    sys_rom.delay_us(1000);
    const auto elapsed =
        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
    EXPECT_GE(elapsed, 500);
}

TEST(MockHalSysRom, ForwardsDelayRequest)
{
    MockSysRomHAL sys_rom;
    EXPECT_CALL(sys_rom, delay_us(42)).Times(1);
    ISysRomHAL& interface = sys_rom;
    interface.delay_us(42);
}
