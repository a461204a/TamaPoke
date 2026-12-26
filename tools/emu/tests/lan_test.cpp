// The LAN battle as the sketch actually wires it: what squad you fight with,
// what the guest is allowed to do, and whether a result off the wire lands on
// the right creature. The protocol itself is link_test's job; this is the half
// that lives in TamaPoke.ino and that link_test cannot reach.
//
// The radio is still untested -- it needs two boards. Everything on either side
// of it is checked here.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "battle.h"
#include "link.h"
#include "i18n.h"
#include <cstdio>
uint32_t g_seed=5; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}

void setup(); void render(); void battleTap(int16_t,int16_t);
extern Pet pet;
extern Link lan;
extern bool battleOpen, btlLink, btlLinkHost, btlOver, btlWon, lanOpen;
extern Combatant btlYou, btlFoe;
extern Combatant btlSquad[];
extern uint8_t btlSquadN, btlSquadAt, btlFoeAt, btlMenu, btlMsgCount;
extern uint8_t btlMyAct, btlFoeSquadN;
extern Combatant btlFoeSquad[];
extern uint16_t squadMask, btlHpShown[2];
extern int8_t btlSwapWho;
extern char btlMsg[][80];
extern bool pickOpen, lanWantHost;
extern uint8_t pickTrainer, pickPage;
extern bool pickHard;
void startLinkBattle();
void pickTap(int16_t x, int16_t y);
void pickDefault(uint8_t cap);
uint8_t squadCap(uint8_t, bool);
uint8_t pickChosen();
#define PICK_LAN 0xFF

// The sketch never sets a transport itself -- linkNowBegin does, and there is
// no radio here -- so one is wired in to see what the UI actually sends.
static int sent=0; static uint8_t lastPkt[64]; static uint8_t lastLen=0;
static void capture(void*, const uint8_t*b, uint8_t n){
  sent++; lastLen = n < sizeof(lastPkt) ? n : sizeof(lastPkt); memcpy(lastPkt,b,lastLen);
}
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}

static LinkMon mon(int16_t dex, uint8_t lvl, const char *nm){
  Pet p; p.dbgHatchAs(dex,false);
  p.ivAtk=p.ivDef=p.ivSpe=p.ivHp=25;
  p.ageMinutes=(uint32_t)(lvl-1)*MINUTES_PER_LEVEL;
  p.relearnFromLevel();
  Combatant c; combatantFromPet(c,p);
  snprintf(c.name,sizeof(c.name),"%s",nm);
  LinkMon m; linkMonFrom(m,c); return m;
}

