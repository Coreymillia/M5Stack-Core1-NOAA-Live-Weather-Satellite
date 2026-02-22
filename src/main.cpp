// NOAA GOES Satellite Image Viewer — M5Stack Core 1 / Basic
// Display: ILI9341 320x240 (built-in, via M5Stack library / TFT_eSPI)
// Setup: First boot opens WeatherCore_Setup AP for configuration.
//        On subsequent boots, hold BtnA (left button) during startup to re-enter setup.
//        WiFi credentials and camera choice are persisted to NVS flash.
//        BtnC (right button) during operation cycles through camera views.

#include <M5Stack.h>
#include <WiFi.h>
#include <time.h>

// Map gfx-> calls to M5.Lcd — same trick used in Core101Matrix
#define gfx (&M5.Lcd)

#include "HTTPS.h"
#include "JPEG.h"
#include "Portal.h"

// Print a status line on screen (top bar, overwrites previous)
void showStatus(const char *msg) {
  M5.Lcd.fillRect(0, 0, M5.Lcd.width(), 20, TFT_BLACK);
  M5.Lcd.setTextColor(TFT_WHITE);
  M5.Lcd.setTextSize(1);
  M5.Lcd.setCursor(4, 6);
  M5.Lcd.print(msg);
  Serial.println(msg);
}

// Draw UTC time in the bottom-right corner (redrawn after decode and every minute)
void drawTimestamp() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;
  char buf[12];
  strftime(buf, sizeof(buf), "%H:%M UTC", &timeinfo);
  int tw = strlen(buf) * 6;
  int tx = M5.Lcd.width()  - tw - 3;
  int ty = M5.Lcd.height() - 10;
  M5.Lcd.fillRect(tx - 1, ty - 1, tw + 2, 10, TFT_BLACK);
  M5.Lcd.setTextColor(TFT_WHITE);
  M5.Lcd.setTextSize(1);
  M5.Lcd.setCursor(tx, ty);
  M5.Lcd.print(buf);
}

// JPEGDEC draw callback — TFT_eSPI uses pushImage() with little-endian RGB565
int JPEGDraw(JPEGDRAW *pDraw) {
  M5.Lcd.pushImage(pDraw->x, pDraw->y, pDraw->iWidth, pDraw->iHeight,
                   (uint16_t *)pDraw->pPixels);
  return 1;
}

void setup() {
  M5.begin(); // initialises display, serial, buttons, speaker
  M5.Lcd.fillScreen(TFT_BLACK);

  Serial.println("NOAA GOES Satellite Viewer (M5Stack Core)");

  // BtnA (left button, GPIO39) held during 3-second boot window -> open setup portal
  wcLoadSettings();

  bool showPortal = !wc_has_settings;

  if (!showPortal) {
    showStatus("Hold BtnA to change settings...");
    for (int i = 0; i < 30 && !showPortal; i++) {
      M5.update();
      if (M5.BtnA.isPressed()) showPortal = true;
      delay(100);
    }
  }

  if (showPortal) {
    wcInitPortal();
    while (!portalDone) {
      wcRunPortal();
      delay(5);
    }
    wcClosePortal();
  }

  // Connect to WiFi using saved credentials
  M5.Lcd.fillScreen(TFT_BLACK);
  WiFi.mode(WIFI_STA);
  WiFi.begin(wc_wifi_ssid, wc_wifi_pass);

  int dots = 0;
  unsigned long wifiStart = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - wifiStart > 30000) {
      char errMsg[60];
      snprintf(errMsg, sizeof(errMsg), "WiFi failed: \"%s\"", wc_wifi_ssid);
      showStatus(errMsg);
      while (true) delay(1000);
    }
    delay(500);
    char msg[48];
    snprintf(msg, sizeof(msg), "Connecting to WiFi%.*s", (dots % 4) + 1, "....");
    showStatus(msg);
    dots++;
  }
  showStatus("WiFi connected!");
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  delay(600);
}

#define UPDATE_INTERVAL  (5 * 60 * 1000)  // NOAA updates every ~5 min
#define CLOCK_INTERVAL   (60 * 1000)       // redraw timestamp every minute
unsigned long last_update = 0;
unsigned long last_clock  = 0;

void loop() {
  M5.update(); // required for button state tracking

  // BtnC (right button) brief press cycles to the next camera view
  if (M5.BtnC.wasPressed()) {
    wc_camera_idx = (wc_camera_idx + 1) % NUM_CAMERAS;
    wcSaveCameraIndex(wc_camera_idx);
    char msg[48];
    snprintf(msg, sizeof(msg), "Camera: %s", CAMERAS[wc_camera_idx].name);
    showStatus(msg);
    last_update = 0; // trigger immediate fetch
  }

  if ((last_update == 0) || (millis() - last_update > UPDATE_INTERVAL)) {
    Serial.printf("Heap: %d, PSRAM: %d\n", ESP.getFreeHeap(), ESP.getFreePsram());
    showStatus("Fetching GOES satellite image...");

    https_get_response_buf(CAMERAS[wc_camera_idx].url);

    if (https_response_buf && https_response_len > 0 &&
        jpeg.openRAM(https_response_buf, https_response_len, JPEGDraw)) {
      showStatus("Decoding...");
      jpeg.setPixelType(RGB565_BIG_ENDIAN); // TFT_eSPI pushImage sends as-is; ILI9341 expects big-endian
      // Clear image area to remove artifacts / NOAA border from previous frame
      M5.Lcd.fillRect(0, 20, M5.Lcd.width(), M5.Lcd.height() - 20, TFT_BLACK);
      jpeg.decode(CAMERAS[wc_camera_idx].x_off, CAMERAS[wc_camera_idx].y_off, 0);
      jpeg.close();
      last_update = millis();
      drawTimestamp();
    } else {
      char errMsg[60];
      snprintf(errMsg, sizeof(errMsg), "Fetch failed HTTP:%d len:%d",
               https_last_http_code, https_response_len);
      showStatus(errMsg);
      Serial.println(errMsg);
      last_update = millis() - UPDATE_INTERVAL + 60000; // retry in 60s
    }

    if (https_response_buf) {
      free(https_response_buf);
      https_response_buf = nullptr;
    }
  }

  // Redraw timestamp every minute so the clock stays current between image refreshes
  if (last_update != 0 && millis() - last_clock > CLOCK_INTERVAL) {
    drawTimestamp();
    last_clock = millis();
  }

  delay(50); // short delay keeps M5.update() responsive for button presses
}
