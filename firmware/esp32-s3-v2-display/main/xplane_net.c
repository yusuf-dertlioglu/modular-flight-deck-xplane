#include "xplane_net.h"
#include "datastruct.h"
#include "display_pages.h"
#include "config.h"
#include "uart_link.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "lwip/sockets.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "nvs_flash.h"

#define WIFI_CONNECTED_BIT BIT0

#define XP_PC_IP        "192.168.178.40" // IP des X-Plane-PCs anpassen
#define XP_SEND_PORT    49000
#define XP_LISTEN_PORT  49001

static const char *WIFI_TAG = "wifi_sta";
static EventGroupHandle_t s_wifi_events = NULL;
static volatile bool s_has_ip = false;

static const char *TAG_UDP = "xp_udp";

static SemaphoreHandle_t s_fd_mutex = NULL;
static flight_data_t s_flight_data = {
    .mixture_pct = 100.0f,
    .gear_down = 1,
    .valid = false
};

static ap_settings_t s_ap_tx = {0};

static bool gear_down= true;

static void wifi_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
    (void)arg;

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        s_has_ip = false;
        xEventGroupClearBits(s_wifi_events, WIFI_CONNECTED_BIT);
        ESP_LOGW(WIFI_TAG, "WLAN getrennt, verbinde neu...");
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(WIFI_TAG, "IP erhalten: " IPSTR, IP2STR(&event->ip_info.ip));
        s_has_ip = true;
        xEventGroupSetBits(s_wifi_events, WIFI_CONNECTED_BIT);
    }
}

esp_err_t wifi_sta_start(const char *ssid, const char *password)
{
    if (ssid == NULL || ssid[0] == '\0') {
        return ESP_ERR_INVALID_ARG;
    }

    s_wifi_events = xEventGroupCreate();
    if (s_wifi_events == NULL) {
        return ESP_ERR_NO_MEM;
    }

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL, NULL));

    wifi_config_t wifi_config = {0};
    strlcpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid));
    if (password != NULL) {
        strlcpy((char *)wifi_config.sta.password, password, sizeof(wifi_config.sta.password));
    }
    wifi_config.sta.threshold.authmode =
        (password != NULL && password[0] != '\0') ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(WIFI_TAG, "Verbinde mit SSID \"%s\"...", ssid);
    return ESP_OK;
}

bool wifi_sta_is_connected(void)
{
    return s_has_ip;
}

void xp_net_get_flight_data(flight_data_t *out)
{
    if (out == NULL || s_fd_mutex == NULL) {
        return;
    }
    if (xSemaphoreTake(s_fd_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        *out = s_flight_data;
        xSemaphoreGive(s_fd_mutex);
    }
}

static void xp_parse_data_packet(const uint8_t *buf, int len)
{
    if (len < 5 + 36 || memcmp(buf, "DATA", 4) != 0) {
        return;
    }

    flight_data_t local;
    xp_net_get_flight_data(&local);

    const uint8_t *payload = buf + 5;
    int payload_len = len - 5;

    for (int offset = 0; offset + 36 <= payload_len; offset += 36) {
        int32_t row_index = 0;
        float f[8] = {0};

        memcpy(&row_index, payload + offset, sizeof(int32_t));
        memcpy(f, payload + offset + sizeof(int32_t), sizeof(f));

        switch (row_index) {
            case 3:
                local.airspeed_kts = f[0];
                break;
            case 4:
                local.vspeed_fpm = f[2];
                break;
            case 11:
                local.rudder_pct = f[2] * 100.0f;
                break;
            case 13:
                local.elev_trim = (int8_t)(f[0] * 100.0f);
                local.flaps_pos = (uint8_t)(f[3] * 100.0f);
                break;
            case 14:
                local.gear_down = (f[0] > 0.5f) ? 1 : 0;
                break;
            case 17:
                local.heading_deg = f[2];
                break;
            case 20:
                local.altitude_ft = f[2];
                break;
            case 26:
                local.throttle_pct = f[0] * 100.0f;
                break;
            case 29:
                local.mixture_pct = f[0] * 100.0f;
                break;
            case 117: {
                int hdg_mode_val = (int)f[1];
                int alt_mode_val = (int)f[2];
                local.ap_hdg_mode = (hdg_mode_val == 1) ? 1 : 0;
                local.ap_nav_mode = (hdg_mode_val == 2) ? 1 : 0;
                local.ap_alt_mode = (alt_mode_val == 6) ? 1 : 0;
                local.ap_vs_mode  = (alt_mode_val == 4) ? 1 : 0;
                local.ap_engaged  = (hdg_mode_val == 15 && alt_mode_val == 12) ? 0 : 1;
                break;
            }
            case 118:
                local.ap_heading  = (uint16_t)f[1];
                local.ap_vspeed   = (int16_t)f[2];
                local.ap_altitude = (uint32_t)f[3];
                break;
            default:
                break;
        }
    }

    local.valid = true;

    if (s_fd_mutex != NULL && xSemaphoreTake(s_fd_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
        s_flight_data = local;
        xSemaphoreGive(s_fd_mutex);
    }
}

esp_err_t xp_send_dref(int sock, const char *dataref_path, float value)
{
    uint8_t pkt[509] = {0};
    size_t path_len = strlen(dataref_path);
    if (path_len >= 500) {
        return ESP_ERR_INVALID_ARG;
    }

    memcpy(pkt, "DREF", 4);
    pkt[4] = 0x00;
    memcpy(pkt + 5, &value, sizeof(float)); // ESP32-S3 ist Little-Endian
    memcpy(pkt + 9, dataref_path, path_len);

    struct sockaddr_in dest_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(XP_SEND_PORT),
    };
    dest_addr.sin_addr.s_addr = inet_addr(XP_PC_IP);

    int sent = sendto(sock, pkt, sizeof(pkt), 0,
                      (struct sockaddr *)&dest_addr, sizeof(dest_addr));
    return (sent == (int)sizeof(pkt)) ? ESP_OK : ESP_FAIL;
}

#if AP_BTN_SEND_MODE_UDP
esp_err_t xp_send_cmnd(int sock, const char *command_path)
{
    if (sock < 0 || command_path == NULL || command_path[0] == '\0') {
        return ESP_ERR_INVALID_ARG;
    }

    size_t cmd_len = strlen(command_path);
    if (cmd_len >= 500) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t pkt[512] = {0};
    memcpy(pkt, "CMND", 4);
    pkt[4] = 0x00;
    memcpy(pkt + 5, command_path, cmd_len);
    pkt[5 + cmd_len] = '\0';

    struct sockaddr_in dest_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(XP_SEND_PORT),
    };
    dest_addr.sin_addr.s_addr = inet_addr(XP_PC_IP);

    size_t total_len = 5 + cmd_len + 1;
    int sent = sendto(sock, pkt, total_len, 0,
                      (struct sockaddr *)&dest_addr, sizeof(dest_addr));
    return (sent == (int)total_len) ? ESP_OK : ESP_FAIL;
}
#endif

