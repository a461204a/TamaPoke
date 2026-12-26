// Interrupt badge writes at each NVS key boundary. Then test transient read
// failures with current and stale records, including the RTC save on boot.
#include "Arduino.h"
#include "Preferences.h"
#include "pet.h"
#include <cstdio>
#include <cstring>

uint32_t g_seed = 9;
FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
bool wasPressed = false;
uint32_t millis() { return 0; }
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void sfxPlay(uint8_t) {}

static const char *keys[] = {"badg", "badh", "badgX", "badhX", "badgeCopy"};
static int writesLeft, failedReads;

static bool cutPower(const char *key, bool writing) {
  return writing && !strncmp(key, "bad", 3) && writesLeft-- <= 0;
}

static bool failFirstRead(const char *key, bool writing) {
  if (writing) return false;
  for (int k = 0; k < 5; ++k) {
    if ((failedReads & (1 << k)) && !strcmp(key, keys[k])) {
      failedReads &= ~(1 << k);
      return true;
    }
  }
  return false;
}

static bool matches(const Pet &actual, const Pet &expected) {
  if (actual.speciesId != expected.speciesId) return false;
  for (int r = 0; r < GYM_REGIONS; ++r)
    for (int d = 0; d < 2; ++d)
      if (actual.badgeMask(r, d) != expected.badgeMask(r, d)) return false;
  return true;
}

static bool survivesBoot(int failures, const Pet &expected) {
  failedReads = failures;
  nvsFail = failFirstRead;
  Pet boot; boot.begin();
  nvsFail = nullptr;
  boot.syncClock(1798000000UL);
  Pet clean; clean.begin();
  return matches(boot, expected) && matches(clean, expected);
}

static bool testWin(int r, int i, int d) {
  const auto before = nvs();
  Pet prior; prior.begin();
  Pet won; won.begin();
  won.winBadge(r, i, d);
  if (!won.hasBadge(r, i, d) || !won.badgesSaved()) return false;
  const auto current = nvs();

  // The first four writes are the original keys in the order above.
  // A cut before the relevant write may lose this win, never an earlier win.
  for (int count = 0; count <= 5; ++count) {
    nvs() = before;
    Pet player; player.begin();
    writesLeft = count;
    nvsFail = cutPower;
    player.winBadge(r, i, d);
    nvsFail = nullptr;
    bool committed = count > (r ? 2 + d : d);
    Pet cold; cold.begin();
    if (player.badgesSaved() != committed || !matches(cold, committed ? won : prior)) {
      printf("FAIL after %d writes\n", count);
      return false;
    }
  }

  for (int failures = 0; failures < 32; ++failures) {
    nvs() = current;
    if (!survivesBoot(failures, won)) {
      printf("FAIL read mask %d\n", failures);
      return false;
    }
  }

  for (int stale = 0; stale < 2; ++stale) {
    for (int lost = 0; lost < 5; ++lost) {
      nvs() = current;
      for (int k = 0; k < 5; ++k) {
        if ((k == 4) != stale) continue;
        if (before.count(keys[k])) nvs()[keys[k]] = before.at(keys[k]);
        else nvs().erase(keys[k]);
      }
      if (!survivesBoot(1 << lost, won)) {
        printf("FAIL stale %s, read failure on %s\n", stale ? "mirror" : "primary", keys[lost]);
        return false;
      }
    }
  }
  nvs() = current;
  return true;
}

int main() {
  Pet game; game.begin(); game.dbgHatchAs(9, false);
  for (int i = 0; i < TRAINER_COUNT; ++i)
    for (int r = 0; r < GYM_REGIONS; ++r)
      for (int d = 0; d < 2; ++d)
        if (!testWin(r, i, d)) {
          printf("FAIL region=%d trainer=%d hard=%d\n", r, i, d);
          return 1;
        }
  printf("PASS %d badge wins, 6 cut points, 32 read masks and 10 combined faults each\n",
         TRAINER_COUNT * GYM_REGIONS * 2);
  return 0;
}
