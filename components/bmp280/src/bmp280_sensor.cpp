// components/bmp280/src/bmp280_sensor.cpp
#include "bmp280_sensor.hpp"

#include "bmp280_compensator.hpp"
#include "bmp280_register_map.hpp"

namespace bmp280 {

namespace {

bool is_supported_chip_id(uint8_t chip_id)
{
    return chip_id == reg::CHIP_ID_BMP280_1 || chip_id == reg::CHIP_ID_BMP280_2 || chip_id == reg::CHIP_ID_BMP280_3;
}

} // namespace

Bmp280Sensor::Bmp280Sensor(
    idf_hals::II2cHAL& i2c,
    idf_hals::ISysRomHAL& delay,
    i2c_master_dev_handle_t device,
    Bmp280Config config)
    : i2c_(i2c)
    , delay_(delay)
    , device_(device)
    , config_(config)
{
}

esp_err_t Bmp280Sensor::init()
{
    initialized_ = false;

    uint8_t chip_id = 0;
    esp_err_t err = read_chip_id(chip_id);
    if (err != ESP_OK) {
        return err;
    }

    if (!is_supported_chip_id(chip_id)) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    err = soft_reset();
    if (err != ESP_OK) {
        return err;
    }

    delay_.delay_us(config_.reset_delay_us);

    err = read_calibration();
    if (err != ESP_OK) {
        return err;
    }

    if (!calibration_.is_valid()) {
        return ESP_ERR_INVALID_STATE;
    }

    err = configure();
    if (err != ESP_OK) {
        return err;
    }

    initialized_ = true;
    return ESP_OK;
}

esp_err_t Bmp280Sensor::read(Bmp280Sample& out)
{
    if (!initialized_) {
        return ESP_ERR_INVALID_STATE;
    }

    Bmp280RawSample raw;
    esp_err_t err = read_raw(raw);
    if (err != ESP_OK) {
        return err;
    }

    if (is_raw_sentinel(raw)) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    Bmp280Sample sample{};
    int32_t t_fine = 0;
    sample.temperature_centi_c = Bmp280Compensator::temperature_centi_c(raw.adc_temperature, calibration_, t_fine);

    const uint32_t pressure_q24_8 = Bmp280Compensator::pressure_q24_8_pa(raw.adc_pressure, calibration_, t_fine);
    sample.pressure_pa = Bmp280Compensator::q24_8_to_pa(pressure_q24_8);

    if (!is_sample_plausible(sample)) {
        return ESP_ERR_INVALID_RESPONSE;
    }

    out = sample;
    return ESP_OK;
}

esp_err_t Bmp280Sensor::read_chip_id(uint8_t& chip_id)
{
    return read_registers(reg::CHIP_ID, &chip_id, 1);
}

esp_err_t Bmp280Sensor::soft_reset()
{
    return write_register(reg::RESET, reg::RESET_CMD);
}

esp_err_t Bmp280Sensor::read_calibration()
{
    uint8_t buffer[reg::CALIBRATION_LENGTH];
    esp_err_t err = read_registers(reg::CALIBRATION, buffer, sizeof(buffer));
    if (err != ESP_OK) {
        return err;
    }

    return Bmp280Calibration::parse(buffer, sizeof(buffer), calibration_);
}

esp_err_t Bmp280Sensor::configure()
{
    const uint8_t config_value = static_cast<uint8_t>(
        (static_cast<uint8_t>(config_.standby) << 5) | (static_cast<uint8_t>(config_.filter) << 2));

    esp_err_t err = write_register(reg::CONFIG, config_value);
    if (err != ESP_OK) {
        return err;
    }

    const uint8_t ctrl_meas_value = static_cast<uint8_t>(
        (static_cast<uint8_t>(config_.temperature_oversampling) << 5) |
        (static_cast<uint8_t>(config_.pressure_oversampling) << 2) | static_cast<uint8_t>(config_.mode));

    return write_register(reg::CTRL_MEAS, ctrl_meas_value);
}

esp_err_t Bmp280Sensor::read_raw(Bmp280RawSample& raw)
{
    uint8_t buffer[reg::RAW_DATA_LENGTH];
    esp_err_t err = read_registers(reg::DATA, buffer, sizeof(buffer));
    if (err != ESP_OK) {
        return err;
    }

    raw.adc_pressure = (static_cast<int32_t>(buffer[0]) << 12) | (static_cast<int32_t>(buffer[1]) << 4) |
                       (static_cast<int32_t>(buffer[2]) >> 4);
    raw.adc_temperature = (static_cast<int32_t>(buffer[3]) << 12) | (static_cast<int32_t>(buffer[4]) << 4) |
                          (static_cast<int32_t>(buffer[5]) >> 4);

    return ESP_OK;
}

esp_err_t Bmp280Sensor::read_registers(uint8_t reg, uint8_t* data, size_t length)
{
    return i2c_.master_transmit_receive(device_, &reg, 1, data, length, config_.xfer_timeout_ms);
}

esp_err_t Bmp280Sensor::write_register(uint8_t reg, uint8_t value)
{
    const uint8_t buffer[2] = {reg, value};
    return i2c_.master_transmit(device_, buffer, sizeof(buffer), config_.xfer_timeout_ms);
}

bool Bmp280Sensor::is_raw_sentinel(const Bmp280RawSample& raw)
{
    return (raw.adc_temperature == reg::RAW_ADC_UNSET) || (raw.adc_pressure == reg::RAW_ADC_UNSET);
}

bool Bmp280Sensor::is_sample_plausible(const Bmp280Sample& sample)
{
    if (sample.temperature_centi_c < BMP280_TEMPERATURE_MIN_CENTI_C ||
        sample.temperature_centi_c > BMP280_TEMPERATURE_MAX_CENTI_C) {
        return false;
    }
    if (sample.pressure_pa < BMP280_PRESSURE_MIN_PA || sample.pressure_pa > BMP280_PRESSURE_MAX_PA) {
        return false;
    }
    return true;
}

} // namespace bmp280
