#include "led.h"
#include <Arduino.h>

Led::Led(u8_t pinValue) : pin(pinValue) {}

void Led::init() {
    pinMode(pin, OUTPUT);
}

void Led::set(LedState state) {
    switch (state) {
    case LedState::Off:
        Off();
        break;
    case LedState::On:
        On();
        break;
    default:
        break;
    }
}

void Led::On() {
    GPIO.out_w1ts = ledMask;
}

void Led::Off() {
    GPIO.out_w1tc = ledMask;
}