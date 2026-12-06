// =============================================================================
//  usb_hid.c  -  USB HID send and CDC receive/send implementation
// =============================================================================

#include "usb_hid.h"
#include "config.h"
#include "tusb.h"
#include <string.h>

// ---------------------------------------------------------------------------
//  Checksum: XOR of every byte starting after the 2-byte header
// ---------------------------------------------------------------------------
uint8_t usb_checksum(const uint8_t *data, size_t len)
{
    uint8_t csum = 0;
    for (size_t i = 2; i < len; i++) {
        csum ^= data[i];
    }
    return csum;
}

// ---------------------------------------------------------------------------
//  HID report transmission
// ---------------------------------------------------------------------------
bool usb_hid_send_report(const hid_joystick_report_t *report)
{
    if (!tud_hid_ready()) return false;
    return tud_hid_report(HID_REPORT_ID_JOYSTICK, report, sizeof(*report));
}

// ---------------------------------------------------------------------------
//  TinyUSB HID callbacks (required by TinyUSB even if unused)
// ---------------------------------------------------------------------------
void tud_hid_set_report_cb(uint8_t itf, uint8_t report_id,
                            hid_report_type_t report_type,
                            uint8_t const *buffer, uint16_t bufsize)
{
    (void)itf; (void)report_id; (void)report_type;
    (void)buffer; (void)bufsize;
}

uint16_t tud_hid_get_report_cb(uint8_t itf, uint8_t report_id,
                                hid_report_type_t report_type,
                                uint8_t *buffer, uint16_t reqlen)
{
    (void)itf; (void)report_id; (void)report_type;
    (void)buffer; (void)reqlen;
    return 0;
}
