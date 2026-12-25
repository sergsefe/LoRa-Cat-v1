#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <helpers/sensors/LPPDataHelpers.h>

namespace meteo {
struct Sample {
  float temp = NAN, humidity = NAN, pressure = NAN;
};

// MeshCore emits AHT temperature immediately before humidity on one channel.
// Do not replace it with the BMP280 die temperature.
inline Sample decode(LPPReader r) {
  Sample s;
  uint8_t ch, type, tc = 0;
  float t = NAN, value;
  while (r.readHeader(ch, type)) {
    if (type == LPP_TEMPERATURE) {
      if (!r.readTemperature(t)) break;
      tc = ch;
    } else if (type == LPP_RELATIVE_HUMIDITY) {
      if (!r.readRelativeHumidity(value)) break;
      if (value >= 0 && value <= 100) s.humidity = value;
      if (tc == ch && t >= -40 && t <= 85) s.temp = t;
    } else if (type == LPP_BAROMETRIC_PRESSURE) {
      if (!r.readPressure(value)) break;
      if (value >= 300 && value <= 1100) s.pressure = value;
    } else {
      r.skipData(type);
    }
  }
  return s;
}

// Each row holds five pixels, most significant pixel on the left.
static const char alphabet[] = "0123456789-.,oC%hPa";
static const uint8_t glyphs[][7] = {
  {14,17,17,17,17,17,14}, {4,12,4,4,4,4,14},
  {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
  {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
  {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
  {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14},
  {0,0,0,31,0,0,0}, {0,0,0,0,0,0,16}, {0,0,0,0,0,8,16},
  {14,10,14,0,0,0,0}, {14,17,16,16,16,17,14},
  {25,25,2,4,8,19,19}, {16,16,30,17,17,17,17},
  {30,17,17,30,16,16,16}, {0,0,14,1,15,17,15}
};

inline int width(const char* p, int scale) {
  int n = 0;
  while (*p) {
    n += (*p == ',' ? 2 : 5) * scale + 2;
    ++p;
  }
  return n - 2;
}

template<class Screen>
void text(Screen& d, int x, int y, const char* p, int sx, int sy) {
  for (; *p; ++p) {
    int i = 0;
    while (alphabet[i] && alphabet[i] != *p) ++i;
    if (!alphabet[i]) continue;
    for (int row = 0; row < 7; ++row)
      for (int col = 0; col < 5; ++col)
        if (glyphs[i][row] & (16 >> col))
          d.fillRect(x + col*sx, y + row*sy, sx, sy);
    x += (*p == ',' ? 2 : 5) * sx + 2;
  }
}

template<class Screen>
void draw(Screen& d, const Sample& s) {
  char t[12] = "--", h[12] = "--", p[12] = "----";
  if (isfinite(s.temp)) {
    int v = lroundf(s.temp * 10);
    snprintf(t, sizeof t, "%s%d,%d", v < 0 ? "-" : "", abs(v)/10, abs(v)%10);
  }
  if (isfinite(s.humidity)) snprintf(h, sizeof h, "%d", (int)lroundf(s.humidity));
  if (isfinite(s.pressure)) snprintf(p, sizeof p, "%d", (int)lroundf(s.pressure));
  int ts = 3, hs = 3;
  while (width(t, ts) + width(h, hs) + 44 > 128) {
    if (hs == 3 && width(h, hs) > 40) --hs;
    else --ts;
  }
  int x = (128 - width(t, ts) - width(h, hs) - 44)/2;
  text(d, x, 2, t, ts, 4);
  x += width(t, ts) + 2;
  text(d, x, 3, "oC", 2, 2);
  x += 30;
  text(d, x, 2, h, hs, 4);
  text(d, x + width(h, hs) + 2, 16, "%", 2, 2);
  const int ps = width(p, 4) <= 68 ? 5 : 4;
  x = (128 - width(p, ps) - 38)/2;
  text(d, x, 34, p, ps, 4);
  text(d, x + width(p, ps) + 4, 48, "hPa", 2, 2);
}
} // namespace meteo
