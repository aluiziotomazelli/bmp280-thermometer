// components/button_input/include/button_click_detector.hpp
#pragma once

#include <cstdint>

#include "button_config.hpp"
#include "button_event.hpp"

namespace button_input {

class ButtonClickDetector
{
public:
    explicit ButtonClickDetector(ButtonConfig config = ButtonConfig{});

    // `pressed` é o estado elétrico já normalizado (true = pressionado).
    ButtonEvent update(bool pressed, uint32_t now_ms);
    void reset();

private:
    enum class State
    {
        IDLE,
        DEBOUNCE_PRESS,
        PRESSED,
        DEBOUNCE_RELEASE
    };

    ButtonConfig config_;
    State state_{State::IDLE};
    uint32_t press_start_ms_{0};
    uint32_t release_start_ms_{0};
    bool long_emitted_{false};
};

} // namespace button_input
