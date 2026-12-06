#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "pico/stdlib.h"
#include "hardware/uart.h"

#define UART_LINK_ID          uart0
#define UART_LINK_BAUD        115200
#define UART_LINK_TX_PIN      16
#define UART_LINK_RX_PIN      17

#define UART_LINK_SYNC0            0xAAu
#define UART_LINK_SYNC1            0x55u
#define UART_LINK_MSG_BTN_PRESSED  0x01u
#define UART_LINK_MSG_GEAR_STATE   0x02u

void     uart_link_init(void);
void     uart_link_send_gear_state(bool gear_down);
bool     uart_link_poll_btn_pressed(uint8_t *btn_id_out);