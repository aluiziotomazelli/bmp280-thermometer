#include <cstdint>
#include <cstring>
#include <memory>
#include <utility>
#include <vector>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "bmp280_register_map.hpp"
#include "bmp280_sensor.hpp"
#include "bmp280_types.hpp"
#include "interfaces/i_hal_i2c.hpp"
#include "mocks/mock_hal_i2c.hpp"
#include "mocks/mock_hal_sys_rom.hpp"

using ::testing::_;
using ::testing::ElementsAre;
using ::testing::Invoke;
using ::testing::NiceMock;

namespace {

using RegisterWrite = std::pair<uint8_t, uint8_t>;

constexpr uint8_t kGoldenCalibration[bmp280::reg::CALIBRATION_LENGTH] = {
    0x70, 0x6B, 0x43, 0x67, 0x18, 0xFC, 0x7D, 0x8E, 0x43, 0xD6, 0xD0, 0x0B,
    0x27, 0x0B, 0x8C, 0x00, 0xF9, 0xFF, 0x8C, 0x3C, 0xF8, 0xC6, 0x70, 0x17,
};

constexpr uint8_t kDataBytes[bmp280::reg::RAW_DATA_LENGTH] = {
    0x65,
    0x5A,
    0xC0,
    0x7E,
    0xED,
    0x00,
};

} // namespace

class Bmp280SensorTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        std::memcpy(calibration_, kGoldenCalibration, sizeof(calibration_));
        sensor_ = std::make_unique<bmp280::Bmp280Sensor>(i2c_, delay_, device_, config_);

        ON_CALL(i2c_, master_transmit_receive(_, _, _, _, _, _))
            .WillByDefault(Invoke([this](
                                      i2c_master_dev_handle_t,
                                      const uint8_t* write_buffer,
                                      size_t write_size,
                                      uint8_t* read_buffer,
                                      size_t read_size,
                                      int) {
                ++read_count_;
                if (write_buffer == nullptr || write_size != 1) {
                    return ESP_ERR_INVALID_ARG;
                }

                const uint8_t register_address = write_buffer[0];
                if (register_address == bmp280::reg::CHIP_ID && read_size == 1) {
                    if (chip_id_error_) {
                        return ESP_ERR_TIMEOUT;
                    }
                    read_buffer[0] = chip_id_;
                    return ESP_OK;
                }
                if (register_address == bmp280::reg::CALIBRATION && read_size == bmp280::reg::CALIBRATION_LENGTH) {
                    std::memcpy(read_buffer, calibration_, sizeof(calibration_));
                    return ESP_OK;
                }
                if (register_address == bmp280::reg::DATA && read_size == bmp280::reg::RAW_DATA_LENGTH) {
                    if (data_error_) {
                        return ESP_ERR_TIMEOUT;
                    }
                    std::memcpy(read_buffer, kDataBytes, sizeof(kDataBytes));
                    return ESP_OK;
                }
                return ESP_ERR_INVALID_ARG;
            }));

        ON_CALL(i2c_, master_transmit(_, _, _, _))
            .WillByDefault(Invoke([this](i2c_master_dev_handle_t, const uint8_t* buffer, size_t length, int) {
                if (buffer == nullptr || length != 2) {
                    return ESP_ERR_INVALID_ARG;
                }
                writes_.emplace_back(buffer[0], buffer[1]);
                return ESP_OK;
            }));
    }

    void TearDown() override { sensor_.reset(); }

    NiceMock<idf_hals::MockI2cHAL> i2c_;
    NiceMock<idf_hals::MockSysRomHAL> delay_;
    i2c_master_dev_handle_t device_{reinterpret_cast<i2c_master_dev_handle_t>(0x1)};
    bmp280::Bmp280Config config_{};

    uint8_t chip_id_{bmp280::reg::CHIP_ID_BMP280_3};
    bool chip_id_error_{false};
    bool data_error_{false};
    uint8_t calibration_[bmp280::reg::CALIBRATION_LENGTH]{};
    std::vector<RegisterWrite> writes_;
    int read_count_{0};

    std::unique_ptr<bmp280::Bmp280Sensor> sensor_;
};

TEST_F(Bmp280SensorTest, InitHappyPath)
{
    EXPECT_CALL(delay_, delay_us(config_.reset_delay_us)).Times(1);

    EXPECT_EQ(sensor_->init(), ESP_OK);

    EXPECT_THAT(
        writes_,
        ElementsAre(
            RegisterWrite{bmp280::reg::RESET, bmp280::reg::RESET_CMD},
            RegisterWrite{bmp280::reg::CONFIG, 0xA8},
            RegisterWrite{bmp280::reg::CTRL_MEAS, 0x57}));
}

