// components/bmp280/include/bmp280_sensor.hpp
#pragma once

#include <cstddef>

#include "bmp280_calibration.hpp"
#include "bmp280_types.hpp"
#include "interfaces/i_bmp280_sensor.hpp"
#include "interfaces/i_hal_i2c.hpp"
#include "interfaces/i_hal_sys_rom.hpp"

namespace bmp280 {

class Bmp280Sensor : public IBmp280Sensor
{
public:
    Bmp280Sensor(
        idf_hals::II2cHAL& i2c,
        idf_hals::ISysRomHAL& delay,
        i2c_master_dev_handle_t device,
        Bmp280Config config = Bmp280Config{});

    esp_err_t init() override;
    esp_err_t read(Bmp280Sample& out) override;

private:
    esp_err_t read_chip_id(uint8_t& chip_id);
    esp_err_t soft_reset();
    esp_err_t read_calibration();
    esp_err_t configure();
    esp_err_t read_raw(Bmp280RawSample& raw);

    esp_err_t read_registers(uint8_t reg, uint8_t* data, size_t length);
    esp_err_t write_register(uint8_t reg, uint8_t value);
    static bool is_raw_sentinel(const Bmp280RawSample& raw);
    static bool is_sample_plausible(const Bmp280Sample& sample);

    idf_hals::II2cHAL& i2c_;
    idf_hals::ISysRomHAL& delay_;
    i2c_master_dev_handle_t device_;
    Bmp280Config config_;
    Bmp280Calibration calibration_;
    bool initialized_{false};
};

} // namespace bmp280
