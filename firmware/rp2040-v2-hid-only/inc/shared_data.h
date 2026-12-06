#pragma once

// =============================================================================
//  shared_data.h  -  Data structures shared between Core 0 and Core 1
//
//  Access rules:
//    g_flight_data   -> written by Core0 (from USB CDC), read by Core1 (display)
//    g_input_state   -> written by Core0 (polling),     read by Core0 (USB HID)
//    g_ap_settings   -> written by Core1 (display/UI),  read by Core0 (USB CDC)
//
//  Each structure is protected by its own mutex from pico_sync.
//  The FIFO is used only for triggering the sync handshake.
// =============================================================================

#include <stdint.h>
#include <stdbool.h>
#include "pico/sync.h"

// -----------------------------------------------------------------------------
//  Input state: physical controls -> Core0 polling -> USB HID report
// -----------------------------------------------------------------------------
typedef struct {
    // Analog axes, normalised to [-32767 .. +32767]
    int16_t  aileron;           // Flightstick X  (ADC2 ch0)
    int16_t  elevator;          // Flightstick Y  (ADC2 ch1)
    int16_t  rudder;            // Rudder slider  (ADC1 ch0)
    // Throttle and mixture use [0 .. 32767] (unipolar)
    int16_t  throttle;          // Throttle slider (ADC1 ch1)
    int16_t  mixture;           // Mixture slider  (ADC1 ch2)
    // Camera joystick via MUX
    int16_t  cam_x;             // Camera X (MUX ch11)
    int16_t  cam_y;             // Camera Y (MUX ch10)

    // Digital inputs (true = active/pressed)
    bool     parking_brake;     // MUX ch0
    bool     gear_down_cmd;     // MUX ch1
    bool     flaps_up;          // MUX ch2
    bool     flaps_down;        // MUX ch3
    bool     brake_right;       // MUX ch4
    bool     engine_start;      // MUX ch5
    bool     brake_left;        // MUX ch6
    bool     cam_center;        // MUX ch7
    bool     cam_zoom_in;       // MUX ch8
    bool     cam_zoom_out;      // MUX ch9
    bool     brake_hold;        // ADC1 ch3  (held brake button)
} input_state_t;

// -----------------------------------------------------------------------------
//  Global shared instances  (defined in shared_data.c)
// -----------------------------------------------------------------------------
extern input_state_t  g_input_state;