static void xp_send_ap_settings(int sock, const ap_settings_t *cfg)
{
    if (sock < 0 || cfg == NULL || !cfg->changed) {
        return;
    }

    xp_send_dref(sock, "sim/cockpit2/autopilot/heading_dial_deg_mag_pilot",
                 (float)cfg->target_heading);
    xp_send_dref(sock, "sim/cockpit2/autopilot/altitude_dial_ft",
                 (float)cfg->target_altitude);
    xp_send_dref(sock, "sim/cockpit2/autopilot/vvi_dial_fpm",
                 (float)cfg->target_vspeed);
    xp_send_dref(sock, "sim/flightmodel/controls/elv_trim",
                 (float)cfg->target_elev_trim / 100.0f);

    #if AP_BTN_SEND_MODE_UDP
    switch (cfg->btnpressed) {
        case 1: // HDG
            xp_send_cmnd(sock, "sim/autopilot/heading");
            break;
        case 2: // ALT
            xp_send_cmnd(sock, "sim/autopilot/altitude_hold");
            break;
        case 3: // V/S
            xp_send_cmnd(sock, "sim/autopilot/vertical_speed");
            break;
        case 4: // NAV
            xp_send_cmnd(sock, "sim/autopilot/NAV");
            break;
        case 5: // Roter AP-Button
            xp_send_cmnd(sock, "sim/autopilot/servos_toggle");
            break;
        default:
            break;
    }
    #endif
}

static void xp_udp_core0_task(void *pvParameter)
{
    (void)pvParameter;

    while (!wifi_sta_is_connected()) {
        vTaskDelay(pdMS_TO_TICKS(200));
    }

    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (sock < 0) {
        ESP_LOGE(TAG_UDP, "Konnte UDP-Socket nicht erstellen");
        vTaskDelete(NULL);
    }

    int reuse = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    struct timeval tv = { .tv_sec = 0, .tv_usec = 200000 };
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    struct sockaddr_in listen_addr = {
        .sin_family = AF_INET,
        .sin_port = htons(XP_LISTEN_PORT),
    };
    listen_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sock, (struct sockaddr *)&listen_addr, sizeof(listen_addr)) < 0) {
        ESP_LOGE(TAG_UDP, "Bind auf Port %d fehlgeschlagen", XP_LISTEN_PORT);
        close(sock);
        vTaskDelete(NULL);
    }

    ESP_LOGI(TAG_UDP, "Lausche auf UDP Port %d...", XP_LISTEN_PORT);
    uint8_t rx_buf[2048];
    int64_t last_log_us = 0;

    #ifdef UART_LINK_ENABLE
    uart_link_init(TX_PIN, RX_PIN, 115200);
    #endif

    while (1) {
        struct sockaddr_in src_addr;
        socklen_t addr_len = sizeof(src_addr);
        int len = recvfrom(sock, rx_buf, sizeof(rx_buf), 0,
                           (struct sockaddr *)&src_addr, &addr_len);
        if (len > 0) {
            xp_parse_data_packet(rx_buf, len);
            int64_t now = esp_timer_get_time();
            if ((now - last_log_us) > 500000) {
                flight_data_t snap = {0};
                xp_net_get_flight_data(&snap);
                ESP_LOGI(TAG_UDP, "IAS: %.1f kt | ALT: %.0f ft | HDG: %.0f° | AP: %u",
                         snap.airspeed_kts, snap.altitude_ft, snap.heading_deg, snap.ap_engaged);
                last_log_us = now;
            }
        }
        
        if (display_pages_get_ap_settings(&s_ap_tx)) {
            xp_send_ap_settings(sock, &s_ap_tx);

            #ifdef UART_LINK_ENABLE
            if(s_ap_tx.btnpressed != 0){
                uart_link_send_btn_pressed(s_ap_tx.btnpressed);
            }
            #endif
        }
        #ifdef UART_LINK_ENABLE
        if(uart_link_poll_gear_state(&gear_down)){
            xp_send_dref(sock, "sim/cockpit2/controls/gear_handle_down",
                gear_down ? 1.0f : 0.0f);
        }
        #endif
    }
}

void xp_net_start_core0(void)
{
    // NVS für WLAN initialisieren
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(wifi_sta_start(WIFI_SSID, WIFI_PASS));

    s_fd_mutex = xSemaphoreCreateMutex();

    xTaskCreatePinnedToCore(
        xp_udp_core0_task,
        "xp_udp_c0",
        6144,
        NULL,
        3,
        NULL,
        0
    );
}