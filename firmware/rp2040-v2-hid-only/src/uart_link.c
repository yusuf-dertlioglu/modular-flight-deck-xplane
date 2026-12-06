#include "uart_link.h"
#include "hardware/gpio.h"

void uart_link_init(void)
{
    uart_init(UART_LINK_ID, UART_LINK_BAUD);
    gpio_set_function(UART_LINK_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART_LINK_RX_PIN, GPIO_FUNC_UART);
    uart_set_format(UART_LINK_ID, 8, 1, UART_PARITY_NONE);
    uart_set_fifo_enabled(UART_LINK_ID, true);
}

void uart_link_send_gear_state(bool gear_down)
{
    uint8_t payload = gear_down ? 1u : 0u;
    uint8_t frame[5] = {
        UART_LINK_SYNC0,
        UART_LINK_SYNC1,
        UART_LINK_MSG_GEAR_STATE,
        payload,
        (uint8_t)(UART_LINK_MSG_GEAR_STATE ^ payload)
    };

    uart_write_blocking(UART_LINK_ID, frame, sizeof(frame));
}

bool uart_link_poll_btn_pressed(uint8_t *btn_id_out)
{
    if (btn_id_out == NULL) {
        return false;
    }

    static uint8_t state = 0;
    static uint8_t msg_type = 0;
    static uint8_t val = 0;

    while (uart_is_readable(UART_LINK_ID)) {
        uint8_t b = (uint8_t)uart_getc(UART_LINK_ID);

        switch (state) {
            case 0:
                state = (b == UART_LINK_SYNC0) ? 1 : 0;
                break;
            case 1:
                state = (b == UART_LINK_SYNC1) ? 2 : 0;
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
                if (b == (uint8_t)(msg_type ^ val) &&
                    msg_type == UART_LINK_MSG_BTN_PRESSED &&
                    val != 0) {
                    *btn_id_out = val;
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