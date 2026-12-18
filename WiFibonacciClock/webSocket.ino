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

void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  // How to:
  // send message to client:
  // webSocket.sendTXT(num, "message here");
  // send data to all connected clients:
  // webSocket.broadcastTXT("message here");
  // send message to client:
  // webSocket.sendBIN(num, payload, lenght);
  switch(type) {
    case WStype_DISCONNECTED:
#if DEBUG
      Serial.printf("[%u] Disconnected!\n", num);
#endif
      break;
    case WStype_CONNECTED:
      {
#if DEBUG
        IPAddress ip = _webSocket.remoteIP(num);
        Serial.printf("[%u] Connected from %d.%d.%d.%d url: %s\n", num, ip[0], ip[1], ip[2], ip[3], payload);
#endif
        sendPalettes(num);
        sendSettings(num);
      }
      break;
    case WStype_TEXT:
      {
        char c1[9] = {0}, c2[23] = {0}; // c1: up to 8 chars (time 01:04:05), c2: up to 22 chars (file name)
        bool sync = true;
#if DEBUG
        Serial.printf("[%u] get Text: %s\n", num, payload);
#endif
        if (length > 1 && payload[1] == '#') {
          copyPayload(payload, length, 2, 6, c1, sizeof(c1));
          switch (payload[0]) {
            case 'f': //f#123abc
              loadFlashLightColor(c1);
              break;
            case 'p': //p#123abc
              loadPulseColor(c1);
              break;
          }
        } else {
          switch (payload[0]) {
            case 'a': //amondrian.json
              copyPayload(payload, length, 1, 22, c2, sizeof(c2)); //file name is limited to 32 chars, /palettes/ + file name, i.e. file name is limited to 22 chars
              setNextFileName(c2);
              sync = false;
              break;
            case 'b': //b0001
              copyPayload(payload, length, 1, 4, c1, sizeof(c1));
              loadBrightness(atoi(c1));
              break;
            case 'c': //c["ffffff","ff0a0a","f8de00","0a0aff"]
              processPalette(num, payload + 1, length - 1);
              sync = false;
              break;
            case 'd': //d01
              copyPayload(payload, length, 1, 2, c1, sizeof(c1));
              if (deletePalette(atoi(c1))) {
                sendOrBroadcastTXT(-1, (char*)payload); //sync all clients
              } else {
                sendOrBroadcastTXT(num, "e");
                sync = false;
              }
              break;
            case 'f': //f0
              turnOffLedStrip();
              formatAndReset();
              break;
            case 'g': //g0008
              copyPayload(payload, length, 1, 4, c1, sizeof(c1));
              loadRandomEase(atoi(c1));
              break;
            case 'j': //j0008
              copyPayload(payload, length, 1, 4, c1, sizeof(c1));
              loadRandomDelay(atoi(c1));
              break;
            case 'l': //l01
              copyPayload(payload, length, 1, 2, c1, sizeof(c1));
              loadPalette(atoi(c1));
              break;
            case 'm': //m2
              copyPayload(payload, length, 1, 1, c1, sizeof(c1));
              loadMode(atoi(c1));
              break;
            case 'p': //p0008
              copyPayload(payload, length, 1, 4, c1, sizeof(c1));
              loadPulseDelay(atoi(c1));
              break;
            case 'r': //r0008
              copyPayload(payload, length, 1, 4, c1, sizeof(c1));
              loadRainbowDelay(atoi(c1));
              break;
            case 't': //tFeb 06 200901:04:05
              copyPayload(payload, length, 1, 11, c2, sizeof(c2)); //date: Feb 06 2009
              copyPayload(payload, length, 12, 8, c1, sizeof(c1)); //time: 01:04:05
              loadDateTime(c2, c1);
              break;
            case '{': //{...(settings json)
              loadSettingsJson((const char*)payload, "");
              break;
            default:
              sync = false;
              break;
          }
        }
        if (sync) syncSettings(); //sync all clients
        break;
      }
#if DEBUG
    case WStype_BIN:
      hexdump(payload, length);
      Serial.printf("[%u] BIN Not supported.\n", num);
      break;
    case WStype_ERROR:
    default:
      Serial.printf("[%u] WS error.\n", num);
#endif
  }
}

// Copies up to count bytes of payload, starting at from, into a NUL-terminated buffer.
// Never reads past length nor writes past size.
void copyPayload(const uint8_t* payload, size_t length, size_t from, size_t count, char* buffer, size_t size) {
  size_t n = 0;
  if (from < length) n = std::min(count, length - from);
  n = std::min(n, size - 1);
  memcpy(buffer, payload + from, n);
  buffer[n] = (char)0;
}

void setNextFileName(const char* name) {
  _receivedFileName = name;
}

void sendPalettes(int num) {
  for(std::vector<Palette>::iterator it = _palettesV.begin(); it != _palettesV.end(); ++it) {
    sendPalette(num, *it);
  }
}

void sendPalette(int num, const Palette& palette) {
  char buffer[PALETTE_JSON_SIZE] = {0};
  if (!printPaletteJsonTo(palette, buffer, sizeof(buffer))) return;
  sendOrBroadcastTXT(num, buffer);
}

// Broadcasts the settings to all clients and schedules their persistence.
void syncSettings(void) {
  sendSettings(-1);
  markSettingsDirty();
}

void sendSettings(int num) {
  char buffer[SETTINGS_JSON_SIZE] = {0};
  if (!printSettingsJsonTo(buffer, sizeof(buffer))) return;
  sendOrBroadcastTXT(num, buffer);
}

void sendOrBroadcastTXT(int num, const char* buffer) {
#if DEBUG
  Serial.printf(num < 0 ? "[ ] BroadcastTXT" : "[%u] SendTXT\n", num);
#endif
  if (num < 0) {
    _webSocket.broadcastTXT(buffer);
  } else {
    _webSocket.sendTXT(num, buffer);
  }
}

// Validates the received palette before writing it, then adds it or replaces the one with the same name.
void processPalette(int num, const uint8_t* json, size_t length) {
  Palette palette;
  String content;
  size_t index;
  if (length <= PALETTE_FILE_MAX_SIZE && content.concat((const char*)json, length)) {
    content.replace('\r', ' ');
    content.replace('\n', ' '); // files are read back up to the first newline
    palette.name = getBaseName(_receivedFileName);
    if (palette.name.length() > 0 && parsePaletteJson(content.c_str(), palette) && writePalette(_receivedFileName, content)) {
      index = storePalette(palette);
      refreshIfModeIs(CLOCK_MODE);
      sendPalette(-1, _palettesV[index]); //sync all clients
      return;
    }
  }
  sendOrBroadcastTXT(num, "e");
}
