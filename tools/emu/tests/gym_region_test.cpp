// Regression test for multi-region gym battles and battle state resets:
//
//   * startTrainerBattle() must latch btlRegion = gymRegion so non-Kanto
//     trainers send their own 2nd+ Pokemon and award their own region's badge
//     (previously btlRegion stayed 0, turning Johto..Alola gyms into Brock).
//   * startBattle() must reset btlTrainer = -1 and btlLink = false so a
//     one-off fight after a gym battle cannot inherit gym state or badges.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "battle.h"
#include "trainers.h"
#include <cstdio>

uint32_t g_seed = 4242;
FakeSerial Serial;
FakeESP ESP;
FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }

void setup();
void startTrainerBattle(uint8_t idx, bool hard);
void startBattle(int16_t dex, uint8_t lvl);
void battleTap(int16_t x, int16_t y);

extern Pet pet;
extern uint8_t gymRegion, btlRegion, btlFoeAt, btlMenu, btlMsgCount;
extern int8_t btlTrainer;
extern uint16_t squadMask;
extern bool battleOpen, btlOver, btlWon, btlLink;
extern uint32_t btlWinUntil;
extern Combatant btlYou, btlFoe;

static int bad = 0;
static void ck(bool ok, const char *w) {
  printf("%s  %s\n", ok ? "PASS" : "FAIL", w);
  if (!ok) bad++;
}

// Play a gym battle to completion by repeatedly one-shotting the active foe
// through the real battleTap() state machine, recording every foe species seen.
static int playGymToWin(int16_t seenDex[TRAINER_TEAM_MAX]) {
  int seen = 0;
  int16_t lastIdx = -1;
  for (int step = 0; step < 200 && battleOpen; step++) {
    if (btlWinUntil) {
      battleTap(233, 296); // dismiss win screen
      break;
    }
    if ((int)btlFoeAt != lastIdx) {
      if (seen < TRAINER_TEAM_MAX) seenDex[seen++] = btlFoe.dex;
      lastIdx = btlFoeAt;
    }
    if (btlMsgCount) {
      battleTap(233, 296); // clear narration / trigger btlDoSwap()
      continue;
    }
    if (btlMenu == 0) {
      battleTap(233, 296); // FIGHT
      continue;
    }
    // Guarantee clean sweep regardless of RNG while keeping full turn/swap flow
    btlYou.hp = btlYou.maxHp;
    btlFoe.hp = 1;
    battleTap(149, 296); // Move slot 0
  }
  return seen;
}

int main() {
  setup();
  // Lv.60 Swampert-tier starter (Blastoise #9) so type chart & stats sweep cleanly
  pet.dbgHatchAs(9, false);
  pet.ivAtk = pet.ivDef = pet.ivSpe = pet.ivHp = 31;
  pet.ageMinutes = 60u * MINUTES_PER_LEVEL;
  pet.relearnFromLevel();
  pet.ceremony = CER_NONE;
  squadMask = 1;

  // 1. Hoenn Gym #1 (Roxanne): Geodude(74), Geodude(74), Nosepass(299)
  gymRegion = 2;
  startTrainerBattle(0, false);
  ck(battleOpen, "hoenn gym opens battle");
  ck(btlRegion == 2, "btlRegion latched to Hoenn (2), not Kanto (0)");
  ck(btlTrainer == 0 && !btlLink, "btlTrainer=0 and btlLink=false");
  ck(btlFoe.dex == 74, "hoenn roxanne lead is Geodude (#74)");

  int16_t hoennSeen[TRAINER_TEAM_MAX] = { 0 };
  int hoennCount = playGymToWin(hoennSeen);
  ck(btlWon && !battleOpen, "hoenn gym battle won and exited cleanly");
  ck(hoennCount == 3, "hoenn roxanne fielded all 3 pokemon (not Brock's 2)");
  ck(hoennSeen[0] == 74 && hoennSeen[1] == 74 && hoennSeen[2] == 299,
     "hoenn roxanne team was Geodude, Geodude, Nosepass (#299)");
  ck(pet.hasBadge(2, 0, false), "hoenn badge #1 awarded");
  ck(!pet.hasBadge(0, 0, false), "kanto badge #1 NOT falsely awarded");
  ck(pet.badgeCountIn(2, false) == 1 && pet.badgeCountIn(0, false) == 0,
     "badge counts isolated to Hoenn only");

  // 2. Johto Gym #1 (Falkner): Pidgey(16), Pidgeotto(17)
  gymRegion = 1;
  startTrainerBattle(0, false);
  ck(btlRegion == 1, "btlRegion latched to Johto (1)");
  int16_t johtoSeen[TRAINER_TEAM_MAX] = { 0 };
  int johtoCount = playGymToWin(johtoSeen);
  ck(btlWon && !battleOpen, "johto gym battle won");
  ck(johtoCount == 2 && johtoSeen[0] == 16 && johtoSeen[1] == 17,
     "johto falkner team was Pidgey (#16) and Pidgeotto (#17)");
  ck(pet.hasBadge(1, 0, false), "johto badge #1 awarded");
  ck(!pet.hasBadge(0, 0, false), "kanto badge #1 still untouched");

  // 3. One-off startBattle() after a gym battle resets btlTrainer & btlLink
  btlLink = true;
  startBattle(25, 10);
  ck(battleOpen && btlTrainer == -1 && !btlLink,
     "startBattle resets btlTrainer=-1 and btlLink=false");

  printf("\n%d failures\n", bad);
  return bad ? 1 : 0;
}
