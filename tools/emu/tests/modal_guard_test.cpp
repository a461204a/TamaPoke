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
void onTap(int16_t x, int16_t y);
uint8_t uiCurrentScreen();
extern const char *const SCREEN_NAME[];
extern bool kbOpen, trainOpen, galleryOpen, galleryPick;
extern int16_t galleryDetail;
extern uint8_t nameLen, playerPage, boxSel, boxSwapFrom;
extern char nameBuf[];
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

  // A pending offer must never answer a gesture meant for the visible screen.
  trainOpen = true;
  ck(!strcmp(SCREEN_NAME[uiCurrentScreen()], "train"), "training is above the learn offer");
  onSwipeV(-1);
  ck(!trainOpen && pet.hasLearnOffer(), "a swipe closes training, preserving the queued move");
  trainOpen = false;
  partyOpen = true;
  onTap(230, 350);  // BOX overlaps SKIP
  ck(boxOpen && pet.hasLearnOffer(), "opening the box does not decline the hidden move");
  boxOpen = partyOpen = false;
  pet.learnQueue[0] = 8; pet.learnQCount = 1;
  cardOpen = true;
  ck(!strcmp(SCREEN_NAME[uiCurrentScreen()], "learn"), "the learn offer is above the card");
  onTap(230, 350);
  ck(cardOpen && !pet.hasLearnOffer(), "SKIP returns to the underlying card");
  cardOpen = false;

  // Exercise the real path to trainer rename, leaving the player card open.
  pet.renameTrainer("");
  playerPage = 0;
  onSwipeV(1);
  onTap(230, 50);
  ck(kbOpen && playerOpen, "the trainer keyboard covers the player card");
  onTap(70, 175);
  ck(playerOpen && nameLen == 1 && nameBuf[0] == 'A', "the first key reaches the trainer keyboard");
  uint8_t len = nameLen;
  onTap(35, 175);
  onTap(230, 110);
  ck(nameLen == len, "taps outside the keyboard do not type letters");
  onSwipe(-1);
  onSwipeV(-1);
  ck(kbOpen && playerOpen && !playerPage, "keyboard swipes leave the player card in place");
  onTap(380, 375);
  ck(!kbOpen && !strcmp(pet.trainerName, "A") && playerOpen, "OK saves the trainer name and returns to the card");
  playerOpen = kbOpen = false;

  galleryOpen = true;
  galleryPick = false;
  onTap(50, 160);
  ck(!galleryDetail, "the left gallery margin is outside column one");
  if (galleryDetail) onTap(230, 200);
  onTap(230, 80);
  ck(!galleryDetail, "the gap under the gallery header is outside row one");
  if (galleryDetail) onTap(230, 200);
  onTap(105, 115);
  ck(galleryDetail != 0, "the first gallery cell still opens its detail");
  onTap(230, 200);
  galleryOpen = false;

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

  // With a full party a box selection arms a swap. Leaving the party
  // cancels it, so inspecting a slot later cannot silently trade creatures.
  for (auto &slot : party.slots) slot = emptyMv;
  party.box[0].dex = 25;
  for (int exit = 0; exit < 3; ++exit) {
    partyOpen = true;
    onTap(230, 340);
    onTap(130, 110);
    ck(!boxOpen && boxSel == 1, "a full party waits for an explicit destination");
    if (exit == 0) onTap(230, 418);  // bottom edge of CLOSE
    if (exit == 1) onSwipe(1);
    if (exit == 2) onSwipeV(-1);
    ck(!partyOpen && !boxSel, "leaving the party cancels the pending box selection");
    partyOpen = false;
    onSwipe(1);
    onTap(130, 110);
    ck(partyDetail == 1 && party.slots[0].dex == 6 && party.box[0].dex == 25,
       "reopening and inspecting the party cannot trigger a stale swap");
    party.slots[0] = emptyMv;
    party.box[0].dex = 25;
    partyDetail = boxSel = boxSwapFrom = 0;
    partyOpen = false;
  }
  onSwipe(1);
  onTap(130, 110);
  onSwipe(1);  // detail -> party, a second tap can still open the box
  ck(boxSwapFrom == 1, "a deliberate second tap is still possible");
  onSwipeV(-1);
  ck(!partyOpen && !boxSwapFrom, "closing the party also disarms a party-side swap");

  // 7. Swiping during evolve/retire/farewell confirm dialog is blocked
  choiceKind = 3; gymOpen = playerOpen = false;
  onSwipe(-1);
  onSwipeV(1);
  ck(!gymOpen && !playerOpen, "swipes blocked while confirm dialog is active");
  choiceKind = 0;

  printf("\n%d failures\n", bad);
  return bad ? 1 : 0;
}
