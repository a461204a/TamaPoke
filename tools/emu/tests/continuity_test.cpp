// Drive real saves, not copies of a Pet. A reboot or an EXPORT/IMPORT in
// the middle of an hour must not restart that hour's timers.
#include "Arduino.h"
#include "Preferences.h"
#include "pet.h"
#include "save.h"
#include <cstdio>
uint32_t g_seed = 124;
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

static void roundTrip() {
  static uint8_t buf[2048];
  size_t n = saveExport(buf, sizeof(buf));
  nvs().clear();
  ck(n && saveImport(buf, n), "the backup restores after a wipe");
}

int main() {
  {
    nvs().clear();
    Pet p; p.begin(); p.dbgHatchAs(25, false);
    p.rename("ELEVENCHARS");
    p.renameTrainer("TRAINERNAME");
    roundTrip();
    Pet restored; restored.begin();
    ck(!strcmp(restored.nick, "ELEVENCHARS") && !strcmp(restored.trainerName, "TRAINERNAME"),
       "an exact-fit name keeps all eleven characters after export and reboot");
    Preferences prefs;
    prefs.begin("tamapoke", true);
    char small[4] = "abc";
    ck(!prefs.getString("nick", small, sizeof(small)) && !strcmp(small, "abc"),
       "a short buffer stays untouched, just like ESP32 Preferences");
    prefs.end();
  }
  {
    nvs().clear();
    Pet p; p.begin(); p.chooseStarter(4);
    p.eggTap(); p.eggTap();
    Pet reboot; reboot.begin();
    ck(reboot.isEgg(), "two taps do not hatch an egg");
    reboot.eggTap();
    ck(reboot.speciesId == 4, "the third tap hatches even after a reboot");
  }
  {
    nvs().clear();
    Pet p; p.begin(); p.dbgHatchAs(4, false);
    p.ageMinutes = 15 * MINUTES_PER_LEVEL;
    ck(p.wantEvolveButton(), "evolution is available");
    p.saveNow();
    p.declineEvolve();
    Pet reboot; reboot.begin();
    ck(reboot.canEvolveNow() && !reboot.wantEvolveButton(), "keep form survives reboot");
    reboot.ageMinutes += MINUTES_PER_LEVEL;
    ck(reboot.wantEvolveButton(), "the next level offers evolution again");
  }
  {
    nvs().clear();
    Pet p; p.begin(); p.dbgHatchAs(6, false);
    p.ageMinutes = FAREWELL_AGE_MIN;
    ck(p.wantFarewellButton(), "farewell is available");
    p.saveNow();
    p.declineFarewell();
    roundTrip();
    Pet restored; restored.begin();
    restored.ageMinutes = FAREWELL_AGE_MIN + 1439;
    ck(restored.canFarewellNow() && !restored.wantFarewellButton(), "stay together lasts a full day");
    ++restored.ageMinutes;
    ck(restored.wantFarewellButton(), "farewell returns after exactly a day");
  }
  {
    nvs().clear();
    Pet p; p.begin(); p.dbgHatchAs(4, false);
    p.fullness = 0;
    p.dbgTick();
    ck(p.careMistakes == 1, "low food causes one mistake");
    p.saveNow();
    roundTrip();
    Pet q; q.begin();
    for (int i = 0; i < 59; ++i) q.dbgTick();
    ck(q.careMistakes == 1, "restoring does not cause an extra mistake");
    q.dbgTick();
    ck(q.careMistakes == 2, "the cooldown expires after exactly 60 minutes");
  }
  {
    nvs().clear();
    Pet p; p.begin(); p.dbgHatchAs(4, false);
    p.fullness = 0;
    p.dbgTick();
    p.toggleLight();
    for (int i = 0; i < 60; ++i) p.dbgTick();
    p.toggleLight();
    p.dbgTick();
    ck(p.careMistakes == 2, "the cooldown elapsed during sleep");
    uint8_t before = p.careMistakes;
    p.setClock(1800000000);
    p.syncClock(1800000000 + 3600);
    ck(p.careMistakes == before, "offline time never adds mistakes");
    p.dbgTick();
    ck(p.careMistakes == before + 1, "offline time also counts toward the cooldown");
  }
  {
    nvs().clear();
    Pet p; p.begin(); p.dbgHatchAs(4, false);
    p.toggleLight();
    for (int i = 1; i < DEF_TRAIN_TICKS; ++i) p.dbgTick();
    p.saveNow();
    roundTrip();
    Pet q; q.begin();
    ck(q.sleeping && q.trDef == 0, "manual sleep and incomplete training survived");
    q.dbgTick();
    ck(q.trDef == 1, "one more healthy minute completes the training hour");
  }
  {
    nvs().clear();
    Pet p; p.begin(); p.dbgHatchAs(4, false);
    p.dbgRunawayReady();
    p.toggleLight();
    p.dbgTick();
    p.toggleLight();
    for (int i = 0; i < 6; ++i) p.dbgTick();
    ck(p.inTotalNeglect() && !p.canRunawayNow(), "a short sleep breaks the consecutive neglect period");
  }
  {
    nvs().clear();
    Pet p; p.begin(); p.dbgHatchAs(4, false);
    const uint32_t base = 1800000000;
    p.setClock(base);
    p.syncClock(base + 30 * 86400UL);
    ck(p.ageMinutes == 14 * 1440UL && p.level() == MAX_LEVEL, "offline catch-up stops at two weeks and level 100");
    Pet q; q.begin();
    q.syncClock(base + 30 * 86400UL);
    ck(q.ageMinutes == p.ageMinutes, "reopening at that instant adds no further minutes");
  }
  return bad ? 1 : 0;
}
