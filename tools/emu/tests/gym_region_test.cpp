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
#include "i18n.h"
#include <cstdio>
#include <cstring>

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
void onTap(int16_t x, int16_t y);
extern bool gymOpen, gymPick, gymHard, playerOpen;
void startTrainerBattle(uint8_t idx, bool hard);
void startBattle(int16_t dex, uint8_t lvl);
void battleTap(int16_t x, int16_t y);

extern Pet pet;
extern uint8_t gymRegion, btlRegion, btlFoeAt, btlMenu, btlMsgCount, btlSquadN, btlSquadAt;
extern int8_t btlTrainer, btlSwapWho;
extern uint16_t squadMask;
extern bool battleOpen, btlOver, btlWon, btlLink;
extern uint32_t btlWinUntil;
extern Combatant btlYou, btlFoe;
extern char btlMsg[6][80];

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

// Replay the reported 2/8, 4/8, 1/8 -> 0/8, 0/8, 0/8 cold boot. Reset the
// volatile selection explicitly before running the real setup() path again.
static void checkGymBoot() {
  pet.dbgHatchAs(9, false);
  gymOpen = gymPick = true;
  onTap(233, 136); // Kanto
  onTap(233, 80);  // difficulty pill
  ck(gymHard, "can switch from easy to hard");
  gymOpen = false;
  const int counts[] = {2, 4, 1};
  for (int r = 0; r < 3; ++r)
    for (int i = 0; i < counts[r]; ++i) pet.winBadge(r, i, gymHard);
  gymHard = false;
  setup();
  ck(gymHard && pet.gymBadgeCountIn(0, gymHard) == 2 &&
     pet.gymBadgeCountIn(1, gymHard) == 4 && pet.gymBadgeCountIn(2, gymHard) == 1 &&
     pet.badgeCount(false) == 0, "reboot keeps hard selected and all seven badges in place");

  nvs().erase("gymHard"); // old firmware did not store the selection
  gymHard = false;
  setup();
  ck(gymHard, "a legacy save with only hard badges opens on hard");
  gymOpen = true;
  onTap(233, 80);
  gymOpen = false;
  ck(!gymHard && nvs().count("gymHard"), "switching back to easy saves immediately");
  gymHard = true;
  setup();
  ck(!gymHard && pet.badgeCount(true) == 7 && !pet.badgeCount(false),
     "an explicit easy selection wins over the legacy fallback");

  playerOpen = true;
  const uint8_t avatar = pet.avatar;
  onTap(233, 100);
  playerOpen = false;
  Pet reboot;
  reboot.begin();
  ck(pet.avatar != avatar && reboot.avatar == pet.avatar, "avatar tap survives immediate reboot");
  pet.factoryReset();
  setup();
  ck(!gymHard && !pet.badgeCount(true) && !pet.badgeCount(false), "wipe clears both ladders and difficulty");
}

void render();
void onSwipe(int dir);
extern bool pickOpen, movePickOpen;
extern uint8_t pickTrainer, movePickSlot, movePickParty, movePickPage, rpickPage;

// Read with a fresh handle after every win, without rebooting the live player
// or triggering an extra save. A closed handle used to break ALL later writes.
static void checkKantoStreak() {
  pet.dbgHatchAs(26, false); // one live Lv.48 team member
  pet.ageMinutes = 47u * MINUTES_PER_LEVEL;
  pet.moves[0] = MV_TACKLE;
  pet.moves[1] = 0;
  pet.lastLearnLevel = pet.level(); // no pending level-up moves on load
  pet.saveNow();
  gymHard = false;
  for (int i = 0; i < 6; ++i) {
    gymOpen = gymPick = true;
    rpickPage = 0;
    onTap(233, 136); // Kanto
    if (i == 5) onSwipe(-1); // next page
    render();
    onTap(233, 132 + 50 * (i % 5));
    render();
    ck(pickOpen && pickTrainer == i && (squadMask & 1), "trainer tap opens squad with live pet");
    onTap(300, 372);
    render();
    const uint8_t cap[] = {14, 21, 24, 29, 43, 43};
    ck(battleOpen && btlTrainer == i && btlYou.dex == 26 && btlYou.level == cap[i] &&
       pet.ageMinutes == 47u * MINUTES_PER_LEVEL, "cap applies only to the battle copy");
    int16_t seen[TRAINER_TEAM_MAX] = {};
    ck(playGymToWin(seen) && btlWon && !battleOpen, "won the selected easy gym");
    if (!i) {
      movePickSlot = 1;
      movePickParty = movePickPage = 0;
      movePickOpen = true;
      onTap(233, 100); // first relearnable move
      ck(!movePickOpen && pet.moves[1] != 0, "edited moves after first battle");
    }
    Pet cold;
    cold.begin();
    printf("Kanto %d: live %d, cold %d, move %d -> %d\n", i + 1,
           pet.gymBadgeCountIn(0, false), cold.gymBadgeCountIn(0, false), pet.moves[1], cold.moves[1]);
    ck(pet.badgesSaved() && cold.badgeMask(0, false) == (1u << (i + 1)) - 1 && !cold.badgeCount(true),
       "all easy badges already persisted before next gym");
    ck(!memcmp(cold.moves, pet.moves, sizeof(pet.moves)), "edited moves survive cold load");
  }
}

