#pragma once
#include <Arduino.h>

// RTC PCF85063: persistent clock while the board has power.
bool rtcBegin();
uint32_t rtcEpoch();             // Unix seconds (UTC); 0 if RTC has no valid time
void rtcSetEpoch(uint32_t e);

// Compile-date floor used by NTP and BLE: __DATE__/__TIME__ treated as UTC,
// minus two days so a TZ skew cannot reject a valid stamp.
uint32_t rtcCompileFloorEpoch();
bool rtcEpochIsPlausible(uint32_t e);
// Civil date-time as UTC Unix seconds (Howard Hinnant days_from_civil).
uint32_t rtcCivilToEpoch(int year, int mon, int day, int hour, int min, int sec);

// PMU AXP2101: battery & power management
bool batBegin();
void pmuEnablePanel();           // enable BLDO1 (OLED VDD 3.3V); call before gfx->begin()
void batSetPollMs(uint32_t ms);  // adjust I2C poll interval (longer when screen is off)
int batPercent();                // 0-100, -1 if no battery connected
bool batCharging();
int batMillivolts();             // battery voltage in mV, 0 if unavailable
bool batShouldShutdown();        // discharged below safe cutoff (batcurve.h): save & power off
void batPowerOff();              // AXP2101 hardware power-off (RTC stays alive)
bool usbPresent();
bool usbPresentNow();            // uncached I2C read before entering light sleep

// AXP2101 PWR button: 4 s hold = full power-off (RTC stays alive);
// short press is captured by firmware (screen on/off).
void pwrSetup();
bool pwrShortPressed();
