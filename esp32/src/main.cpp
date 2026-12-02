
#include <Arduino.h>
#include <HardwareSerial.h>

#include "config.h"
#include "led.h"

HardwareSerial uart1(1);

const String CMD = "DO\n";

volatile bool  btn_event_registered = false;
volatile u32_t last_press           = 0;

LedState currentState = LedState::Off;
Led      led(LED_PIN);

void IRAM_ATTR on_button_press() {
    u32_t now = millis();

    if (now - last_press > DEBOUNCE_MS) {
        last_press           = now;
        btn_event_registered = true;
    }
}

void io_init() {
    led.init();

    pinMode(BTN_PIN, INPUT_PULLDOWN);
    attachInterrupt(digitalPinToInterrupt(BTN_PIN), on_button_press, RISING);

    uart1.begin(115200, SERIAL_8N1, UART_RX_PIN, UART_TX_PIN);
}

String read_from_uart() {
    static String uart_message;

    while (uart1.available()) {
        char ch = uart1.read();
        if (ch == '\n') {
            String msg   = uart_message + ch;
            uart_message = "";

            return msg;
        }
        uart_message += ch;
    }

    return "";
}

void setup() {
    Serial.begin(115200);

    io_init();

    Serial.println("Setup completed...");
}

void loop() {
    bool pressed = btn_event_registered;

    if (pressed) {
        btn_event_registered = false;
        uart1.print(CMD);
    }

    String msg = read_from_uart();
    if (msg == CMD) {
        currentState = currentState == LedState::Off ? LedState::On : LedState::Off;
        led.set(currentState);
    }
}
