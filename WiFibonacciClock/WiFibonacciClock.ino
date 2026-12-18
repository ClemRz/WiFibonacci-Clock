/*
    Copyright (C) 2017 Clément Ronzon

    This file is part of WiFibonacciClock.

    WiFibonacciClock is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    WiFibonacciClock is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with WiFibonacciClock.  If not, see <http://www.gnu.org/licenses/>.

    Source code inspired from Fibonacci Clock https://github.com/pchretien/fibo
 */

#include <Wire.h>                 // https://github.com/esp8266/Arduino/
#include <ESP8266WiFi.h>          // https://github.com/esp8266/Arduino/
#include <WiFiClient.h>           // https://github.com/esp8266/Arduino/
#include <ESP8266WebServer.h>     // https://github.com/esp8266/Arduino/
#include <Hash.h>                 // https://github.com/esp8266/Arduino/
#include <algorithm>              // https://github.com/esp8266/Arduino/
#include <LittleFS.h>              // https://github.com/esp8266/Arduino/
#include <RtcDS3231.h>            // https://github.com/Makuna/Rtc
#include <Adafruit_NeoPixel.h>    // https://github.com/adafruit/Adafruit_NeoPixel
#include <WebSocketsServer.h>     // https://github.com/Links2004/arduinoWebSockets
#include <ArduinoJson.h>          // https://github.com/bblanchon/ArduinoJson
#include "structures.h"           // https://github.com/ClemRz/Introduction-to-IoT#use-structures
#include "ui.h"                   // Web UI, generated from client.html by `npm run build`

// General
#define MICROSEC                  1000000L
#define MILLISEC                  1000L
#define SEC                       1L
#define MINUTE                    (unsigned int) 60L*SEC
#define HOUR                      (unsigned int) 60L*MINUTE
#define DAY                       (unsigned long) 24L*HOUR

// Debug
#define DEBUG                     0               // Debug current sketch


// Wifi (AP_SSID and AP_PASSWORD), see wifi_config.example.h
#if __has_include("wifi_config.h")
#include "wifi_config.h"
#else
#warning "wifi_config.h not found: using the default AP credentials from wifi_config.example.h"
#include "wifi_config.example.h"
#endif
static_assert(sizeof(AP_PASSWORD) - 1 >= 8 && sizeof(AP_PASSWORD) - 1 <= 63, "AP_PASSWORD must be 8 to 63 characters");

// Pins
#define SDA                       4               // I2C data
#define SCL                       5               // I2C clock
#define MODE_BUTTON               12
#define BRIGHTNESS_BUTTON         13
#define LED_DATA                  14               // Pin connected to strip's data wire

// Serial
#define DS3231_I2C_ADDRESS        0x68            // RTC I2C address

// Buttons
#define BUTTONS_SIZE              15              // Max button pin + 1
#define DEBOUNCE_DELAY_MS         10L

// Clock
#define FADING_DELAY_MS           8               // Delay between each steps
#define FADING_STEP               1               // 214 steps total means a delay of 214/1*8 = 1,712ms to fade the complete range aprox.
#define CLOCK_PIXELS              5               // Number of fisical cells
#define LEDS_SIZE                 9               // Number of LEDs
#define MODES_SIZE                6               // Number of modes
#define CLOCK_MODE                0
#define RAINBOW_CYCLE_MODE        1
#define RAINBOW_MODE              2
#define RANDOM_MODE               3
#define PULSE_MODE                4
#define FLASH_LIGHT_MODE          5

// File system configs
#define PALETTES_PATH             "/palettes"
#define PALETTE_FILE_MAX_SIZE     1024            // Larger files are not read back at boot
#define SETTINGS_FILE_PATH        "/settings.json"
#define SETTINGS_WRITE_DELAY_MS   3000L           // Settings are written this long after the last change

// JSON output buffers (worst case + NUL, with margin)
#define PALETTE_JSON_SIZE         96              // 4 colors (40 chars) + 22-char name, 44 if fully escaped: 84
#define SETTINGS_JSON_SIZE        256             // 19-char dateTime, 2 colors, 2 longs of 11 chars, 5 uint8: 211

// Defaults
#define DEFAULT_PALETTE           "[\"ffffff\",\"ff0a0a\",\"0aff0a\",\"0a0aff\"]"
#define DEFAULT_SETTINGS          "{\"mode\":0,\"brightness\":255,\"palette\":0,\"flashLightColor\":\"ffffff\",\"rainbowDelay\":40,\"pulse\":{\"color\":\"ffb330\",\"delay\":20},\"random\":{\"ease\":25,\"delay\":1750}}"

// Global variables
Settings _settings;
std::vector<Palette> _palettesV;
RtcDS3231<TwoWire> _clock(Wire);
Adafruit_NeoPixel _ledStrip = Adafruit_NeoPixel(LEDS_SIZE, LED_DATA, NEO_RGB + NEO_KHZ800);
ESP8266WebServer _server(80);
WebSocketsServer _webSocket = WebSocketsServer(81);
unsigned long
  _lastDebounceTime[BUTTONS_SIZE],
  _settingsChangedAt = 0;
MsTimer
  _timing = {0, 0},
  _timer1 = {0, 0},
  _timer2 = {0, 0},
  _fadeTimer = {0, 0};
uint8_t
  _brightnessBackup = 255,
  _randomBrightness[CLOCK_PIXELS];
uint32_t _randomColor[CLOCK_PIXELS];
int _j = 0;
bool
  _lastButtonState[BUTTONS_SIZE],
  _currentButtonState[BUTTONS_SIZE],
  _refreshLedStrip = true,
  _ledStripOn = true,
  _settingsDirty = false;
byte
  _bits[CLOCK_PIXELS],
  _hours = 0,
  _minutes = 0;
String
  _receivedFileName,
  _writtenSettings;

void setup(void) {
#if DEBUG
  initSerial();
#endif
  initButtons();
  initFS();
  initDS3231();
  initLedStrip();
  initAP();
  initWebSocket();
  initRandom();
  initServer();
}

void loop(void) {
  handleButtons();
  if (shouldRefreshLedStrip()) handleModes();
  _webSocket.loop();
  _server.handleClient();
  handleSettingsWrite();
}

