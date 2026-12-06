# v2.0-beta Architecture, Wired Prototype Plan & Testing

This document outlines the **v2.0-beta** architecture, the wired prototype test setup built on existing hardware, and test results/observations from bring-up[cite: 6].

---

## Architecture Overview & Key Differences from v1.0

The underlying hardware topology of the satellite boards (Center, Left, and Right) remains the same as in **v1.0**, while display, UI/encoder handling, and simulator network communication move to an integrated display controller[cite: 6]:

- Integrated Display Module: A Hosyond display module with an integrated ESP32-S3 replaces the standalone resistive TFT + HR2046 touch setup driven directly by the RP2040[cite: 6].
- Rotary Encoder on ESP32-S3: The rotary encoder is mounted on a small adapter board that plugs onto the TFT display's female header and connects via a 4-wire harness to the display's header (2 GPIO pins, GND, and 3.3V) rather than being routed directly on the RP2040 board; the encoder pushbutton is planned to remain unconnected.
- RP2040 Role Reduction & UART Link: Because the display's SPI interface is no longer used on the RP2040 side, **GPIO16** and **GPIO17** on the Pico are repurposed as a UART interface to the ESP32-S3 display module. The RP2040 focuses on USB HID flight controls while forwarding toggle/key state information over UART where needed.
- Wi-Fi Telemetry & Autopilot Sync on ESP32-S3: The ESP32-S3 receives telemetry directly over Wi-Fi and exchanges autopilot commands/values over Wi-Fi with X-Plane 11 (no Python bridge or XPC plugin required)[cite: 5, 6].
- Flexible Autopilot Button Path: Autopilot buttons can either be sent directly as UDP commands from the ESP32-S3 to X-Plane 11 or forwarded over UART to the Pico to be emitted as USB HID key presses[cite: 6].

### v2.0-beta Block Diagram

```mermaid
flowchart TB
    subgraph ESP["Hosyond ESP32-S3 Display Module"]
        ESP32["ESP32-S3 + Integrated Display/Touch"]
        ENC_V2["Rotary Encoder (via Adapter Board & 4-Pin Cable)"]
    end

    subgraph RP["Existing Central Board (RP2040)"]
        RP2040["RP2040 (USB HID + UART)"]
        SAT_ALL["Center, Left & Right Satellite Boards"]
    end

    subgraph XPlane[X-Plane 11]
        WIFI["Wi-Fi / UDP (Telemetry & Autopilot)"]
        USB_HID["USB Host (USB HID)"]
    end

    ENC_V2 --> ESP32
    ESP32 <-->|"Wi-Fi / UDP"| WIFI
    ESP32 <-->|"UART (GPIO16/GPIO17: AP / Gear State)"| RP2040
    SAT_ALL <-->|"Satellite Interfaces"| RP2040
    RP2040 -->|"Native USB HID"| USB_HID
```

## Wired Prototype Test Setup

For initial bring-up, the Hosyond ESP32-S3 module is wired to the existing hardware setup without ordering a new PCB revision first[cite: 6]:

- Adapter & Cabling: A small board carrying the rotary encoder plugs into the TFT display's female header (in order to use the Pico's GPIO16 and GPIO17 as a UART interface) and has two soldered 4-wire cables: one connects to the display's UART interface, and the other connects to a display header with 2 GPIO pins, GND, and 3.3V for the encoder.
- Power Supply in Current Test Setup: The Pico remains connected to the PC via USB as before, while the ESP32-S3 display is powered separately via a **5V power supply** (VBUS on the Pico was not accessible in this setup).
- Open Power Test: Verify whether the **5V line on the display's UART connector** supplies enough current for the ESP32-S3 display in normal operation so a separate USB cable/power supply is no longer needed later.
- Reference Photo: A photo of the test setup is planned to be added to the documentation.

## Testing & Bring-Up Notes

Observations from testing the wired prototype with `rp2040-v2-hid-only` and `esp32-s3-v2-display`[cite: 6]:

- Display Readability & Viewing Angles: The Hosyond display's viewing angles make reading telemetry data and adjusting autopilot settings noticeably more comfortable than the previous TFT panel.
- Update Rate: While v1.0 reached at most **2 FPS** due to limited display-update compute throughput, the ESP32-S3 display reaches up to **5 FPS** over Wi-Fi/UDP.
- Touch Responsiveness: The touch panel works reliably without requiring repeated presses, even while unmounted during the test setup.
- Landing Gear Toggle via UART: Because X-Plane 11 provides only a toggle action or separate up/down actions for landing gear while the panel uses a physical toggle switch, v1.0 sent switch state via UDP from the Pico/bridge; in v2.0, the Pico sends the switch state over UART to the ESP32-S3 display, which handles UDP communication with X-Plane reliably.
- Autopilot Buttons (UDP vs. UART -> HID): Sending autopilot buttons directly as UDP commands from the ESP32-S3 to X-Plane works reliably, and forwarding them over UART to the Pico for USB HID key presses works just as well.