int main() {
  setup();
  checkKantoStreak();
  pet.factoryReset();
  setup();
  checkGymBoot();
  // Lv.60 Blastoise (#9) so type chart & stats sweep cleanly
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

  // 3. One-off startBattle() resets btlTrainer & btlLink and prints S_BTL_WIN on win
  btlLink = true;
  startBattle(10, 5);
  ck(battleOpen && btlTrainer == -1 && !btlLink,
     "startBattle resets btlTrainer=-1 and btlLink=false");
  btlYou.hp = btlYou.maxHp;
  btlFoe.hp = 1;
  battleTap(233, 296); // FIGHT
  battleTap(149, 296); // Move 0 -> win
  bool sawWin = false, sawLose = false;
  for (uint8_t i = 0; i < btlMsgCount; i++) {
    if (strstr(btlMsg[i], T(S_BTL_WIN))) sawWin = true;
    if (strstr(btlMsg[i], T(S_BTL_LOSE))) sawLose = true;
  }
  ck(btlWon && sawWin && !sawLose, "one-off startBattle victory prints S_BTL_WIN, not S_BTL_LOSE");
  battleOpen = false; btlOver = false; btlMsgCount = 0;

  // 4. gymBadgeCountIn() caps at 8 even after beating all 13 trainers (incl. E4 & Champion)
  for (uint8_t t = 0; t < TRAINER_COUNT; t++) pet.winBadge(0, t, false);
  ck(pet.badgeCountIn(0, false) == 13 && pet.gymBadgeCountIn(0, false) == 8,
     "gymBadgeCountIn stays 8/8 after beating Elite 4 & Champion");

  // 5. Full 6-mon squad: switch to slot 5 via 2x3 UI, then faint -> swaps to surviving slot 0!
  const int16_t pmon[5] = {6, 25, 94, 131, 143};
  for (int i = 0; i < 5; i++) {
    PartyMon m; m.dex = pmon[i]; m.level = 50;
    m.ivAtk = m.ivDef = m.ivSpe = m.ivHp = 25; m.moves[0] = 1;
    party.add(m);
  }
  squadMask = 0xFFFF;
  gymRegion = 2;
  startTrainerBattle(0, false);
  ck(btlSquadN == 6, "full team battle brings all 6 squad pokemon");
  btlMenu = 2;
  // Row 2, col 1 of 2x3 compact grid: x = 69+168=237 (center 317), y = 268+74=342 (center 358)
  battleTap(317, 358);
  if (btlMsgCount) battleTap(233, 296);
  ck(btlSquadAt == 5, "compact 2x3 switch menu reaches 6th pokemon (slot 5)");

  // Faint slot 5 while slots 0..4 are alive -> must swap to slot 0, NOT instant defeat
  btlYou.hp = 1; btlYou.base[SI_ATK] = 1; btlYou.base[SI_SPA] = 1;
  btlFoe.hp = btlFoe.maxHp; btlFoe.base[SI_ATK] = 999; btlFoe.base[SI_SPA] = 999; btlFoe.base[SI_SPE] = 999;
  battleTap(233, 296); // FIGHT
  battleTap(149, 296); // Move 0 -> slot 5 faints
  ck(!btlOver && btlSwapWho == 0, "fainting in last slot queues swap instead of defeat");
  if (btlMsgCount) battleTap(233, 296); // triggers btlDoSwap()
  ck(btlSquadAt == 0 && !btlYou.fainted(), "swapped back to surviving slot 0 cleanly");
  battleOpen = false; btlOver = false; btlMsgCount = 0; btlSwapWho = -1;

  // 6. Simultaneous poison faint: both faint -> foe swaps in, then player swaps cleanly (no 0-HP zombie)
  startTrainerBattle(0, false);
  btlYou.hp = 1; btlYou.ailment = AIL_POISON;
  btlFoe.hp = 1; btlFoe.ailment = AIL_POISON;
  uint8_t statusMv = 0;
  for (uint8_t mv = 1; mv < MOVE_COUNT; mv++)
    if (MOVE_TBL[mv].power == 0 && MOVE_TBL[mv].effect == EF_STAGE) { statusMv = mv; break; }
  btlYou.moves[0] = statusMv;
  for (int i = 0; i < 4; i++) btlFoe.moves[i] = statusMv;
  battleTap(233, 296); // FIGHT
  battleTap(149, 296); // status move -> poison KOs both
  ck(!btlOver && btlSwapWho == 1, "double-KO queues foe swap first");
  if (btlMsgCount) battleTap(233, 296); // foe swaps in -> must queue player swap (0)
  ck(!btlOver && btlSwapWho == 0, "after foe swap on double-KO, player swap is queued");
  if (btlMsgCount) battleTap(233, 296); // player swaps in
  ck(!btlOver && !btlYou.fainted() && !btlFoe.fainted() && btlSwapWho == -1,
     "double-KO ends with both sides fielding live pokemon (no 0-HP zombie)");
  battleOpen = false;

  // 7. Switching out resets stat debuffs, confusion, charging, and recharge
  startTrainerBattle(0, false);
  btlYou.stage[SI_ATK] = -6;
  btlYou.confuseTurns = 4;
  btlYou.charging = 29;
  btlYou.recharge = true;
  btlMenu = 2;
  battleTap(317, 284); // switch to slot 1 (2x3 row 0 col 1)
  if (btlMsgCount) battleTap(233, 296);
  btlMenu = 2;
  battleTap(149, 284); // switch back to slot 0
  if (btlMsgCount) battleTap(233, 296);
  ck(btlSquadAt == 0 && btlYou.stage[SI_ATK] == 0 && btlYou.confuseTurns == 0 &&
     btlYou.charging == 0 && !btlYou.recharge,
     "switching out clears stat stages, confusion, charge, and recharge state");
  battleOpen = false;

  // 8. Species with empty/late learnsets (Ditto #132, Unown #201, Cosmog #789) get Tackle fallback
  for (int16_t sp : {11, 14, 132, 201, 235, 412, 415, 789, 790}) {
    Pet p; p.dbgHatchAs(sp, false); p.ageMinutes = 0; p.relearnFromLevel();
    Combatant c; combatantFromPet(c, p);
    ck(p.moves[0] == 1 && c.moves[0] == 1, "0-move species receives Tackle (#1) fallback");
  }

  // 9. Earn the reported easy progress via actual victories, without relying
  // on the later training reward to trigger an extra save.
  pet.factoryReset();
  setup();
  pet.dbgHatchAs(9, false);
  pet.ageMinutes = 60u * MINUTES_PER_LEVEL;
  pet.moves[0] = MV_SURF;
  pet.trAtk = pet.trMaxAtk();
  pet.trDef = pet.trMaxDef();
  pet.trSpe = pet.trMaxSpe();
  squadMask = 1;
  const int count[] = {2, 4, 1};
  int wins = 0;
  for (gymRegion = 0; gymRegion < 3; ++gymRegion) {
    for (int i = 0; i < count[gymRegion]; ++i) {
      int16_t seen[TRAINER_TEAM_MAX] = {};
      startTrainerBattle(i, gymHard);
      if (playGymToWin(seen) && btlWon && !battleOpen) ++wins;
    }
  }
  Pet cold;
  cold.begin();
  ck(wins == 7 && cold.speciesId == 9 && cold.badgeMask(0, false) == 3 &&
     cold.badgeMask(1, false) == 15 && cold.badgeMask(2, false) == 1 && cold.badgeCount(true) == 0,
     "seven easy battles persist as 2/8, 4/8, 1/8 on immediate cold load");

  printf("\n%d failures\n", bad);
  return bad ? 1 : 0;
}
