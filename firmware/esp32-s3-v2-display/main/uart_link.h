#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "config.h"

// Auf 1 setzen (z. B. per Build-Flag oder sdkconfig), um den UART-Link zu aktivieren
#ifndef UART_LINK_ENABLE
#define UART_LINK_ENABLE 0
#endif

#if UART_LINK_ENABLE

#define UART_LINK_PORT           UART_NUM_1
#define UART_LINK_BUF_SIZE       256
#define UART_LINK_MSG_BTN_PRESSED 0x01
#define UART_LINK_MSG_GEAR_STATE  0x02

esp_err_t uart_link_init(int tx_pin, int rx_pin, int baud_rate);
void uart_link_send_btn_pressed(uint8_t btn_id);
bool uart_link_poll_gear_state(bool *gear_down_out);

typedef struct __attribute__((packed)) {
    uint8_t magic0;    // 0xAA
    uint8_t magic1;    // 0x55
    uint8_t msg_type;  // 0x01 = btn_pressed
    uint8_t btn_id;    // entspricht btnpressed
    uint8_t checksum;  // XOR ueber msg_type und btn_id
} uart_link_btn_pkt_t;

#else

static inline esp_err_t uart_link_init(int tx_pin, int rx_pin, int baud_rate)
{
    (void)tx_pin;
    (void)rx_pin;
    (void)baud_rate;
    return ESP_OK;
}

static inline void uart_link_send_btn_pressed(uint8_t btn_id)
{
    (void)btn_id;
}

static inline bool uart_link_poll_gear_state(bool *gear_down_out)
{
    (void)gear_down_out;
    return false;
}

#endif