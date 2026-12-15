// components/thermometer_ui/include/mocks/mock_screen_renderer.hpp
#pragma once

#include <gmock/gmock.h>

#include "interfaces/i_screen_renderer.hpp"

class MockScreenRenderer : public IScreenRenderer
{
public:
    MOCK_METHOD(void, render, (IGraphicsContext & gfx, const MeasurementView& view), (override));
};
