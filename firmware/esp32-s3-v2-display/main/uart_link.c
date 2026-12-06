#include "uart_link.h"
#include "config.h"

#if UART_LINK_ENABLE

#include "driver/uart.h"
#include "esp_log.h"

static const char *UART_TAG = "uart_link";
static bool s_ready = false;

esp_err_t uart_link_init(int tx_pin, int rx_pin, int baud_rate)
{
    uart_config_t cfg = {
        .baud_rate  = (baud_rate > 0) ? baud_rate : 115200,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    esp_err_t err = uart_param_config(UART_LINK_PORT, &cfg);
    if (err != ESP_OK) {
        return err;
    }

    err = uart_set_pin(UART_LINK_PORT, tx_pin, rx_pin,
                       UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    if (err != ESP_OK) {
        return err;
    }

    err = uart_driver_install(UART_LINK_PORT, UART_LINK_BUF_SIZE * 2,
                              UART_LINK_BUF_SIZE * 2, 0, NULL, 0);
    if (err != ESP_OK) {
        return err;
    }

    s_ready = true;
    ESP_LOGI(UART_TAG, "uart_link bereit (TX=%d, RX=%d, %d Baud)",
             tx_pin, rx_pin, cfg.baud_rate);
    return ESP_OK;
}

void uart_link_send_btn_pressed(uint8_t btn_id)
{
    if (!s_ready || btn_id == 0) {
        return;
    }

    uart_link_btn_pkt_t pkt = {
        .magic0   = 0xAA,
        .magic1   = 0x55,
        .msg_type = UART_LINK_MSG_BTN_PRESSED,
        .btn_id   = btn_id,
        .checksum = (uint8_t)(UART_LINK_MSG_BTN_PRESSED ^ btn_id),
    };

    int written = uart_write_bytes(UART_LINK_PORT, (const uint8_t *)&pkt, sizeof(pkt));
    if (written != (int)sizeof(pkt)) {
        ESP_LOGW(UART_TAG, "UART-Schreiben unvollstaendig (%d/%u)",
                 written, (unsigned)sizeof(pkt));
    }
}

bool uart_link_poll_gear_state(bool *gear_down_out)
{
    if (!s_ready || gear_down_out == NULL) {
        return false;
    }

    static uint8_t state = 0;
    static uint8_t msg_type = 0;
    static uint8_t val = 0;
    uint8_t b = 0;

    while (uart_read_bytes(UART_LINK_PORT, &b, 1, 0) == 1) {
        switch (state) {
            case 0:
                state = (b == 0xAA) ? 1 : 0;
                break;
            case 1:
                state = (b == 0x55) ? 2 : 0;
                break;
            case 2:
                msg_type = b;
                state = 3;
                break;
            case 3:
                val = b;
                state = 4;
                break;
            case 4:
                state = 0;
                if (b == (uint8_t)(msg_type ^ val) && msg_type == UART_LINK_MSG_GEAR_STATE) {
                    *gear_down_out = (val != 0);
                    return true;
                }
                break;
            default:
                state = 0;
                break;
        }
    }
    return false;
}

#endif // UART_LINK_ENABLE