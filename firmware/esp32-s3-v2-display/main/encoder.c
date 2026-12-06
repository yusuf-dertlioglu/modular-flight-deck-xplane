#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "config.h"
#include "encoder.h"

portMUX_TYPE        s_enc_mux = portMUX_INITIALIZER_UNLOCKED;
volatile int32_t    s_pending_steps = 0;

static void encoder_init(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << PIN_ENC_CW) | (1ULL << PIN_ENC_CCW),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);
}

static void encoder_core0_task(void *pvParameter)
{
    (void)pvParameter;
    static int64_t last_poll_us = 0;
    static int64_t last_click_us = 0;
    static uint8_t accel_factor = 1;
    static int last_state_cw = 1;

    const TickType_t delay_ticks = (pdMS_TO_TICKS(1) > 0) ? pdMS_TO_TICKS(1) : 1;

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(2));
        int64_t now = esp_timer_get_time();
        if ((now - last_poll_us) < 500) {
            //vTaskDelay(delay_ticks);
            //vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        last_poll_us = now;

        int current_state_cw = gpio_get_level(PIN_ENC_CW);

        if (last_state_cw == 1 && current_state_cw == 0) {
            if ((now - last_click_us) < 50000) {
                accel_factor++;
                if (accel_factor > 5) {
                    accel_factor = 5;
                }
            } else {
                accel_factor = 1;
            }
            last_click_us = now;

            int8_t dir = (gpio_get_level(PIN_ENC_CCW) != 0) ? 1 : -1;

            int32_t delta = (int32_t)dir * (int32_t)accel_factor;
            portENTER_CRITICAL(&s_enc_mux);
            s_pending_steps += delta;
            portEXIT_CRITICAL(&s_enc_mux);
        }

        last_state_cw = current_state_cw;
        //vTaskDelay(delay_ticks);
        //vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/*static void encoder_core0_task(void *pvParameter)
{
    (void)pvParameter;
    static int64_t last_click_us = 0;
    static int64_t last_edge_us = 0;
    static uint8_t accel_factor = 1;
    static int last_state_cw = 1;

    const TickType_t delay_ticks = (pdMS_TO_TICKS(1) > 0) ? pdMS_TO_TICKS(1) : 1;

    while (1) {
        int64_t now = esp_timer_get_time();
        int current_state_cw = gpio_get_level(PIN_ENC_CW);

        // Fallende Flanke mit 3 ms Entprellzeit
        if (last_state_cw == 1 && current_state_cw == 0 && (now - last_edge_us) >= 3000) {
            last_edge_us = now;

            int64_t dt_click = now - last_click_us;
            if (last_click_us > 0 && dt_click < 75000) {
                if (accel_factor < 4) {
                    accel_factor++;
                }
            } else {
                accel_factor = 1;
            }
            last_click_us = now;

            int8_t dir = (gpio_get_level(PIN_ENC_CCW) != 0) ? 1 : -1;
            int32_t delta = (int32_t)dir * (int32_t)accel_factor;

            portENTER_CRITICAL(&s_enc_mux);
            s_pending_steps += delta;
            portEXIT_CRITICAL(&s_enc_mux);
        }

        last_state_cw = current_state_cw;
        vTaskDelay(delay_ticks);
    }
}*/

void encoder_start_core0(void)
{
    encoder_init();

    xTaskCreatePinnedToCore(
        encoder_core0_task,   // Task-Funktion
        "enc_core0",          // Task-Name für Logs/Debugging
        4096,                 // Stack-Größe in Bytes (ESP-IDF)
        NULL,                 // pvParameter
        4,                    // Priorität (höher als GUI/Netzwerk-Kleinkram)
        NULL,                 // optionaler TaskHandle_t
        0                     // Core 0
    );
}