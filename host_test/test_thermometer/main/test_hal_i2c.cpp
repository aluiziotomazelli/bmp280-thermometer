#include <cstdint>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "hal_i2c.hpp"
#include "interfaces/i_hal_i2c.hpp"
#include "mocks/mock_hal_i2c.hpp"

using idf_hals::I2cHAL;
using idf_hals::II2cHAL;
using idf_hals::MockI2cHAL;
using ::testing::_;
using ::testing::Return;

TEST(HalI2c, ReturnsNotSupportedOnLinux)
{
    I2cHAL i2c;
    i2c_master_bus_handle_t bus = nullptr;
    i2c_master_dev_handle_t dev = nullptr;
    uint8_t tx[1] = {0};
    uint8_t rx[1] = {0};

    EXPECT_EQ(i2c.new_master_bus(nullptr, &bus), ESP_ERR_NOT_SUPPORTED);
    EXPECT_EQ(i2c.master_bus_add_device(bus, nullptr, &dev), ESP_ERR_NOT_SUPPORTED);
    EXPECT_EQ(i2c.master_probe(bus, 0x76, 100), ESP_ERR_NOT_SUPPORTED);
    EXPECT_EQ(i2c.master_bus_reset(bus), ESP_ERR_NOT_SUPPORTED);
    EXPECT_EQ(i2c.master_transmit(dev, tx, sizeof(tx), 100), ESP_ERR_NOT_SUPPORTED);
    EXPECT_EQ(i2c.master_transmit_receive(dev, tx, sizeof(tx), rx, sizeof(rx), 100), ESP_ERR_NOT_SUPPORTED);
    EXPECT_EQ(i2c.master_bus_rm_device(dev), ESP_ERR_NOT_SUPPORTED);
    EXPECT_EQ(i2c.del_master_bus(bus), ESP_ERR_NOT_SUPPORTED);
}

TEST(MockHalI2c, ForwardsCalls)
{
    MockI2cHAL i2c;
    i2c_master_bus_handle_t bus = nullptr;
    i2c_master_dev_handle_t dev = nullptr;
    uint8_t tx[2] = {0x01, 0x02};
    uint8_t rx[2] = {0};

    EXPECT_CALL(i2c, new_master_bus(_, _)).WillOnce(Return(ESP_OK));
    EXPECT_CALL(i2c, master_bus_add_device(_, _, _)).WillOnce(Return(ESP_OK));
    EXPECT_CALL(i2c, master_probe(_, 0x76, 100)).WillOnce(Return(ESP_OK));
    EXPECT_CALL(i2c, master_bus_reset(_)).WillOnce(Return(ESP_OK));
    EXPECT_CALL(i2c, master_transmit(_, _, 2, 100)).WillOnce(Return(ESP_OK));
    EXPECT_CALL(i2c, master_transmit_receive(_, _, 1, _, 2, 100)).WillOnce(Return(ESP_OK));
    EXPECT_CALL(i2c, master_bus_rm_device(_)).WillOnce(Return(ESP_OK));
    EXPECT_CALL(i2c, del_master_bus(_)).WillOnce(Return(ESP_OK));

    II2cHAL& interface = i2c;
    EXPECT_EQ(interface.new_master_bus(nullptr, &bus), ESP_OK);
    EXPECT_EQ(interface.master_bus_add_device(bus, nullptr, &dev), ESP_OK);
    EXPECT_EQ(interface.master_probe(bus, 0x76, 100), ESP_OK);
    EXPECT_EQ(interface.master_bus_reset(bus), ESP_OK);
    EXPECT_EQ(interface.master_transmit(dev, tx, 2, 100), ESP_OK);
    EXPECT_EQ(interface.master_transmit_receive(dev, tx, 1, rx, 2, 100), ESP_OK);
    EXPECT_EQ(interface.master_bus_rm_device(dev), ESP_OK);
    EXPECT_EQ(interface.del_master_bus(bus), ESP_OK);
}
