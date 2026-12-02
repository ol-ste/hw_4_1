#pragma once
#include <Arduino.h>

class Led {
private:
    u8_t  pin;
    u32_t ledMask = 1u << pin;

public:
    Led(u8_t pinValue);

    void init();
    void on();
    void off();
};
