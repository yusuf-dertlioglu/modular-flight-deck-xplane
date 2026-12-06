#pragma once

// =============================================================================
//  config.h  -  Central pin and system configuration
//  Raspberry Pi Pico - Flight Simulator Panel (RP2040)
// =============================================================================

#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "pico/critical_section.h"

#define LED_PIN                 PICO_DEFAULT_LED_PIN

// --- SPI1: MCP3208 ADCs ------------------------------------------------------
#define SPI_ADC_PORT            spi1
// MCP3208 max 1.8 MHz @ Vdd = 2.7 V  /  3.6 MHz @ Vdd = 5 V
// With Pico 3.3 V supply -> safe at 1 MHz
#define SPI_ADC_SPEED_HZ         1000000U

#define PIN_ADC_MISO             8
#define PIN_ADC_SCK             10
#define PIN_ADC_MOSI            11
#define PIN_ADC1_CS              6          // Left Panel  (channels 0-3 used)
#define PIN_ADC2_CS              7          // Flightstick (channels 0-1 used)

// --- CD74HC4067 Multiplexer --------------------------------------------------
#define PIN_MUX_S0              12
#define PIN_MUX_S1              13
#define PIN_MUX_S2              14
#define PIN_MUX_S3              15
#define PIN_MUX_SIG             27          // GPIO27 = ADC channel 1
#define MUX_ADC_CHANNEL          1          // passed to adc_select_input()

// Settling time for the sample-and-hold capacitor after channel switch.
// 50 us is safe for typical RC combinations on the ADC input.
#define MUX_SETTLE_US           50

// Number of MUX channels in use
#define MUX_DIGITAL_CHANNELS    10          // Ch 0-9  -> digital (pull-up)
#define MUX_ANALOG_CHANNELS      2          // Ch 10-11 -> analog (joystick)
#define MUX_TOTAL_CHANNELS      12

// ADC mid-scale threshold for digital detection (12-bit ADC -> 0..4095)
#define MUX_DIGITAL_THRESHOLD   2048        // below = pressed

// --- Rotary Encoder (Core 1, interrupt-driven) -------------------------------
#define PIN_ENC_CW               1          // Clockwise pulse      -> GPIO1
#define PIN_ENC_CCW              0          // Counter-clockwise    -> GPIO0
#define PIN_ENC_BTN              2          // Push button          -> GPIO2

// --- Timing ------------------------------------------------------------------
// Core0 main loop target period (input polling rate)
#define INPUT_LOOP_US           5000U       // 5 ms = 200 Hz

// --- USB HID report ID -------------------------------------------------------
#define HID_REPORT_ID_JOYSTICK   1
