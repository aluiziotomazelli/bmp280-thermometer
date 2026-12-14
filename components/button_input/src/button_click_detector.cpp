// components/button_input/src/button_click_detector.cpp
#include "button_click_detector.hpp"

namespace button_input {

ButtonClickDetector::ButtonClickDetector(ButtonConfig config)
    : config_(config)
{
}

ButtonEvent ButtonClickDetector::update(bool pressed, uint32_t now_ms)
{
    switch (state_) {
    case State::IDLE:
        if (pressed) {
            state_ = State::DEBOUNCE_PRESS;
            press_start_ms_ = now_ms;
        }
        return ButtonEvent::NONE;

    case State::DEBOUNCE_PRESS:
        if (!pressed) {
            state_ = State::IDLE;
            return ButtonEvent::NONE;
        }
        if ((now_ms - press_start_ms_) >= config_.debounce_ms) {
            state_ = State::PRESSED;
        }
        return ButtonEvent::NONE;

    case State::PRESSED:
        if (!pressed) {
            state_ = State::DEBOUNCE_RELEASE;
            release_start_ms_ = now_ms;
            return ButtonEvent::NONE;
        }
        if (!long_emitted_ && ((now_ms - press_start_ms_) >= config_.long_press_ms)) {
            long_emitted_ = true;
            return ButtonEvent::LONG_PRESS;
        }
        return ButtonEvent::NONE;

    case State::DEBOUNCE_RELEASE:
        if (pressed) {
            state_ = State::PRESSED;
            return ButtonEvent::NONE;
        }
        if ((now_ms - release_start_ms_) >= config_.debounce_ms) {
            const ButtonEvent event = long_emitted_ ? ButtonEvent::NONE : ButtonEvent::SHORT_PRESS;
            state_ = State::IDLE;
            long_emitted_ = false;
            return event;
        }
        return ButtonEvent::NONE;
    }

    return ButtonEvent::NONE;
}

void ButtonClickDetector::reset()
{
    state_ = State::IDLE;
    press_start_ms_ = 0;
    release_start_ms_ = 0;
    long_emitted_ = false;
}

} // namespace button_input
