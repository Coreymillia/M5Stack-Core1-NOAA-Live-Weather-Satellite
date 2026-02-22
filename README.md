# NOAA GOES Satellite Viewer — M5Stack Core 1 / Basic

A live NOAA GOES satellite weather image viewer for the **M5Stack Core 1 (Basic)**. Connects to your WiFi via a captive portal setup screen, fetches and displays the latest GOES GeoColor satellite image every 5 minutes directly from NOAA's public CDN — no API key required. UTC clock displayed in the bottom-right corner.

![NOAA GOES-East CONUS GeoColor](https://cdn.star.nesdis.noaa.gov/GOES16/ABI/CONUS/GEOCOLOR/416x250.jpg)

---

## Features

- 🌐 **Captive portal setup** — WiFi and camera selection via your phone or PC browser on first boot
- 📡 **6 NOAA GOES satellite views** selectable from the portal or with a button press
- 🔄 **Auto-refreshes every 5 minutes** (NOAA update frequency)
- 🕐 **UTC clock** in the bottom-right corner, synced via NTP
- 💾 **Persistent settings** — WiFi credentials and camera choice saved to flash, survive reboots
- 🔘 **BtnC cycles cameras** without going back to the portal
- 🔁 **Hold BtnA on boot** to reopen the setup portal and change settings

---

## Hardware

| Component | Details |
|---|---|
| Board | M5Stack Core 1 (Basic / Gray) |
| Display | ILI9341 TFT, 320×240, built-in |
| WiFi | ESP32 built-in (2.4 GHz only) |
| Buttons | BtnA (left), BtnB (middle), BtnC (right) — on-device physical buttons |

---

## Setup

### Option 1 — Flash with M5Burner (easiest)

1. Open **M5Burner** and load `NOAAM5CORE-v1.0-MERGED.json`
2. Select your M5Stack Core 1 COM port and click **Burn**
3. Once flashed, proceed to **First Boot Setup** below

### Option 2 — Build with PlatformIO

1. Clone or download this project and open it in VS Code with PlatformIO installed
2. Build and upload:
   ```
   pio run --target upload
   ```
3. Proceed to **First Boot Setup** below

---

## First Boot Setup

On first boot (or after holding BtnA on startup), the device creates an open WiFi access point:

1. **On your phone or PC**, connect to the WiFi network:
   ```
   WeatherCore_Setup
   ```
2. Open your browser and go to:
   ```
   192.168.4.1
   ```
   > On most phones a browser page opens automatically (captive portal)

3. Fill in the form:
   - **WiFi Network Name** — your 2.4 GHz network SSID
   - **WiFi Password** — leave blank for open networks
   - **NOAA Satellite View** — choose from the dropdown

4. Tap **Save & Connect**. The portal closes, the device connects to your WiFi, and the satellite image appears within a few seconds.

> ⚠️ ESP32 supports **2.4 GHz WiFi only**. 5 GHz networks will not appear.

---

## Changing Settings After First Boot

| Action | How |
|---|---|
| **Reopen setup portal** | Hold **BtnA** (left button) within 3 seconds of powering on |
| **Cycle camera view** | Press **BtnC** (right button) while the image is displayed |

Camera selections are saved to flash immediately — the new view persists across reboots.

---

## Satellite Views

| View | Satellite | Coverage |
|---|---|---|
| **GOES-East CONUS** *(default)* | GOES-16 | Full continental US, eastern focus |
| **GOES-West CONUS** | GOES-18 | Full continental US, western focus |
| **Eastern US** | GOES-19 | Eastern seaboard + Appalachians |
| **Gulf of Mexico** | GOES-19 | Gulf Coast, Mexico, Central America |
| **Caribbean** | GOES-19 | Gulf of Mexico + Caribbean Sea |
| **Alaska** | GOES-18 | Alaska region |

All views use NOAA GeoColor imagery — free, public, updated every ~5 minutes, no authentication required.

---

## Project Structure

```
NOAAM5CORE/
├── platformio.ini
├── NOAAM5CORE-v1.0-MERGED.bin   — Ready-to-flash merged binary (M5Burner)
├── NOAAM5CORE-v1.0-MERGED.json  — M5Burner metadata
├── src/
│   └── main.cpp                 — M5Stack setup, fetch loop, JPEG decode, buttons
└── include/
    ├── Portal.h                 — Captive portal: AP setup, web UI, NVS persistence
    ├── HTTPS.h                  — WiFiClientSecure HTTPS GET with chunked transfer
    └── JPEG.h                   — JPEGDEC instance
```

---

## Dependencies

Managed automatically by PlatformIO:

| Library | Author | Purpose |
|---|---|---|
| [M5Stack](https://github.com/m5stack/M5Stack) @ ^0.4.6 | M5Stack | Display (TFT_eSPI), buttons, hardware init |
| [JPEGDEC](https://github.com/bitbank2/JPEGDEC) | bitbank2 | In-memory JPEG decoding |

---

## Credits & Acknowledgements

This project is a port and adaptation of the following open-source works:

### [WeatherCore](https://github.com/coreymillia/WeatherCore) — CYD Edition (direct upstream)

**WeatherCore** is the CYD (Cheap Yellow Display / ESP32-2432S028R) version of this project, which this M5Stack port is based on directly. The captive portal setup system (`Portal.h`), HTTPS fetch logic (`HTTPS.h`), JPEG decode pipeline, NTP UTC clock, camera list, and overall application architecture all originate from WeatherCore.

> WeatherCore itself was built for the CYD platform using the pin configuration and PlatformIO setup derived from **AntiPMatrix**, another CYD project by the same author.

### [WeatherPanel](https://github.com/moononournation/WeatherPanel) by moononournation

The original **WeatherSatelliteImage** Arduino sketch that inspired the WeatherCore project. It targets a different ESP32 board (AXS15231B QSPI 172×640 display) and fetches FY-4B satellite imagery from China's NMC weather service. The core HTTPS fetch logic (`HTTPS.h`) and JPEG decode callback pattern trace back to this project.

> Original designed for the FengYun FY-4B geostationary satellite over Asia. Adapted through WeatherCore for NOAA GOES and the CYD, then ported here to the M5Stack Core.

### [Core101Matrix](https://github.com/coreymillia/Core101Matrix) — M5Stack Port Reference

The M5Stack Core PlatformIO configuration, `M5.begin()` setup, `#define gfx (&M5.Lcd)` macro pattern, and library versions used in this project were derived from the **Core101Matrix** M5Stack project by the same author.

---

## License

This project builds on open-source work. Please respect the licenses of the upstream projects listed above.
