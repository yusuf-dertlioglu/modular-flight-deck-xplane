#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"

#include "display_pages.h"
#include "config.h"
#include "core1_task.h"
#include "encoder.h"
#include "xplane_net.h"


void app_main(void) {
    ESP_LOGI(TAG, "ESP32-S3 X-Plane Display startet...");

    core1_task();
    encoder_start_core0();
    xp_net_start_core0();

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}