TEST_F(Bmp280SensorTest, InitRejectsUnknownChipId)
{
    chip_id_ = 0x60;

    EXPECT_EQ(sensor_->init(), ESP_ERR_INVALID_RESPONSE);
    EXPECT_TRUE(writes_.empty());
}

TEST_F(Bmp280SensorTest, InitPropagatesI2cError)
{
    chip_id_error_ = true;

    EXPECT_EQ(sensor_->init(), ESP_ERR_TIMEOUT);
    EXPECT_TRUE(writes_.empty());
}

TEST_F(Bmp280SensorTest, InitRejectsZeroP1)
{
    calibration_[6] = 0;
    calibration_[7] = 0;

    EXPECT_CALL(delay_, delay_us(config_.reset_delay_us)).Times(1);

    EXPECT_EQ(sensor_->init(), ESP_ERR_INVALID_STATE);
    EXPECT_THAT(writes_, ElementsAre(RegisterWrite{bmp280::reg::RESET, bmp280::reg::RESET_CMD}));
}

TEST_F(Bmp280SensorTest, ReadBeforeInitFails)
{
    bmp280::Bmp280Sample sample;

    EXPECT_EQ(sensor_->read(sample), ESP_ERR_INVALID_STATE);
    EXPECT_EQ(read_count_, 0);
    EXPECT_TRUE(writes_.empty());
}

TEST_F(Bmp280SensorTest, ReadHappyPath)
{
    EXPECT_CALL(delay_, delay_us(config_.reset_delay_us)).Times(1);
    ASSERT_EQ(sensor_->init(), ESP_OK);

    bmp280::Bmp280Sample sample;
    ASSERT_EQ(sensor_->read(sample), ESP_OK);
    EXPECT_EQ(sample.temperature_centi_c, 2508);
    EXPECT_EQ(sample.pressure_pa, 100653);
}

TEST_F(Bmp280SensorTest, ReadPropagatesTimeout)
{
    EXPECT_CALL(delay_, delay_us(config_.reset_delay_us)).Times(1);
    ASSERT_EQ(sensor_->init(), ESP_OK);

    data_error_ = true;

    bmp280::Bmp280Sample sample;
    EXPECT_EQ(sensor_->read(sample), ESP_ERR_TIMEOUT);
}

TEST_F(Bmp280SensorTest, ReadRejectsTemperatureRawSentinel)
{
    EXPECT_CALL(delay_, delay_us(config_.reset_delay_us)).Times(1);
    ASSERT_EQ(sensor_->init(), ESP_OK);

    const uint8_t raw[bmp280::reg::RAW_DATA_LENGTH] = {0x65, 0x5A, 0xC0, 0x80, 0x00, 0x00};
    ON_CALL(i2c_, master_transmit_receive(_, _, _, _, _, _))
        .WillByDefault(Invoke([this, &raw](
                                  i2c_master_dev_handle_t,
                                  const uint8_t* write_buffer,
                                  size_t write_size,
                                  uint8_t* read_buffer,
                                  size_t read_size,
                                  int) {
            if (write_buffer == nullptr || write_size != 1) {
                return ESP_ERR_INVALID_ARG;
            }
            const uint8_t register_address = write_buffer[0];
            if (register_address == bmp280::reg::CHIP_ID && read_size == 1) {
                read_buffer[0] = chip_id_;
                return ESP_OK;
            }
            if (register_address == bmp280::reg::CALIBRATION && read_size == bmp280::reg::CALIBRATION_LENGTH) {
                std::memcpy(read_buffer, calibration_, sizeof(calibration_));
                return ESP_OK;
            }
            if (register_address == bmp280::reg::DATA && read_size == bmp280::reg::RAW_DATA_LENGTH) {
                std::memcpy(read_buffer, raw, sizeof(raw));
                return ESP_OK;
            }
            return ESP_ERR_INVALID_ARG;
        }));

    bmp280::Bmp280Sample sample{};
    sample.temperature_centi_c = 123;
    sample.pressure_pa = 456;
    EXPECT_EQ(sensor_->read(sample), ESP_ERR_INVALID_RESPONSE);
    EXPECT_EQ(sample.temperature_centi_c, 123);
    EXPECT_EQ(sample.pressure_pa, 456);
}

