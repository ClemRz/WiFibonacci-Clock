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

bool readPalettes(void) {
  bool succeeded = true;
  Dir dir = LittleFS.openDir(PALETTES_PATH);
  while (dir.next()) {
    File palette = dir.openFile("r");
    if (!readFile(palette, loadPaletteJson)) succeeded = false;
    palette.close();
    yield();
  }
  return succeeded;
}

bool writePalette(const String& fileName, const String& json) {
  return writeTxtFile((String)PALETTES_PATH + '/' + fileName, json);
}

bool deletePalette(uint8_t index) {
  if (index >= _palettesV.size() || _palettesV.size() <= 1) return false; //keep at least one palette
  if (!deleteFile((String)PALETTES_PATH + '/' + _palettesV[index].name + ".json")) return false;
  _palettesV.erase(_palettesV.begin() + index);
  if (_settings.palette == index) {
    _settings.palette = 0;
  } else if (_settings.palette > index) {
    _settings.palette--;
  }
  refreshIfModeIs(CLOCK_MODE);
  return true;
}

bool readSettings(void) {
  bool succeeded = false;
#if DEBUG
    Serial.print(F("Opening: "));Serial.println(SETTINGS_FILE_PATH);
#endif
  File settings = LittleFS.open(SETTINGS_FILE_PATH, "r");
  succeeded = readFile(settings, loadSettingsJson);
  settings.close();
  return succeeded;
}

// Settings are not written on every change: UI controls send updates while
// being dragged. Changes only mark them dirty, and they are written once
// SETTINGS_WRITE_DELAY_MS after the last change, if they differ from the
// last written content.
void markSettingsDirty(void) {
  _settingsDirty = true;
  _settingsChangedAt = millis();
}

void handleSettingsWrite(void) {
  if (!_settingsDirty || millis() - _settingsChangedAt < SETTINGS_WRITE_DELAY_MS) return; // Rollover-safe
  _settingsDirty = false;
  char buffer[SETTINGS_JSON_SIZE] = {0};
  if (!printSettingsJsonTo(buffer, sizeof(buffer))) return;
  if (sameSettingsJson(buffer, _writtenSettings.c_str())) return;
  if (writeTxtFile(SETTINGS_FILE_PATH, buffer)) _writtenSettings = buffer;
}

// Compares two settings JSON strings, ignoring the dateTime value which
// changes every second and is not loaded back from the file.
bool sameSettingsJson(const char* a, const char* b) {
  const char* key = "\"dateTime\":\"";
  const char* da = strstr(a, key);
  const char* db = strstr(b, key);
  if (da && db && da - a == db - b && strncmp(a, b, da - a) == 0) {
    da = strchr(da + strlen(key), '"');
    db = strchr(db + strlen(key), '"');
    if (da && db) return strcmp(da, db) == 0;
  }
  return strcmp(a, b) == 0;
}

bool readFile(File file, std::function<bool (const char* json, String fileName)> callback) {
  if (file) {
    String fileName = file.name();
    size_t fileSize = file.size();
#if DEBUG
    Serial.print(F("Reading "));Serial.print(fileSize);Serial.print(F(" bytes from "));Serial.println(fileName);
#endif
    if (fileSize <= 1024) {
      String content = file.readStringUntil('\n');
      return callback(content.c_str(), getBaseName(fileName));
#if DEBUG
    } else {
      Serial.println(F("file size is too large"));
#endif
    }
#if DEBUG
  } else {
    Serial.println(F("file open failed"));
#endif
  }
  return false;
}

bool writeTxtFile(const String& path, const String& content) {
  File file = LittleFS.open(path, "w");
  if (file) {
#if DEBUG
    Serial.print(F("Writing content: "));Serial.print(content);Serial.print(F(" to: "));Serial.println(path);
#endif  //DEBUG
    file.print(content);
    file.close();
    return true;
#if DEBUG
  } else {
    Serial.print(F("file open failed: "));Serial.println(path);
#endif  //DEBUG
  }
  return false;
}

bool deleteFile(const String& path) {
  if (LittleFS.remove(path)) {
    return true;
#if DEBUG
    Serial.print(path); Serial.println(F(" deleted"));
  } else {
    Serial.print(F("file delete failed: "));Serial.println(path);
#endif  //DEBUG
  }
  return false;
}

bool format() {
#if DEBUG
  Serial.println("Formatting");
#endif
  return LittleFS.format();
}

String getBaseName(const String& fileName) {
  return fileName.substring(fileName.lastIndexOf('/') + 1, fileName.lastIndexOf('.'));
}

