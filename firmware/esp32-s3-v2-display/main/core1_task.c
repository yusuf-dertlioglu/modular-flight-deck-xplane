#include "core1_task.h"
#include "config.h"
#include "display_pages.h"
#include "xplane_net.h"

#include <assert.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "lvgl.h"
#include "bsp_display.h"
#include "bsp_i2c.h"
#include "bsp_touch.h"

static esp_lcd_panel_handle_t lcd_panel = NULL;

static void lvgl_touch_read_cb(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    (void)indev_drv;
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;

    touch_data_t td = {0};
    bsp_touch_read();
    if (bsp_touch_get_coordinates(&td) && td.touch_num > 0) {
        last_x = (lv_coord_t)td.coords[0].x;
        last_y = (lv_coord_t)td.coords[0].y;
        data->state = LV_INDEV_STATE_PR;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }

    data->point.x = 319 - last_x;
    data->point.y = 479 - last_y;
}

static bool lvgl_on_trans_done(esp_lcd_panel_io_handle_t panel_io,
                               esp_lcd_panel_io_event_data_t *edata,
                               void *user_ctx)
{
    (void)panel_io;
    (void)edata;
    lv_disp_drv_t *drv = (lv_disp_drv_t *)user_ctx;
    if (drv != NULL) {
        lv_disp_flush_ready(drv);
    }
    return false;
}

static void lvgl_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_map)
{
    bsp_display_set_trans_done_cb(lvgl_on_trans_done, drv);
    esp_err_t ret = esp_lcd_panel_draw_bitmap(lcd_panel,
                                              area->x1, area->y1,
                                              area->x2 + 1, area->y2 + 1,
                                              color_map);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "draw_bitmap fehlgeschlagen: %s", esp_err_to_name(ret));
        lv_disp_flush_ready(drv);
    }
}

static void lvgl_rounder_cb(lv_disp_drv_t *disp_drv, lv_area_t *area)
{
    (void)disp_drv;
    area->x1 = 0;
    area->x2 = LCD_H_RES - 1;
}

static void lvgl_tick_alarm_cb(void *arg)
{
    (void)arg;
    lv_tick_inc(1);
}

void encoder_consume_to_ui(void)
{
    int32_t steps = 0;
    portENTER_CRITICAL(&s_enc_mux);
    steps = s_pending_steps;
    s_pending_steps = 0;
    portEXIT_CRITICAL(&s_enc_mux);

    if (steps != 0) {
        // Falls display_pages_encoder_step(int8_t) erwartet, auf int8_t begrenzen:
        if (steps > 127) {
            steps = 127;
        } else if (steps < -128) {
            steps = -128;
        }
        display_pages_encoder_step((int8_t)steps);
    }
}

static void gui_task(void *pvParameter)
{
    (void)pvParameter;
    ESP_LOGI(TAG, "Initialisiere LVGL, Display und Encoder...");
    lv_init();

    esp_lcd_panel_io_handle_t io_handle = NULL;
    const size_t max_transfer_sz = LCD_H_RES * LCD_V_RES * sizeof(uint16_t);
    bsp_display_init(&io_handle, &lcd_panel, max_transfer_sz);

    bsp_display_brightness_init();
    bsp_display_set_brightness(100);

    i2c_master_bus_handle_t i2c_bus = bsp_i2c_init();
    bsp_touch_init(i2c_bus, LCD_H_RES, LCD_V_RES, 0);


    lv_color_t *buf1 = heap_caps_malloc(LCD_H_RES * 50 * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
    lv_color_t *buf2 = heap_caps_malloc(LCD_H_RES * 50 * sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
    assert(buf1 != NULL);
    assert(buf2 != NULL);

    static lv_disp_draw_buf_t disp_buf;
    lv_disp_draw_buf_init(&disp_buf, buf1, buf2, LCD_H_RES * 50);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = LCD_H_RES;
    disp_drv.ver_res = LCD_V_RES;
    disp_drv.rounder_cb = lvgl_rounder_cb;
    disp_drv.flush_cb = lvgl_flush_cb;
    disp_drv.draw_buf = &disp_buf;
    lv_disp_drv_register(&disp_drv);

    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = lvgl_touch_read_cb;
    lv_indev_drv_register(&indev_drv);

    const esp_timer_create_args_t lvgl_tick_timer_args = {
        .callback = &lvgl_tick_alarm_cb,
        .name = "lvgl_tick"
    };
    esp_timer_handle_t lvgl_tick_timer = NULL;
    ESP_ERROR_CHECK(esp_timer_create(&lvgl_tick_timer_args, &lvgl_tick_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(lvgl_tick_timer, 1000));

    display_pages_create();

    ESP_LOGI(TAG, "GUI-Loop gestartet.");
    while (1) {
        encoder_consume_to_ui();

        static uint32_t last_ui_telem_ms = 0;
        uint32_t now_ms = lv_tick_get();
        if ((now_ms - last_ui_telem_ms) >= 100) {
            flight_data_t fd = {0};
            xp_net_get_flight_data(&fd);
            if (fd.valid) {
                display_pages_update_flight(&fd);
                display_pages_update_ap(&fd);
            }
            last_ui_telem_ms = now_ms;
        }

        uint32_t delay_ms = lv_timer_handler();
        if (delay_ms < 5) {
            delay_ms = 5;
        }
        if (delay_ms > 20) {
            delay_ms = 20;
        }
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
}

void core1_task(void)
{
    xTaskCreatePinnedToCore(gui_task, "gui_task", 8192, NULL, 2, NULL, 1);
}