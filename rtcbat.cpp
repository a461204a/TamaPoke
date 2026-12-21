#include "batcurve.h"
#include "rtcbat.h"
#include "clockzone.h"
#include "pin_config.h"  // defines XPOWERS_CHIP_AXP2101
#include <Wire.h>
#include <SensorPCF85063.hpp>
#include <XPowersLib.h>
#include <time.h>
#include <stdio.h>
#include <string.h>

static SensorPCF85063 rtc;
static bool rtcOk = false;

static XPowersPMU pmu;
static bool pmuOk = false;

uint32_t rtcCivilToEpoch(int year, int mon, int day, int hour, int min, int sec) {
  return clockCivilEpoch(year, mon, day, hour, min, sec);
}

uint32_t rtcCompileFloorEpoch() {
  static uint32_t cached = 0;
  if (cached) return cached;
  const char *months = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char mon[4] = {0};
  int d = 0, y = 0, H = 0, M = 0, S = 0;
  if (sscanf(__DATE__, "%3s %d %d", mon, &d, &y) != 3) {
    cached = 1767225600UL + 30UL * 86400UL;
    return cached;
  }
  sscanf(__TIME__, "%d:%d:%d", &H, &M, &S);
  const char *p = strstr(months, mon);
  int mon1 = p ? (int)(p - months) / 3 + 1 : 1;
  int64_t sec = (int64_t)rtcCivilToEpoch(y, mon1, d, H, M, S);
  sec -= (int64_t)2 * 86400;
  if (sec < 0) sec = 0;
  cached = (uint32_t)sec;
  return cached;
}

bool rtcEpochIsPlausible(uint32_t e) {
  return clockEpochInWindow(e, rtcCompileFloorEpoch());
}

bool rtcBegin() {
  rtcOk = rtc.begin(Wire, IIC_SDA, IIC_SCL);
  if (!rtcOk) Serial.println("PCF85063 no detectado");
  return rtcOk;
}

uint32_t rtcEpoch() {
  if (!rtcOk) return 0;
  RTC_DateTime t = rtc.getDateTime();
  if (t.getYear() < 2025 || t.getYear() > 2120) return 0;
  // PCF85063 stores UTC (rtcSetEpoch writes via gmtime_r), independent of TZ.
  return rtcCivilToEpoch(t.getYear(), t.getMonth(), t.getDay(),
                         t.getHour(), t.getMinute(), t.getSecond());
}

void rtcSetEpoch(uint32_t e) {
  if (!rtcOk) return;
  time_t tt = e;
  struct tm tmv;
  gmtime_r(&tt, &tmv);
  rtc.setDateTime(RTC_DateTime(tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday,
                               tmv.tm_hour, tmv.tm_min, tmv.tm_sec));
}

bool batBegin() {
  pmuOk = pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL);
  if (!pmuOk) { Serial.println("AXP2101 no detectado"); return false; }
  pmu.enableBattVoltageMeasure();
  pmu.enableBattDetection();  // required so isBatteryConnect() reports accurately
  pmu.setSysPowerDownVoltage(BAT_HW_CUTOFF_MV);  // 3.1 V hardware backstop
  return true;
}

// Enable AMOLED VDD rail (BLDO1 = 3.3V) BEFORE gfx->begin().
void pmuEnablePanel() {
  if (!pmu.begin(Wire, AXP2101_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) {
    Serial.println("AXP2101 no detectado (pmuEnablePanel)");
    return;
  }
  pmu.setBLDO1Voltage(3300);
  pmu.enableBLDO1();
}

static uint32_t powerCacheT = 0;
static int cachedPct = -1;
static bool cachedCharging = false, cachedUsb = true;

static BatMonitor mon;
static bool monDischarging = false;
static uint32_t pollMs = 2000;
void batSetPollMs(uint32_t ms) { pollMs = ms; }

static void refreshPower() {
  uint32_t now = millis();
  if (powerCacheT && now - powerCacheT < pollMs) return;
  powerCacheT = now ? now : 1;
  if (!pmuOk) { cachedPct = -1; cachedCharging = false; cachedUsb = true; return; }
  bool conn = pmu.isBatteryConnect();
  cachedCharging = pmu.isCharging();
  cachedUsb = pmu.isVbusIn();
  bool discharging = conn && !cachedUsb && !cachedCharging;
  if (discharging != monDischarging) {
    mon.reset();
    mon.seed(cachedPct);  // prevent jump up from charge-inflated voltage
    monDischarging = discharging;
  }
  if (discharging) cachedPct = mon.sample((int)pmu.getBattVoltage(), now);
  else cachedPct = conn ? pmu.getBatteryPercent() : -1;
  if (cachedPct < 0 && conn) cachedPct = pmu.getBatteryPercent();
}

int batPercent() { refreshPower(); return cachedPct; }
bool batCharging() { refreshPower(); return cachedCharging; }
bool batShouldShutdown() { refreshPower(); return monDischarging && mon.shutdownNeeded(millis()); }
void batPowerOff() {
  if (pmuOk) pmu.shutdown();
  mon.reset();
}
int batMillivolts() { return pmuOk ? (int)pmu.getBattVoltage() : 0; }
bool usbPresent() { refreshPower(); return cachedUsb; }
bool usbPresentNow() { return pmuOk ? pmu.isVbusIn() : true; }

void pwrSetup() {
  if (!pmuOk) return;
  pmu.setPowerKeyPressOffTime(XPOWERS_POWEROFF_4S);
  pmu.disableIRQ(XPOWERS_AXP2101_ALL_IRQ);
  pmu.enableIRQ(XPOWERS_AXP2101_PKEY_SHORT_IRQ);
  pmu.clearIrqStatus();
}

bool pwrShortPressed() {
  if (!pmuOk) return false;
  // Read INTSTS2 directly: XPowersLib 0.3.3 getIrqStatus() turns a failed I2C
  // read (-1) into 0xFF, mimicking a short PWR press (upstream #47).
  int st = pmu.readRegister(XPOWERS_AXP2101_INTSTS2);
  if (st < 0) return false;
  bool hit = st & (XPOWERS_AXP2101_PKEY_SHORT_IRQ >> 8);
  if (hit) pmu.clearIrqStatus();
  return hit;
}
