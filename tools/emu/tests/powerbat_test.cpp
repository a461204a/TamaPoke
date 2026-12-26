// Tests ported upstream power policy, LiPo curve, timezone helpers,
// careMistakes saturation, and backward-clock streak preservation.
#include "Arduino.h"
#include "Preferences.h"
#include "batcurve.h"
#include "power.h"
#include "clockzone.h"
#include "btpolicy.h"
#include "btheap.h"
#include "pet.h"
#include <cstdio>

uint32_t g_seed = 42;
FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
bool wasPressed = false;
uint32_t millis() { return 0; }
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void sfxPlay(uint8_t) {}

static int bad = 0;
static void ck(bool ok, const char *what) {
  printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) bad++;
}

int main() {
  // --- batcurve.h ---
  ck(batPercentFromMv(4250) == 100, "LiPo curve clamps high to 100%");
  ck(batPercentFromMv(4200) == 100, "LiPo 4200mV is 100%");
  ck(batPercentFromMv(3840) == 50, "LiPo 3840mV is 50%");
  ck(batPercentFromMv(3300) == 0, "LiPo 3300mV cutoff is 0%");
  ck(batPercentFromMv(3000) == 0, "LiPo curve clamps low to 0%");
  BatMonitor mon;
  mon.seed(60);
  int p1 = mon.sample(4100, 1000);
  ck(p1 == 60, "BatMonitor never increases during discharge");
  mon.reset();
  mon.sample(3200, 1000);
  mon.sample(3200, 2000);
  mon.sample(3200, 3000);
  ck(!mon.shutdownNeeded(10000), "no shutdown during 30s boot grace");
  ck(!mon.shutdownNeeded(30500), "no shutdown before 30s sustained low");
  ck(mon.shutdownNeeded(32000), "shutdown triggers after 30s sustained low past boot grace");

  // --- power.h ---
  PowerCtx c = { 0, false, false, false, false, false, 80, 0 };
  ck(brightnessFor(c) == 145, "awake battery brightness high=145");
  c.userDim = 1;
  ck(brightnessFor(c) == 87, "userDim=1 scales to 60% (87)");
  c.userDim = 2;
  ck(brightnessFor(c) == 43, "userDim=2 scales to 30% (43)");
  c.userDim = 0;
  c.screenOff = true;
  ck(brightnessFor(c) == 0, "screenOff forces brightness 0");
  ck(frameIntervalMs(c) == 0, "screenOff stops rendering");
  ck(lightSleepAllowed(c), "screenOff on battery allows light sleep");
  c.usb = true;
  ck(!lightSleepAllowed(c), "USB connected disables light sleep");
  c.screenOff = false; c.usb = false; c.idleMs = 301000;
  ck(dimStageFor(c.idleMs) == DIM_OFF, "301s idle enters DIM_OFF");
  ck(frameIntervalMs(c) == 1000, "DIM_OFF slows to 1 fps");
  ck(!amplifierWanted(c), "DIM_OFF turns speaker PA off");
  ck(idleSince(10, 15) == 0, "idleSince prevents tiny negative wrap");

  // --- clockzone.h ---
  uint32_t e = clockCivilEpoch(2026, 12, 20, 12, 30, 0);
  ck(e > 1767225600UL, "clockCivilEpoch produces valid 2026 timestamp");
  ck(clockEpochInWindow(e, e - 86400), "epoch inside build window accepted");
  ck(!clockEpochInWindow(e + 6u * 365u * 86400u, e), "epoch >5y ahead rejected");
  ck(clockOfflineMinutes(10000, 10000 + 600, 600000) == 0, "live minutes not double-counted as offline");
  ck(clockOfflineMinutes(10000, 10000 + 900, 300000) == 10, "true offline gap computed accurately");

  {
    Pet p; p.begin();
    p.dbgHatchAs(4, false);
    p.setClock(e);
    for (int i = 0; i < 5; ++i) p.dbgTick();
    p.syncClock(e + 900, e, 300000);
    ck(p.ageMinutes == 15, "5 live plus 10 offline minutes are applied exactly once");
    p.syncClock(e + 1200, e + 900, 300000);
    ck(p.ageMinutes == 15, "a live-only correction adds no extra time");
    p.syncClock(e + 7200, 0, 300000);
    ck(p.ageMinutes == 15, "no catch-up from a synthetic RTC seed");
    p.factoryReset();
  }

  // --- Pet: careMistakes saturation & backward clock streak ---
  Pet pet;
  pet.begin();
  pet.dbgHatchAs(25, false);
  pet.careMistakes = 255;
  pet.fullness = 0; pet.joy = 0; pet.energy = 0; pet.hygiene = 0;
  pet.dbgTick();
  ck(pet.careMistakes == 255, "careMistakes saturates at 255 instead of wrapping");

  pet.setClock(clockCivilEpoch(2026, 12, 20, 12, 0, 0));
  pet.fullness = 80; pet.joy = 80; pet.energy = 80; pet.hygiene = 80;
  pet.feedBerry(0);
  uint16_t s1 = pet.streak;
  ck(s1 >= 1, "first care sets streak >= 1");
  // Move clock backwards by 3 days: must NOT reset streak!
  pet.setClock(clockCivilEpoch(2026, 12, 17, 12, 0, 0));
  pet.feedBerry(0);
  ck(pet.streak == s1, "backward clock adjustment preserves streak");

  // Include the first daily bonus and a multi-point award at the cap.
  pet.setClock(clockCivilEpoch(2026, 12, 21, 12, 0, 0));
  uint8_t start = pet.bond;
  for (int i = 0; i < 15; i++) pet.caress();
  pet.feedBerry(25 % 3);
  ck(pet.bond == start + 20, "daily bond gain stops exactly at 20");
  Pet again; again.begin();
  again.setClock(pet.lastSeenEpoch);
  again.caress();
  ck(again.bond == start + 20, "a reboot does not refill today's bond allowance");
  again.setClock(pet.lastSeenEpoch + 86400);
  again.feedBerry(25 % 3);
  ck(again.bond == start + 26, "tomorrow's first favourite berry counts along with daily care");

  // --- btpolicy sanity ---
  ck(!btBondingAllowed(false), "boot BLE session refuses new bonds");
  ck(btBondingAllowed(true), "explicit BTPAIR allows bonding");
  ck(!btLinkMayCarryTime(true, false), "unbonded BLE link cannot set time");
  ck(btLinkMayCarryTime(true, true), "encrypted+bonded BLE link may set time");
  ck(btDropAfterAuth(false, true, false), "unbonded link dropped outside pairing window");

  printf("%s\n", bad ? "FAILURES" : "all good");
  return bad ? 1 : 0;
}
