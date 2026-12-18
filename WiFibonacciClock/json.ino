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

void loadDefaultPalette(void) {
  loadPaletteJson(DEFAULT_PALETTE, "RGB");
}

void loadDefaultSettings(void) {
  loadSettingsJson(DEFAULT_SETTINGS, "");
}

bool loadPaletteJson(const char* json, String fileName) {
#if DEBUG
  Serial.print(fileName);Serial.print(F(": "));Serial.println(json);
#endif
  Palette palette;
  if (!parsePaletteJson(json, palette)) return false;
  palette.name = fileName;
  storePalette(palette);
  return true;
}

bool parsePaletteJson(const char* json, Palette& palette) {
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, json);
  if (error) {
#if DEBUG
    Serial.print(F("JSON parsing failed: ")); Serial.println(error.c_str());
#endif
    return false;
  }
  for (uint8_t i = 0; i < 4; i++) {
    const char* color = doc[i]; // NULL when the item is missing or not a string
    if (color == NULL) {
#if DEBUG
      Serial.println(F("Palette needs 4 colors"));
#endif
      return false;
    }
    palette.at[i] = hexToDec(color);
  }
  return true;
}

// Replaces the palette with the same name, or appends it. Returns its index.
size_t storePalette(const Palette& palette) {
  for (size_t i = 0; i < _palettesV.size(); i++) {
    if (_palettesV[i].name == palette.name) {
      _palettesV[i] = palette;
      return i;
    }
  }
  _palettesV.push_back(palette);
  return _palettesV.size() - 1;
}

bool loadSettingsJson(const char* json, String unused) {
#if DEBUG
  Serial.println(json);
#endif
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, json);
  if (error) {
#if DEBUG
    Serial.print(F("JSON parsing failed: ")); Serial.println(error.c_str());
#endif
    return false;
  }
  // A missing key keeps the current setting.
  const char* date = doc["date"];
  const char* time = doc["time"];
  const char* flashLightColor = doc["flashLightColor"];
  const char* pulseColor = doc["pulse"]["color"];
  if (flashLightColor) loadFlashLightColor(flashLightColor);
  if (pulseColor) loadPulseColor(pulseColor);
  if (date && time) loadDateTime(date, time);
  if (!doc["rainbowDelay"].isNull()) loadRainbowDelay(doc["rainbowDelay"].as<long>());
  if (!doc["pulse"]["delay"].isNull()) loadPulseDelay(doc["pulse"]["delay"].as<long>());
  if (!doc["brightness"].isNull()) loadBrightness(doc["brightness"].as<int>());
  if (!doc["mode"].isNull()) loadMode(doc["mode"].as<int>());
  if (!doc["palette"].isNull()) loadPalette(doc["palette"].as<int>());
  if (!doc["random"]["delay"].isNull()) loadRandomDelay(doc["random"]["delay"].as<long>());
  if (!doc["random"]["ease"].isNull()) loadRandomEase(doc["random"]["ease"].as<long>());
  return true;
}

// Returns false, leaving an empty string, when the JSON does not fit the buffer.
bool printJsonTo(JsonDocument& doc, char* buffer, size_t bufferSize) {
#if DEBUG
  serializeJsonPretty(doc, Serial); Serial.println();
#endif
  if (measureJson(doc) >= bufferSize) {
#if DEBUG
    Serial.println(F("JSON output does not fit its buffer"));
#endif
    if (bufferSize > 0) buffer[0] = 0;
    return false;
  }
  serializeJson(doc, buffer, bufferSize);
  return true;
}

bool printSettingsJsonTo(char* buffer, size_t bufferSize) {
  char pulseColor[7], flashLightColor[7], dateTime[20];
  decToHex(_settings.pulseColor, pulseColor, sizeof(pulseColor));
  decToHex(_settings.flashLightColor, flashLightColor, sizeof(flashLightColor));
  formatDateTime(_clock.GetDateTime(), 'T', dateTime, sizeof(dateTime));
  JsonDocument doc;
  doc["dateTime"] = dateTime;
  doc["flashLightColor"] = flashLightColor;
  doc["rainbowDelay"] = (long)_settings.rainbowDelay;
  doc["mode"] = _settings.mode;
  doc["brightness"] = noBrightnessMode(_settings.mode) ? _brightnessBackup : _settings.brightness;
  doc["palette"] = _settings.palette;
  doc["pulse"]["color"] = pulseColor;
  doc["pulse"]["delay"] = (long)_settings.pulseDelay;
  doc["random"]["delay"] = (long)_settings.randomDelay;
  doc["random"]["ease"] = (long)_settings.randomEase;
  return printJsonTo(doc, buffer, bufferSize);
}

bool printPaletteJsonTo(const Palette& palette, char* buffer, size_t bufferSize) {
  char color[7];
  JsonDocument doc;
  for (uint8_t i = 0; i < 4; i++) {
    decToHex(palette.at[i], color, sizeof(color));
    doc.add(color); // char* values are copied into the document
  }
  doc.add(palette.name);
  return printJsonTo(doc, buffer, bufferSize);
}
