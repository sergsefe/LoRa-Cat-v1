#pragma once
#include <Preferences.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

namespace catCal {
struct Values {
  int16_t t, h, p; // tenths of degrees C, percentage points and hPa
};
inline Values& current() {
  static Values values = {};
  return values;
}
inline void load() {
  Preferences store;
  Values v = {};
  if (store.begin("cat-meteo", true)) {
    if (store.getBytes("v1", &v, sizeof v) == sizeof v &&
        abs(v.t)<=150 && abs(v.h)<=300 && abs(v.p)<=500) current() = v;
    store.end();
  }
}
inline float temp(float x) { return x + current().t / 10.f; }
inline float humidity(float x) {
  float h = x + current().h / 10.f;
  return h < 0 ? 0 : h > 100 ? 100 : h;
}
inline float pressure(float x) { return x + current().p / 10.f; }

inline bool parse(const char* p, int limit, int16_t& out) {
  bool neg = *p == '-';
  if (neg || *p == '+') ++p;
  if (*p < '0' || *p > '9') return false;
  int n = 0;
  while (*p >= '0' && *p <= '9') {
    n = 10*n + (*p++ - '0');
    if (n > limit) return false;
  }
  n *= 10;
  if (*p == '.' || *p == ',') {
    ++p;
    if (*p < '0' || *p > '9') return false;
    n += *p++ - '0';
  }
  if (*p || n > limit) return false;
  out = neg ? -n : n;
  return true;
}
inline bool command(const char* cmd, char* reply) {
  Values v = current();
  if (!strcmp(cmd, "reset offsets")) v = {};
  else if (strcmp(cmd, "get offsets")) {
    const char* names[] = {"set temp_offset ", "set hum_offset ", "set pressure_offset "};
    int16_t* fields[] = {&v.t, &v.h, &v.p};
    int limits[] = {150,300,500};
    int i=0;
    for (;i<3;i++) if (!strncmp(cmd,names[i],strlen(names[i]))) break;
    if (i==3) return false;
    if (!parse(cmd+strlen(names[i]),limits[i],*fields[i])) {
      sprintf(reply,"Error: +/- %d max, one decimal",limits[i]/10);
      return true;
    }
  }
  if (memcmp(&v,&current(),sizeof v)) {
    Preferences store;
    bool ok = store.begin("cat-meteo",false);
    if (ok) {
      ok = store.putBytes("v1",&v,sizeof v)==sizeof v;
      store.end();
    }
    if (!ok) { strcpy(reply,"Error: NVS write"); return true; }
    current() = v;
  }
  sprintf(reply,"> T %+.1f C, RH %+.1f pp, P %+.1f hPa",v.t/10.,v.h/10.,v.p/10.);
  return true;
}
}
