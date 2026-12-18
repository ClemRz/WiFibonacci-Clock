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

void loadDateTime(const char* date, const char* time) {
  _clock.SetDateTime(RtcDateTime(date, time));
  refreshIfModeIs(CLOCK_MODE);
}

// Writes dt as "Y-m-d<separator>H:i:s", e.g. "2017-03-14T15:09:26".
void formatDateTime(const RtcDateTime& dt, char separator, char* out, size_t outSize) {
  snprintf(out, outSize, "%04d-%02d-%02d%c%02d:%02d:%02d",
           dt.Year(), dt.Month(), dt.Day(), separator, dt.Hour(), dt.Minute(), dt.Second());
}
