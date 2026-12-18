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
 
void initSerial(void) {
  Serial.begin(9600);
  for(uint8_t t = 4; t > 0; t--) {
    Serial.printf("Boot wait [%d]...\n", t);
    Serial.flush();
    delay(1000);
  }
  Serial.println();
  Serial.setDebugOutput(true);
}

void initDS3231(void) {
#if DEBUG
  Serial.println(F("DS3231 init"));
#endif
  _clock.Begin();
  RtcDateTime compiledDateTime = RtcDateTime(__DATE__, __TIME__);
  if (!_clock.IsDateTimeValid()) {
#if DEBUG
    Serial.println(F("DS3231 lost confidence in the DateTime, assigning compilation date and time."));
    _clock.SetDateTime(compiledDateTime);
#endif
  }
  if (!_clock.GetIsRunning()) {
#if DEBUG
  Serial.println(F("DS3231 was not actively running, starting now"));
#endif
    _clock.SetIsRunning(true);
  }
  RtcDateTime now = _clock.GetDateTime();
  if (now < compiledDateTime) {
#if DEBUG
    Serial.println(F("DS3231 is older than compile time!  (Updating DateTime)"));
#endif
    _clock.SetDateTime(compiledDateTime);
#if DEBUG
  } else if (now > compiledDateTime) {
    Serial.println(F("DS3231 is newer than compile time. (this is expected)"));
  } else if (now == compiledDateTime) {
    Serial.println(F("DS3231 is the same as compile time! (not expected but all is fine)"));
#endif
  }
  _clock.Enable32kHzPin(false);
  _clock.SetSquareWavePin(DS3231SquareWavePin_ModeNone); 
#if DEBUG
  Serial.println(F("DS3231 init"));
  char dateTime[20];
  dateFormat("Y-m-d H:i:s", _clock.GetDateTime(), dateTime, sizeof(dateTime));
  Serial.println(dateTime);
#endif
}

void initLedStrip(void) {
  _ledStrip.begin();
  _ledStrip.show();
  std::fill_n(_randomBrightness, CLOCK_PIXELS, 255);
}

void initRandom(void) {
  RtcDateTime dt = _clock.GetDateTime();
  randomSeed(dt.Unix32Time());
#if DEBUG
  Serial.print(F("Random init. Number (0 to 100): ")); Serial.println(random(101));
#endif
}

void initButtons(void) {
  pinMode(BRIGHTNESS_BUTTON, INPUT_PULLUP);
  pinMode(MODE_BUTTON, INPUT_PULLUP);
}

void initAP(void) {
  WiFi.persistent(false);         // Don't write the Wi-Fi config to flash
  WiFi.mode(WIFI_AP);             // AP only: turn the station interface off
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  IPAddress myIP = WiFi.softAPIP();
#if DEBUG
  Serial.print(F("AP IP address: ")); Serial.println(myIP);
#endif
}

void initWebSocket(void) {
  _webSocket.begin();
  _webSocket.onEvent(webSocketEvent);
#if DEBUG
  Serial.println(F("WebSocket server started"));
#endif
}

void initServer(void) {
  _server.collectHeaders(F("If-None-Match"));
  _server.on("/", handleRoot);
  _server.begin();
#if DEBUG
  Serial.println(F("Web server started"));
#endif
}

void initFS(void) {
  LittleFS.begin();
  if (!digitalRead(MODE_BUTTON)) format(); //Hard reset
  loadDefaultPalette();
  if (!readPalettes()) {
#if DEBUG
    Serial.println(F("Failed reading palettes"));
#endif
  }
  if (!readSettings()) {
#if DEBUG
    Serial.println(F("Loading default settings"));
#endif
    loadDefaultSettings();
  }
}

// Serves the gzipped UI from flash. The browser revalidates it on every load
// and gets a 304 until a firmware with a different UI is flashed.
void handleRoot(void) {
#if DEBUG
  Serial.println(F("Accessing web server"));
#endif
  _server.sendHeader(F("Cache-Control"), F("no-cache"));
  _server.sendHeader(F("ETag"), F(UI_HTML_GZ_ETAG));
  if (_server.header(F("If-None-Match")) == F(UI_HTML_GZ_ETAG)) {
    _server.send(304);
    return;
  }
  _server.sendHeader(F("Content-Encoding"), F("gzip"));
  _server.send_P(200, PSTR("text/html; charset=utf-8"), (PGM_P)UI_HTML_GZ, UI_HTML_GZ_SIZE);
}
