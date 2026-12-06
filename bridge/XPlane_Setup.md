# X-Plane 11 Setup & HID / UDP Configuration

This guide covers the X-Plane 11 configuration for both hardware/firmware generations in this repository:
- **v1.0:** RP2040 composite USB device (HID + CDC) with Python bridge & NASA X-Plane Connect (XPC)
- **v2.0:** Decoupled dual-MCU setup — RP2040 as standalone USB HID joystick + ESP32-S3 display communicating directly via Wi-Fi/UDP (no Python bridge or XPC plugin required)

---

## 1. Prerequisites & Installation (v1.0 Only)

> **Note:** Skip this section if you are using **v2.0**.

1. **Install Python:** Install a current Python interpreter on Windows.
2. **Install NASA X-Plane Connect (XPC v1.2.1):**
   - Download **X-Plane Connect (v1.2.1)** from NASA and extract the archive.
   - Copy the `xpcPlugin` folder (containing `win.xpl`) into `<X-Plane 11 Installation Folder>\Resources\Plugins` and rename it to `XPC`.
   - Open `cmd` in the extracted folder containing `setup.py` and run:
     ```bash
     pip install .
     ```
3. **Enable Plugin in X-Plane 11:**
   - Open a flight in X-Plane 11, go to **Plugins → Show Plugin Admin**, and enable **X-Plane Connect**.

---

## 2. ESP32-S3 Wi-Fi & UDP Firmware Configuration (v2.0 Only)

> **Note:** Skip this section if you are using **v1.0**.

1. **Configure Wi-Fi Credentials:**
   Open `modular-flight-deck-xplane/firmware/esp32-s3-v2-display/main/xplane_net.h` and set your router credentials:
   ```c
   #define WIFI_SSID "ENTER ROUTER NAME"
   #define WIFI_PASS "ENTER PASSWORD"
   ```

2. **Configure X-Plane PC IP Address:**
   Open `modular-flight-deck-xplane/firmware/esp32-s3-v2-display/main/xplane_net.c` and update `XP_PC_IP` with the local IP address of the PC running X-Plane 11:
   ```c
   #define XP_PC_IP "192.168.178.xxx"
   ```

3. **Find the ESP32-S3 IP Address:**
   Flash and start the ESP32-S3 firmware and open the **ESP-IDF Monitor**. Look for the log output:
   ```text
   IP erhalten: 192.168.178.xxx
   ```
   Note down this IP address for the X-Plane 11 UDP configuration in the next step.

---

## 3. UDP Configuration (v1.0 & v2.0)

In X-Plane 11, go to **Settings → Data Output**, enable **Network via UDP**, and configure the target address and port depending on your version:

- **v1.0 (Local Python Bridge):**
  - **IP Address:** `127.0.0.1`
  - **Port:** `49000`
- **v2.0 (ESP32-S3 Display over Wi-Fi):**
  - **IP Address:** `<ESP32-S3 IP from ESP-IDF Monitor>` (e.g. `192.168.178.xxx`)
  - **Port:** `49000`

Enable **Network via UDP** for the following indices:

| Index | Data to Output |
| :---: | :--- |
| `3` | Speeds |
| `4` | Mach, VVI, g-load |
| `11` | Flight controls aileron/elevator/rudder |
| `13` | Trim, flap, stats & speedbrakes |
| `14` | Gear & Brakes |
| `17` | Pitch, roll & headings |
| `20` | Latitude, longitude & altitude |
| `26` | Throttle (actual) |
| `29` | Mixture Setting |
| `117` | Autopilot modes |
| `118` | Autopilot values |

---

## 4. HID Joystick & Button Mapping (v1.0 & v2.0)

The USB HID axis and button mappings are identical for both versions:

### Axes

| Axis | X-Plane 11 Assignment |
| :---: | :--- |
| `Axis 0` | View up/down |
| `Axis 1` | View left/right |
| `Axis 2` | Mixture |
| `Axis 3` | Throttle |
| `Axis 4` | Yaw |
| `Axis 5` | Pitch |
| `Axis 6` | Roll |

### Buttons

| Button | X-Plane 11 Assignment |
| :---: | :--- |
| `Btn 0` | Hold Brakes Maximum |
| `Btn 1` | *(Unassigned)* |
| `Btn 2` | Flaps up a notch |
| `Btn 3` | Flaps down a notch |
| `Btn 4` | Avionics toggle |
| `Btn 5` | Engage Starters |
| `Btn 6` | Batteries all toggle |
| `Btn 7` | Generators all toggle |
| `Btn 8` | Zoom in |
| `Btn 9` | Zoom out |
| `Btn 10` | Toggle Brakes regular effort |
| `Btn 11` | Autopilot heading-select |
| `Btn 12` | Autopilot altitude select or hold |
| `Btn 13` | Autopilot vertical speed, at current VSI |
| `Btn 14` | Autopilot VOR/LOC arm |
| `Btn 15` | Servos toggle |

---

## 5. Running the Bridge (v1.0 Only)

- **v1.0:** Start the Python bridge script to receive telemetry data and exchange autopilot values with X-Plane 11.
- **v2.0:** No bridge script needed — once powered and connected to Wi-Fi, the ESP32-S3 exchanges UDP packets directly with X-Plane 11[cite: 5].
