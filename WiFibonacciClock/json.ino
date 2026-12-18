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

// The parser writes into its input, so parse a writable copy, not the literal.
void loadDefaultPalette(void) {
  char json[] = DEFAULT_PALETTE;
  loadPaletteJson(json, "RGB");
}

void loadDefaultSettings(void) {
  char json[] = DEFAULT_SETTINGS;
  loadSettingsJson(json, "");
}
 
bool loadPaletteJson(char* json, String fileName) {
#if DEBUG
  Serial.print(fileName);Serial.print(F(": "));Serial.println(json);
#endif
  Parser::JsonParser<5> parser; // one palette is 1+4*1=5 tokens
  Parser::JsonArray p = parser.parseArray(json);
  if (p.success()) {
    Palette palette;
    for (uint8_t i = 0; i < 4; i++) {
      char* color = p[i]; // NULL when the item is missing or not a scalar
      if (color == NULL) {
#if DEBUG
        Serial.println(F("Palette needs 4 colors"));
#endif
        return false;
      }
      palette.at[i] = hexToDec(color);
    }
    palette.name = fileName;
    _palettesV.push_back(palette);
    return true;
#if DEBUG
  } else {
    Serial.println(F("JSON parsing failed"));
#endif
  }
  return false;
}

bool loadSettingsJson(char* json, String unused) {
#if DEBUG
  Serial.println(json);
#endif
  Parser::JsonParser<27> parser;
  Parser::JsonObject p = parser.parse(json);
  if (p.success()) {
    // A value converts to NULL when its key is missing (or holds an object or
    // an array): keep the current setting instead of passing NULL along.
    char* v;
    char* t;
    if ((v = p["flashLightColor"]) != NULL) loadFlashLightColor(v);
    if ((v = p["pulse"]["color"]) != NULL) loadPulseColor(v);
    if ((v = p["date"]) != NULL && (t = p["time"]) != NULL) loadDateTime(v, t);
    if ((v = p["rainbowDelay"]) != NULL) loadRainbowDelay(atoi(v));
    if ((v = p["pulse"]["delay"]) != NULL) loadPulseDelay(atoi(v));
    if ((v = p["brightness"]) != NULL) loadBrightness(atoi(v));
    if ((v = p["mode"]) != NULL) loadMode(atoi(v));
    if ((v = p["palette"]) != NULL) loadPalette(atoi(v));
    if ((v = p["random"]["delay"]) != NULL) loadRandomDelay(atoi(v));
    if ((v = p["random"]["ease"]) != NULL) loadRandomEase(atoi(v));
    return true;
#if DEBUG
  } else {
    Serial.println(F("JSON parsing failed"));
#endif
  }
  return false;
}

void printSettingsJsonTo(char* buffer, size_t bufferSize) {
  char buff1[7], buff2[7], dateTime[20];
  Generator::JsonObject<2> pulse;
  decToHex(_settings.pulseColor, buff1, sizeof(buff1));
  pulse["color"] = buff1;
  pulse["delay"] = (long)_settings.pulseDelay;
  Generator::JsonObject<2> randm;
  randm["delay"] = (long)_settings.randomDelay;
  randm["ease"] = (long)_settings.randomEase;
  Generator::JsonObject<8> settings;
  decToHex(_settings.flashLightColor, buff2, sizeof(buff2));
  dateFormat("Y-m-dTH:i:s", _clock.GetDateTime(), dateTime, sizeof(dateTime));
  settings["dateTime"] = dateTime;
  settings["flashLightColor"] = buff2;
  settings["rainbowDelay"] = (long)_settings.rainbowDelay;
  settings["mode"] = _settings.mode;
  settings["brightness"] = noBrightnessMode(_settings.mode) ? _brightnessBackup : _settings.brightness;
  settings["palette"] = _settings.palette;
  settings["pulse"] = pulse;
  settings["random"] = randm;
  settings.printTo(buffer, bufferSize);
#if DEBUG
  settings.prettyPrintTo(Serial); Serial.println();
#endif
}

void printPaletteJsonTo(Palette palette, char* buffer, size_t bufferSize) {
  char buff[4][7];
  Generator::JsonArray<5> arr;
  for(uint8_t i = 0; i < 4; i++) {
    decToHex(palette.at[i], buff[i], sizeof(buff[i]));
    arr.add(buff[i]);
  }
  arr.add(palette.name.c_str());
  arr.printTo(buffer, bufferSize);
#if DEBUG
  arr.prettyPrintTo(Serial); Serial.println();
#endif
}