TEST_F(Bmp280SensorTest, ReadRejectsPressureRawSentinel)
{
    EXPECT_CALL(delay_, delay_us(config_.reset_delay_us)).Times(1);
    ASSERT_EQ(sensor_->init(), ESP_OK);

    const uint8_t raw[bmp280::reg::RAW_DATA_LENGTH] = {0x80, 0x00, 0x00, 0x7E, 0xED, 0x00};
    ON_CALL(i2c_, master_transmit_receive(_, _, _, _, _, _))
        .WillByDefault(Invoke([this, &raw](
                                  i2c_master_dev_handle_t,
                                  const uint8_t* write_buffer,
                                  size_t write_size,
                                  uint8_t* read_buffer,
                                  size_t read_size,
                                  int) {
            const uint8_t register_address = write_buffer[0];
            if (register_address == bmp280::reg::CHIP_ID && read_size == 1) {
                read_buffer[0] = chip_id_;
                return ESP_OK;
            }
            if (register_address == bmp280::reg::CALIBRATION && read_size == bmp280::reg::CALIBRATION_LENGTH) {
                std::memcpy(read_buffer, calibration_, sizeof(calibration_));
                return ESP_OK;
            }
            if (register_address == bmp280::reg::DATA && read_size == bmp280::reg::RAW_DATA_LENGTH) {
                std::memcpy(read_buffer, raw, sizeof(raw));
                return ESP_OK;
            }
            return ESP_ERR_INVALID_ARG;
        }));

    bmp280::Bmp280Sample sample{};
    EXPECT_EQ(sensor_->read(sample), ESP_ERR_INVALID_RESPONSE);
}

TEST_F(Bmp280SensorTest, ReadRejectsOutOfRangeTemperature)
{
    EXPECT_CALL(delay_, delay_us(config_.reset_delay_us)).Times(1);
    ASSERT_EQ(sensor_->init(), ESP_OK);

    // ADC temp 0xAEBB0 => ~86.00 C (above 85.00 C). Pressure uses golden raw.
    const uint8_t raw[bmp280::reg::RAW_DATA_LENGTH] = {0x65, 0x5A, 0xC0, 0xAE, 0xBB, 0x00};
    ON_CALL(i2c_, master_transmit_receive(_, _, _, _, _, _))
        .WillByDefault(Invoke([this, &raw](
                                  i2c_master_dev_handle_t,
                                  const uint8_t* write_buffer,
                                  size_t write_size,
                                  uint8_t* read_buffer,
                                  size_t read_size,
                                  int) {
            const uint8_t register_address = write_buffer[0];
            if (register_address == bmp280::reg::CHIP_ID && read_size == 1) {
                read_buffer[0] = chip_id_;
                return ESP_OK;
            }
            if (register_address == bmp280::reg::CALIBRATION && read_size == bmp280::reg::CALIBRATION_LENGTH) {
                std::memcpy(read_buffer, calibration_, sizeof(calibration_));
                return ESP_OK;
            }
            if (register_address == bmp280::reg::DATA && read_size == bmp280::reg::RAW_DATA_LENGTH) {
                std::memcpy(read_buffer, raw, sizeof(raw));
                return ESP_OK;
            }
            return ESP_ERR_INVALID_ARG;
        }));

    bmp280::Bmp280Sample sample{};
    EXPECT_EQ(sensor_->read(sample), ESP_ERR_INVALID_RESPONSE);
}

TEST_F(Bmp280SensorTest, ReadRejectsOutOfRangePressure)
{
    EXPECT_CALL(delay_, delay_us(config_.reset_delay_us)).Times(1);
    ASSERT_EQ(sensor_->init(), ESP_OK);

    // ADC pressure 0x00000 => ~173199 Pa (above 110000 Pa). Temperature uses golden raw.
    const uint8_t raw[bmp280::reg::RAW_DATA_LENGTH] = {0x00, 0x00, 0x00, 0x7E, 0xED, 0x00};
    ON_CALL(i2c_, master_transmit_receive(_, _, _, _, _, _))
        .WillByDefault(Invoke([this, &raw](
                                  i2c_master_dev_handle_t,
                                  const uint8_t* write_buffer,
                                  size_t write_size,
                                  uint8_t* read_buffer,
                                  size_t read_size,
                                  int) {
            const uint8_t register_address = write_buffer[0];
            if (register_address == bmp280::reg::CHIP_ID && read_size == 1) {
                read_buffer[0] = chip_id_;
                return ESP_OK;
            }
            if (register_address == bmp280::reg::CALIBRATION && read_size == bmp280::reg::CALIBRATION_LENGTH) {
                std::memcpy(read_buffer, calibration_, sizeof(calibration_));
                return ESP_OK;
            }
            if (register_address == bmp280::reg::DATA && read_size == bmp280::reg::RAW_DATA_LENGTH) {
                std::memcpy(read_buffer, raw, sizeof(raw));
                return ESP_OK;
            }
            return ESP_ERR_INVALID_ARG;
        }));

    bmp280::Bmp280Sample sample{};
    EXPECT_EQ(sensor_->read(sample), ESP_ERR_INVALID_RESPONSE);
}
