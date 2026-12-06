// =============================================================================
//  main.c  -  Core0 entry point
//
//  Core0 responsibilities:
//    1. Hardware init (SPI1, MUX ADC, GPIO)
//    2. Mutex + shared data init
//    3. USB init (TinyUSB)
//    4. Launch Core1
//    5. Main loop (200 Hz):
//         a. Poll all physical inputs
//         b. Trigger Core1 data sync via FIFO
//         c. Send USB HID joystick report
//         d. Receive USB CDC telemetry from PC
//         e. Forward received flight data to shared memory
// =============================================================================

#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/adc.h"
#include "hardware/gpio.h"
#include "tusb.h"

#include "config.h"
#include "shared_data.h"
#include "inc/mcp3208.h"
#include "inc/mux_hc4067.h"
#include "inc/usb_hid.h"
#include "inc/uart_link.h"

#include <string.h>

#define AP_BTN_PULSE_MS 80u

// ---------------------------------------------------------------------------
//  ADC device instances
// ---------------------------------------------------------------------------
static mcp3208_t s_adc1;   // Left Panel  (PIN_ADC1_CS)
static mcp3208_t s_adc2;   // Flightstick (PIN_ADC2_CS)

input_state_t  g_input_state;

static uint8_t  s_active_ap_btn = 0;
static uint32_t s_ap_btn_until_ms = 0;

// ---------------------------------------------------------------------------
//  Hardware initialisation for Core0 peripherals
// ---------------------------------------------------------------------------
static void hw_init(void)
{
    
    //stdio_init_all();   // needed internally by SDK even with USB stdio disabled

    // --- SPI1 for MCP3208 ADCs ---
    spi_init(SPI_ADC_PORT, SPI_ADC_SPEED_HZ);
    spi_set_format(SPI_ADC_PORT, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_set_function(PIN_ADC_MISO, GPIO_FUNC_SPI);
    gpio_set_function(PIN_ADC_SCK,  GPIO_FUNC_SPI);
    gpio_set_function(PIN_ADC_MOSI, GPIO_FUNC_SPI);

    // --- MCP3208 instances ---
    mcp3208_init(&s_adc1, SPI_ADC_PORT, PIN_ADC1_CS);
    mcp3208_init(&s_adc2, SPI_ADC_PORT, PIN_ADC2_CS);

    // --- CD74HC4067 multiplexer + RP2040 ADC ---
    mux_init();
    uart_link_init();
}

static void poll_inputs(input_state_t *in)
{
    in->parking_brake = mux_read_digital(0);
    in->gear_down_cmd = mux_read_digital(1);
    in->flaps_up      = mux_read_digital(2);
    in->flaps_down    = mux_read_digital(3);
    in->brake_right   = mux_read_digital(4);
    in->engine_start  = mux_read_digital(5);
    in->brake_left    = mux_read_digital(6);
    in->cam_center    = mux_read_digital(7);
    in->cam_zoom_in   = mux_read_digital(8);
    in->cam_zoom_out  = mux_read_digital(9);

    in->cam_y = mux_read_analog_signed(10, 2048);
    in->cam_x = mux_read_analog_signed(11, 2048);

    in->rudder   = mcp3208_read_signed(&s_adc1, 0, 2048);
    in->throttle = mcp3208_read_unsigned(&s_adc1, 1);
    in->mixture  = mcp3208_read_unsigned(&s_adc1, 2);

    uint16_t brake_raw = mcp3208_read(&s_adc1, 3);
    in->brake_hold = (brake_raw < MUX_DIGITAL_THRESHOLD);

    in->aileron  = mcp3208_read_signed(&s_adc2, 0, 2048);
    in->elevator = (int16_t)(-mcp3208_read_signed(&s_adc2, 1, 2048));
}

static uint16_t ap_btn_id_to_hid_mask(uint8_t btn_id, uint32_t now_ms)
{
    if (s_active_ap_btn != 0 && (int32_t)(now_ms - s_ap_btn_until_ms) >= 0) {
        s_active_ap_btn = 0;
    }

    switch (s_active_ap_btn) {
        case 1:  return BTN_AP_HDG;
        case 2:  return BTN_AP_ALT;
        case 3:  return BTN_AP_VS;
        case 4:  return BTN_AP_NAV;
        case 5:  return BTN_AP_TOGGLE;
        default: return 0u;
    }
}

// ---------------------------------------------------------------------------
//  Build a HID report from the current input state + AP settings
// ---------------------------------------------------------------------------
static void build_hid_report(const input_state_t *in,
                             hid_joystick_report_t *report,
                             uint32_t now_ms)
{
    report->aileron  = in->aileron;
    report->elevator = in->elevator;
    report->rudder   = in->rudder;
    report->throttle = in->throttle;
    report->mixture  = in->mixture;
    report->cam_x    = in->cam_x;
    report->cam_y    = in->cam_y;

    uint16_t btns = 0;
    if (in->parking_brake) btns |= BTN_PARKING_BRAKE;
    if (in->flaps_up)      btns |= BTN_FLAPS_UP;
    if (in->flaps_down)    btns |= BTN_FLAPS_DOWN;
    if (in->brake_right)   btns |= BTN_BRAKE_RIGHT;
    if (in->engine_start)  btns |= BTN_ENGINE_START;
    if (in->brake_left)    btns |= BTN_BRAKE_LEFT;
    if (in->cam_center)    btns |= BTN_CAM_CENTER;
    if (in->cam_zoom_in)   btns |= BTN_CAM_ZOOM_IN;
    if (in->cam_zoom_out)  btns |= BTN_CAM_ZOOM_OUT;
    if (in->brake_hold)    btns |= BTN_BRAKE_HOLD;

    btns |= ap_btn_id_to_hid_mask(s_active_ap_btn, now_ms);

    report->buttons = btns;
}

// ---------------------------------------------------------------------------
//  Main
// ---------------------------------------------------------------------------
int main(void)
{
    hw_init();
    tusb_init();

    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    bool ledon= true;
    uint32_t led_timer_ms = to_ms_since_boot(get_absolute_time());

    bool gear_initialized = false;
    bool last_gear_down = false;

    while (true) {
        // Keep TinyUSB running
        tud_task();

        uint32_t now_ms = to_ms_since_boot(get_absolute_time());

        uint8_t rx_btn_id = 0;
        if (uart_link_poll_btn_pressed(&rx_btn_id)) {
            s_active_ap_btn = rx_btn_id;
            s_ap_btn_until_ms = now_ms + AP_BTN_PULSE_MS;
        }

        poll_inputs(&g_input_state);

        if (!gear_initialized || g_input_state.gear_down_cmd != last_gear_down) {
            uart_link_send_gear_state(g_input_state.gear_down_cmd);
            last_gear_down = g_input_state.gear_down_cmd;
            gear_initialized = true;
        }

        hid_joystick_report_t report;
        build_hid_report(&g_input_state, &report, now_ms);
        usb_hid_send_report(&report);
        
        if((now_ms - led_timer_ms) >= 1000u){
            ledon= !ledon;
            gpio_put(LED_PIN, ledon);
            led_timer_ms = now_ms;
        }
    }
}