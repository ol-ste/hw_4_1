
#include "button.h"
#include "led.h"
#include "stm32f4xx_hal.h"
#include <stdint.h>

#define LED_PORT GPIOA
#define LED_PIN  GPIO_PIN_1
#define BTN_PORT GPIOA
#define BTN_PIN  GPIO_PIN_0

#define DEBOUNCE_MS 50U

static const uint8_t CMD[] = "DO\n";
#define CMD_LENGTH (sizeof(CMD) - 1)

UART_HandleTypeDef huart2;
static bool        is_led_on = false;

static uint8_t rx_byte;
static uint8_t rx_message[16];

static volatile uint8_t rx_length         = 0;
static volatile bool    uart_cmd_received = false;

Led    led(LED_PORT, LED_PIN);
Button btn(BTN_PORT, BTN_PIN, 5, EXTI0_IRQn);

static volatile bool button_event_registered = false;
static uint32_t      last_press              = 0;

static void GPIO_Init(void) {
    __HAL_RCC_GPIOA_CLK_ENABLE();

    led.init();
    btn.init();

    GPIO_InitTypeDef g = {0};

    /* USART2 TX (PA2) + RX (PA3) */
    g.Pin       = GPIO_PIN_2 | GPIO_PIN_3;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_PULLUP;
    g.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &g);
}

/* ---------- UART init ---------- */

static void UART2_Init(void) {
    __HAL_RCC_USART2_CLK_ENABLE();

    huart2.Instance          = USART2;
    huart2.Init.BaudRate     = 115200;
    huart2.Init.WordLength   = UART_WORDLENGTH_8B;
    huart2.Init.StopBits     = UART_STOPBITS_1;
    huart2.Init.Parity       = UART_PARITY_NONE;
    huart2.Init.Mode         = UART_MODE_TX_RX;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    huart2.Init.HwFlowCtl    = UART_HWCONTROL_NONE;

    HAL_UART_Init(&huart2);

    HAL_NVIC_SetPriority(USART2_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);

    HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
}

static void toggle_led(void) {
    is_led_on = !is_led_on;
    is_led_on ? led.on() : led.off();
}

/* ---------- UART TX ---------- */

static void send_command(void) {
    HAL_UART_Transmit(&huart2, (uint8_t *)CMD, CMD_LENGTH, 100);
}

/* ---------- main ---------- */

void Error_Handler(void);

int main(void) {
    HAL_Init();

    GPIO_Init();
    UART2_Init();

    while (1) {
        if (button_event_registered) {
            button_event_registered = false;
            send_command();
        }

        if (uart_cmd_received) {
            uart_cmd_received = false;
            toggle_led();
        }

        HAL_Delay(5);
    }
}

/* ---------- interrupts ---------- */

#ifdef __cplusplus
extern "C" {
#endif

void SysTick_Handler(void) {
    HAL_IncTick();
}

void USART2_IRQHandler(void) {
    HAL_UART_IRQHandler(&huart2);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART2) {
        uint8_t ch = rx_byte;

        if (ch == '\n') {
            if (rx_length == 2 && rx_message[0] == 'D' && rx_message[1] == 'O') {
                uart_cmd_received = true;
            }
            rx_length = 0;
        } else if (rx_length < sizeof(rx_message)) {
            rx_message[rx_length++] = ch;
        } else {
            rx_length = 0;
        }

        HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART2) {
        rx_length = 0;
        HAL_UART_Receive_IT(&huart2, &rx_byte, 1);
    }
}

void EXTI0_IRQHandler(void) {
    HAL_GPIO_EXTI_IRQHandler(BTN_PIN);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    if (GPIO_Pin == BTN_PIN) {
        uint32_t now = HAL_GetTick();

        if (now - last_press >= DEBOUNCE_MS) {
            last_press              = now;
            button_event_registered = true;
        }
    }
}

#ifdef __cplusplus
}
#endif

void Error_Handler(void) {
    __disable_irq();

    while (1) {}
}
