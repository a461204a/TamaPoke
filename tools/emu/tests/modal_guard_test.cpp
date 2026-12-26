// Regression tests for modal swipe guards, stale releaseConfirm/boxDetail cleanup,
// egg move-offer clearing, empty-moveset revive fallback, and un-batteried clock OK guard.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "link.h"
#include <cstdio>

uint32_t g_seed = 13579;
FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0; volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }

void setup();
void onSwipe(int dir);
void onSwipeV(int dir);
void openClock();
void applyClock();

extern Pet pet;
extern Link lan;
extern bool gymOpen, playerOpen, partyOpen, boxOpen, cardOpen, lanOpen, releaseConfirm;
extern uint8_t partyDetail, boxDetail, choiceKind;

static int bad = 0;
static void ck(bool ok, const char *w) {
  printf("%s  %s\n", ok ? "PASS" : "FAIL", w);
  if (!ok) bad++;
}

int main() {
  setup();
  pet.dbgHatchAs(25, false);
  pet.ageMinutes = 30u * MINUTES_PER_LEVEL;
  pet.relearnFromLevel();
  pet.ceremony = CER_NONE;

  // 1. Opening & closing Clock after power-loss boot (without editing time) does not write 2026-01-01
  pet.setClock(1798250000u);
  pet.lastSeenEpoch = 0;
  openClock();
  applyClock();
  ck(pet.lastSeenEpoch == 0 || pet.lastSeenEpoch >= 1798000000u,
     "applyClock without time edit preserves un-batteried NTP wait");

  // 2. Swiping while learn-move modal is open is blocked
  pet.learnQueue[0] = 8; pet.learnQCount = 1;
  gymOpen = partyOpen = playerOpen = cardOpen = false;
  onSwipe(-1);
  ck(!gymOpen && !partyOpen, "horizontal swipe blocked during learn-move modal");
  onSwipeV(1);
  ck(!playerOpen && !cardOpen, "vertical swipe blocked during learn-move modal");

  // 3. newEgg() clears pending learn queue and hasLearnOffer() is false for eggs
  pet.newEgg();
  ck(pet.learnQCount == 0 && !pet.hasLearnOffer(),
     "newEgg clears pending learn queue so eggs never offer moves");

  // 4. Reviving a banked creature with an empty moveset populates moves cleanly
  PartyMon emptyMv;
  emptyMv.dex = 6; emptyMv.level = 50;
  emptyMv.ivAtk = emptyMv.ivDef = emptyMv.ivSpe = emptyMv.ivHp = 20;
  pet.reviveFrom(emptyMv);
  ck(pet.moves[0] != 0, "reviveFrom fills learnset moves when banked moveset is empty");

  // 5. Swiping during LAN closes LAN cleanly instead of opening gyms/party on top
  lanOpen = true; lan.state = LINK_LISTENING; gymOpen = partyOpen = false;
  onSwipe(-1);
  ck(!lanOpen && lan.state == LINK_OFF && !gymOpen && !partyOpen,
     "horizontal swipe cleanly exits LAN without leaking radio or opening gyms");

  // 6. Swiping out of partyDetail/boxDetail clears releaseConfirm & boxDetail
  party.add(emptyMv);
  party.boxAdd(emptyMv);
  partyOpen = true; partyDetail = 1; releaseConfirm = true;
  onSwipe(1);
  ck(partyDetail == 0 && !releaseConfirm,
     "horizontal swipe out of partyDetail clears releaseConfirm");

  partyOpen = true; boxOpen = true; boxDetail = 1; releaseConfirm = true;
  onSwipeV(-1);
  ck(boxDetail == 0 && !releaseConfirm,
     "vertical swipe out of boxDetail clears boxDetail and releaseConfirm");

  partyOpen = true; boxOpen = true; boxDetail = 1; releaseConfirm = true;
  onSwipe(-1);
  ck(boxDetail == 0 && !releaseConfirm,
     "horizontal swipe out of boxDetail clears boxDetail and releaseConfirm");
  partyOpen = boxOpen = false;

  // 7. Swiping during evolve/retire/farewell confirm dialog is blocked
  choiceKind = 3; gymOpen = playerOpen = false;
  onSwipe(-1);
  onSwipeV(1);
  ck(!gymOpen && !playerOpen, "swipes blocked while confirm dialog is active");
  choiceKind = 0;

  printf("\n%d failures\n", bad);
  return bad ? 1 : 0;
}
