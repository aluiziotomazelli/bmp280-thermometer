// components/bmp280/include/mocks/mock_bmp280_sensor.hpp
#pragma once

#include "gmock/gmock.h"
#include "interfaces/i_bmp280_sensor.hpp"

namespace bmp280 {

class MockBmp280Sensor : public IBmp280Sensor
{
public:
    MOCK_METHOD(esp_err_t, init, (), (override));
    MOCK_METHOD(esp_err_t, read, (Bmp280Sample & out), (override));
};

} // namespace bmp280
