#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "datastruct.h"

#define WIFI_SSID "FRITZ!Box 6660 Cable FM"
#define WIFI_PASS "77174136747912462102"

typedef struct {
    float airspeed;
    float altitude;
    float vspeed;
    float heading;
    float throttle;
    float mixture;
    float rudder;
    uint8_t gear_down;
    float flaps_pos;
    int8_t elev_trim;
    uint8_t ap_engaged;
    uint8_t ap_modes;
    int ap_heading;
    int ap_vspeed;
    int ap_altitude;
} xp_telemetry_t;

esp_err_t wifi_sta_start(const char *ssid, const char *password);
bool wifi_sta_is_connected(void);
esp_err_t xp_send_dref(int sock, const char *dataref_path, float value);
void xp_net_start_core0(void);
void xp_net_get_flight_data(flight_data_t *out);