int main(){
  setup();
  for (int i=0;i<4;i++) render();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  if (pet.isEgg()) pet.dbgHatchAs(6,false);
  // a party that is deliberately NOT the squad we advertise
  for (int i=0;i<PARTY_SLOTS;i++){ PartyMon m; m.dex=20+i; m.level=30;
    m.ivAtk=m.ivDef=m.ivSpe=m.ivHp=20; party.replaceAt(i,m); }
  squadMask = 0xFFFF;

  lan.begin(true,"HOST");
  snprintf(lan.peerName,sizeof(lan.peerName),"%s","RIVAL");
  lan.addMon(mon(9,50,"SHELL"));
  lan.addMon(mon(143,50,"SNORE"));
  lan.theirs[0]=mon(6,50,"BLAZE");
  lan.theirs[1]=mon(65,50,"SPOON");
  lan.theirsN=2;
  lan.state=LINK_READY;
  lan.send=capture;

  startLinkBattle();
  ck(battleOpen && btlLink && btlLinkHost, "the host starts a linked battle");
  // The party above is full of level-30 nobodies and the live pet is level 1.
  // If the squad were rebuilt from squadMask we would fight with those instead
  // of what the peer was told we have -- which is exactly the desync to avoid.
  ck(btlSquadN==2, "the squad is the advertised one, not the current party");
  ck(btlYou.dex==9 && btlYou.level==50, "and leads with what we sent");
  ck(!strcmp(btlSquad[1].name,"SNORE"), "including the rest of it");
  ck(btlFoe.dex==6 && btlFoe.hp==btlFoe.maxHp, "the rival leads with theirs, at full health");

  // --- the peer's team is LIVE, not rebuilt each time it is looked at
  ck(btlFoeSquadN==2, "the peer's whole team is held as combatants");
  btlFoeSquad[1].hp = 7;
  ck(btlFoeSquad[1].hp==7 && btlFoeSquad[1].maxHp>7,
     "so a creature that switches out can stay hurt");

  // --- the guest ASKS to switch; it never switches on its own, because the
  // host is the only side that may spend a turn
  btlLinkHost = false;
  lan.state = LINK_READY;
  btlMenu = 2;                       // the POKEMON list
  uint8_t was = btlSquadAt;
  sent = 0;
  battleTap(69 + 168 + 10, 286 + 10);   // cell 1 of the switch grid
  ck(btlSquadAt==was, "the guest does not switch locally");
  ck(sent==1 && lastPkt[0]==LM_ACT, "it sends the request instead");
  ck(LINK_ACT_IS_SWITCH(lastPkt[3]) && LINK_ACT_SLOT(lastPkt[3])==1,
     "and the request names the slot it wants");

  // --- the host LATCHES its own action instead of throwing it away
  btlLinkHost = true;
  btlLink = true;
  btlOver = false;
  btlMsgCount = 0;
  lan.pendingAct = 0;
  btlMyAct = 0;
  btlMenu = 1;                       // the move grid
  uint16_t hpWas = btlFoe.hp;
  battleTap(69 + 10, 286 + 10);      // move slot 0
  ck(btlMyAct != 0, "the host latches its move while the rival is still choosing");
  ck(btlFoe.hp == hpWas, "and nothing is resolved yet");
  lan.pendingAct = LINK_ACT_MOVE(0);
  render();                          // btlLinkPoll spots that both are in
  ck(btlMyAct == 0 && !lan.pendingAct,
     "and the turn goes as soon as the rival's action lands");

  // A tap on the wait panel cannot silently change the submitted move.
  btlMsgCount = 0; btlMenu = 0;
  btlMyAct = LINK_ACT_MOVE(0);
  battleTap(149, 296);
  ck(!btlMenu && btlMyAct == LINK_ACT_MOVE(0), "the wait panel consumes taps");
  btlMyAct = 0;

  // The guest must see the post-poison totals, even with two status moves.
  startLinkBattle();
  btlYou.moves[0] = btlFoe.moves[0] = 0;
  for (uint8_t mv = 1; mv < MOVE_COUNT; ++mv)
    if (MOVE_TBL[mv].effect == EF_STAGE) { btlYou.moves[0] = btlFoe.moves[0] = mv; break; }
  btlFoe.ailment = AIL_POISON;
  lan.pendingAct = LINK_ACT_MOVE(0);
  btlMenu = 1;
  battleTap(149, 296);
  LinkResult sentTurn{};
  memcpy(&sentTurn, lastPkt + 3, sizeof(sentTurn));
  ck(lastPkt[0] == LM_RESULT && btlFoe.hp < btlFoe.maxHp &&
     sentTurn.guestHp == btlFoe.hp && sentTurn.guestDmg == btlFoe.maxHp - btlFoe.hp,
     "guest receives HP after poison damage");

  // --- a peer that goes quiet ends the fight rather than hanging on it
  btlOver = false; btlMsgCount = 0;
  lan.state = LINK_LOST;
  render();
  ck(btlOver, "a lost peer ends the battle instead of waiting forever");
  lan.state = LINK_READY;
  btlOver = false; btlMsgCount = 0;

  // --- a result off the wire moves the guest's battle, and only once
  btlLink = true; btlLinkHost = false; btlMenu = 0; btlMsgCount = 0;
  btlYou = btlSquad[btlSquadAt];
  LinkResult r{};
  r.hostHp = btlFoe.maxHp/2; r.guestHp = btlYou.maxHp/4;
  r.hostMove = 1; r.guestMove = 1; r.hostDmg = 5; r.guestDmg = 7;
  r.hostIdx = 0; r.guestIdx = 0;
  r.guestAil = AIL_BURN;
  memcpy(lan.result,&r,sizeof(r)); lan.resultN=sizeof(r); lan.resultNew=true;
  render();
  ck(btlYou.hp==r.guestHp && btlFoe.hp==r.hostHp, "the guest takes the host's numbers");
  ck(btlYou.ailment==AIL_BURN, "and the ailment it was handed");
  ck(!lan.resultNew, "a result is consumed once");
  uint16_t hpNow = btlYou.hp;
  render();
  ck(btlYou.hp==hpNow, "so a second frame does not replay the turn");

  // --- the rival's next creature arrives when the host says so
  r.hostIdx = 1; r.hostHp = 60;
  memcpy(lan.result,&r,sizeof(r)); lan.resultNew=true;
  render();
  ck(btlFoeAt==1 && btlFoe.dex==65, "the rival's next creature comes off the wire");

  // The host will replace a fainted guest with the first surviving slot.
  r.guestHp = 0; r.guestIdx = 0;
  memcpy(lan.result, &r, sizeof(r)); lan.resultNew = true;
  render();
  battleTap(233, 296);
  ck(btlSquadAt == 1 && !btlYou.fainted() && btlSquad[0].fainted(),
     "the guest sees its forced replacement before choosing another move");

  // --- and the guest never decides the ending
  lan.youWon = true; lan.state = LINK_DONE;
  render();
  ck(btlOver && btlWon, "the guest takes the ending from the host");

  // a short or empty result must be dropped, not read past the end
  btlOver=false; lan.state=LINK_READY;
  uint16_t before = btlYou.hp;
  lan.resultN = 3; lan.resultNew = true;
  render();
  ck(!lan.resultNew && btlYou.hp==before, "a runt result is dropped, not half-applied");

  // Returning a previously injured member on each side must start at the
  // old HP. Let the actual renderer ease the bars once on every switch.
  lan.isHost = false;
  startLinkBattle();
  auto deliver = [](const LinkResult &turn) {
    uint8_t frame[3 + sizeof(LinkResult)] = {LM_RESULT, 1 + sizeof(LinkResult), lan.turn};
    memcpy(frame + 3, &turn, sizeof(turn));
    lan.onPacket(frame, sizeof(frame));
    render();
  };
  LinkResult both{};
  both.hostHp = 28; both.guestHp = 39;
  deliver(both);
  both.hostIdx = both.guestIdx = 1;
  both.hostHp = 11; both.guestHp = 22;
  deliver(both);
  both.hostIdx = both.guestIdx = 0;
  both.hostHp = 28; both.guestHp = 39;
  deliver(both);
  ck(btlHpShown[1] == 28 && btlHpShown[0] == 39, "both returning HP bars start at the saved health");
  ck(btlFoeSquad[1].hp == 11 && btlSquad[1].hp == 22, "switching preserves both wounded reserves");
  ck(btlMsgCount >= 2, "the guest sees both switches even when neither side attacked");

  // Polling runs before touch, and rendering after it. A result can be
  // queued while the visible controls are still the waiting panel.
  startLinkBattle();
  lan.state = LINK_WAITING;
  uint8_t reply[3 + sizeof(both)] = {LM_RESULT, 1 + sizeof(both), lan.turn};
  memcpy(reply + 3, &both, sizeof(both));
  lan.onPacket(reply, sizeof(reply));
  battleTap(149, 296);
  ck(lan.resultNew && !btlMenu, "a queued reply cannot expose the fight buttons before rendering");
  render();

  // A simultaneous switch must not consume sleep turns. Neither incoming
  // combatant is attempting a move this turn.
  lan.isHost = true; lan.state = LINK_READY;
  startLinkBattle();
  btlYou.recharge = btlFoe.recharge = true;
  btlSquad[1].ailment = btlFoeSquad[1].ailment = AIL_SLEEP;
  btlSquad[1].ailTurns = btlFoeSquad[1].ailTurns = 2;
  lan.pendingAct = LINK_ACT_SWITCH_TO(1);
  btlMenu = 2;
  battleTap(317, 296);
  ck(btlSquadAt == 1 && btlFoeAt == 1 && !btlSquad[0].recharge && !btlFoeSquad[0].recharge,
     "both switches actually happened and cleared recharge on both sides");
  ck(btlYou.ailTurns == 2 && btlFoe.ailTurns == 2, "switching in never spends a sleeping turn");

  // The wire must describe actions that actually happened, not selections.
  startLinkBattle();
  btlYou.recharge = true;
  btlFoe.ailment = AIL_SLEEP; btlFoe.ailTurns = 2;
  lan.pendingAct = LINK_ACT_MOVE(0);
  btlMenu = 1;
  battleTap(149, 296);
  memcpy(&sentTurn, lastPkt + 3, sizeof(sentTurn));
  ck(lastPkt[0] == LM_RESULT && !sentTurn.hostMove && !sentTurn.guestMove,
     "the guest is not told that a sleeping or recharging creature attacked");

  startLinkBattle();
  btlYou.moves[0] = MV_TACKLE;
  btlYou.base[SI_SPE] = 500;
  btlFoe.moves[0] = MV_TACKLE;
  btlFoe.hp = 1;
  lan.pendingAct = LINK_ACT_MOVE(0);
  btlMenu = 1;
  battleTap(149, 296);
  memcpy(&sentTurn, lastPkt + 3, sizeof(sentTurn));
  ck(lastPkt[0] == LM_RESULT && btlFoe.fainted() && btlSwapWho == 1 &&
     sentTurn.hostMove == MV_TACKLE && sentTurn.guestMove == 0, "a KO before acting cancels the move shown on the guest");

  startLinkBattle();
  btlYou.charging = MV_DIG;
  btlYou.moves[0] = MV_QUICK_ATTACK;
  btlFoe.moves[0] = MV_SWORDS_DANCE;
  lan.pendingAct = LINK_ACT_MOVE(0);
  btlMenu = 1;
  battleTap(149, 296);
  memcpy(&sentTurn, lastPkt + 3, sizeof(sentTurn));
  ck(lastPkt[0] == LM_RESULT && sentTurn.hostMove == MV_DIG && !btlYou.charging,
     "the guest sees the completed charge, not the button tapped on turn two");

  // All packets received between two frames are drained before render().
  // A quick rematch must not erase an unseen win or its last HP snapshot.
  lan.begin(false, "GUEST");
  lan.addMon(mon(9, 50, "SHELL"));
  lan.theirs[0] = mon(6, 50, "BLAZE");
  lan.theirsN = 1; lan.state = LINK_READY;
  startLinkBattle();
  LinkResult final{};
  final.guestHp = 7; final.hostHp = 0; final.guestMove = MV_TACKLE;
  uint8_t snapshot[3 + sizeof(final)] = {LM_RESULT, 1 + sizeof(final), 0};
  memcpy(snapshot + 3, &final, sizeof(final));
  const uint8_t end[] = {LM_END, 1, 0}, again[] = {LM_REMATCH, 0};
  lan.onPacket(snapshot, sizeof(snapshot));
  lan.onPacket(end, sizeof(end));
  lan.onPacket(again, sizeof(again));
  // A duplicate of the previous match can be queued behind REMATCH.
  lan.onPacket(snapshot, sizeof(snapshot));
  lan.onPacket(end, sizeof(end));
  render();
  ck(btlOver && btlWon && btlFoe.fainted() && btlYou.hp == 7,
     "a rematch before the next frame cannot erase the previous victory");
  battleTap(233, 296);
  ck(!battleOpen && lanOpen && lan.ready() && lan.turn == 0,
     "dismissing the win reaches turn zero despite delayed result and END packets");
  lanOpen = false;
  startLinkBattle();
  render();
  ck(!btlOver && btlYou.hp == btlYou.maxHp && btlFoe.hp == btlFoe.maxHp,
     "the new battle has no stale ending or HP");

  // A late double KO needs two move lines, two faint lines and a verdict,
  // but the panel only draws four lines. Keep the last line for the verdict.
  lan.state = LINK_WAITING;
  lan.onPacket(end, sizeof(end));
  render();
  ck(btlWon && btlOver, "END before a result still presents the outcome");
  final.hostHp = final.guestHp = 0;
  final.hostMove = MV_TACKLE;
  memcpy(snapshot + 3, &final, sizeof(final));
  lan.onPacket(snapshot, sizeof(snapshot));
  render();
  ck(btlFoe.fainted() && btlYou.fainted() && btlOver && btlWon &&
     btlMsgCount > 0 && btlMsgCount <= 4 && !strcmp(btlMsg[btlMsgCount - 1], T(S_BTL_WIN)),
     "a late double KO updates both health bars and leaves the verdict on screen");

  // --- the team you pick is the team that gets offered
  {
    lanOpen = false; battleOpen = false; btlLink = false;
    for (int i=0;i<PARTY_SLOTS;i++){ PartyMon m; m.dex=30+i*5; m.level=45;
      m.ivAtk=m.ivDef=m.ivSpe=m.ivHp=20; party.replaceAt(i,m); }
    lanWantHost = true;
    pickTrainer = PICK_LAN; pickHard = false; pickPage = 0;
    pickDefault(squadCap(PICK_LAN, false));
    ck(squadCap(PICK_LAN,false)==TRAINER_TEAM_MAX,
       "a LAN battle is uncapped: bring what you like");
    pickOpen = true;

    // keep only the live pet and party slot 1 (bits 0 and 2)
    squadMask = (1 << 0) | (1 << 2);
    ck(pickChosen()==2, "two chosen");
    lan.begin(true,"T");
    pickTap(300, 366);                    // FIGHT (right of BACK now)
    ck(!pickOpen && lanOpen, "confirming the team opens the LAN screen");
    ck(lan.mineN==2, "and offers exactly what was chosen, not the whole party");
    ck(lan.mine[1].dex==35, "including the right party member");
    // the emulator has no radio, so the offer cannot go anywhere -- but the
    // squad must still have been built, which is the half that matters here
    ck(lan.state==LINK_REFUSED, "with no radio it says so rather than hanging");
  }

  printf("%s\n", bad?"FAILURES":"all good");
  return bad?1:0;
}
