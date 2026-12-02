#include "led.h"
#include <Arduino.h>

Led::Led(u8_t pinValue) : pin(pinValue) {}

void Led::init() {
    pinMode(pin, OUTPUT);
}

void Led::on() {
    GPIO.out_w1ts = ledMask;
}

void Led::off() {
    GPIO.out_w1tc = ledMask;
}