#pragma once

#include <Arduino.h>

enum LedState { Off, On };

class Led {
private:
    u8_t pin;

    bool  isOn;
    u32_t ledMask         = 1u << pin;
    u32_t lastTimeChanged = 0;

    void On();
    void Off();

public:
    Led(u8_t pinValue);

    void init();
    void set(LedState state);
};
