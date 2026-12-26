// Player-wide progress must outlive the creature that earned it. Badges, the
// avatar, the streak and the Pokedex all belong to the player, not the pet, so
// none of the three endings may take them.
#include "Arduino.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include <cstdio>
uint32_t g_seed=9; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false; bool wasPressed=false;
static uint32_t g_ms=0; uint32_t millis(){return g_ms;}
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;} String FakeSerial::readStringUntil(char){return String("");}
void sfxPlay(uint8_t){}
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}

static void award(Pet &p){
  p.winBadge(0,0,false); p.winBadge(0,1,false); p.winBadge(0,0,true);
  p.winBadge(2,3,false);   // and one in another region's ladder
  p.avatar = 2; p.streak = 9; p.bestStreak = 11; p.totalMedals = 5;
}
static bool intact(Pet &p){
  return p.hasBadge(0,0,false) && p.hasBadge(0,1,false) && p.hasBadge(0,0,true)
      && p.hasBadge(2,3,false)
      && p.avatar==2 && p.streak==9 && p.bestStreak==11 && p.totalMedals==5;
}

static bool reportedProgress(const Pet &p) {
  return p.speciesId == 9 && p.badgeMask(0, false) == 3 && p.badgeMask(1, false) == 15 &&
         p.badgeMask(2, false) == 1 && p.badgeCount(false) == 7 && !p.badgeCount(true);
}

static void checkBadgeStorage() {
  nvs().clear();
  Pet p; p.begin(); p.dbgHatchAs(9, false);
  const int counts[] = {2, 4, 1};
  for (int r = 0; r < 3; ++r)
    for (int i = 0; i < counts[r]; ++i) p.winBadge(r, i, false);
  const auto earned = nvs();
  nvs().erase("badgeCopy");  // legacy save
  static bool lostKanto = false, lostOthers = false;
  nvsFail = [](const char *k, bool write) {
    if (!write && !strcmp(k, "badg") && !lostKanto) return lostKanto = true;
    if (!write && !strcmp(k, "badgX") && !lostOthers) return lostOthers = true;
    return false;
  };
  Pet upgrade; upgrade.begin();
  nvsFail = nullptr;
  upgrade.syncClock(1798000000U); // RTC sync saves even on a short absence
  Pet restart; restart.begin();
  ck(lostKanto && lostOthers && reportedProgress(upgrade) && reportedProgress(restart) && nvs().count("badgeCopy"),
     "one failed read per easy key on a legacy boot cannot turn 2/4/1 into 0/0/0");

  // A legacy save can have BOTH reads fail. A routine save must still leave
  // those keys alone so a later clean boot can recover them.
  nvs() = earned;
  nvs().erase("badgeCopy");
  nvsFail = [](const char *k, bool write) {
    return !write && (!strcmp(k, "badg") || !strcmp(k, "badgX"));
  };
  Pet missed; missed.begin(); missed.syncClock(1798000000U);
  nvsFail = nullptr;
  Pet retry; retry.begin();
  ck(reportedProgress(retry), "RTC autosave never replaces unreadable old badge keys with zero");

  nvs() = earned;
  nvs().erase("badg"); nvs().erase("badgX");
  Pet restored; restored.begin();
  nvs().erase("badgeCopy");
  Pet repaired; repaired.begin();
  ck(reportedProgress(restored) && reportedProgress(repaired), "mirror recovers and repairs lost easy keys");

  nvs() = earned;
  nvs()["badgeCopy"][0] ^= 4; // a corrupted entry must not invent a third Kanto win
  Pet corrupted; corrupted.begin();
  ck(reportedProgress(corrupted), "bad mirror check word cannot grant badges");

  nvs() = earned;
  nvsFail = [](const char *k, bool write) { return write && !strcmp(k, "badgeCopy"); };
  Pet primary; primary.begin();
  primary.winBadge(1, 4, false);
  // The newer primary is temporarily unreadable after the interrupted save.
  // A boot-time repair must never roll that newer record back.
  nvsFail = [](const char *k, bool write) { return !write && !strcmp(k, "badgX"); };
  Pet stale; stale.begin(); stale.saveNow();
  nvsFail = nullptr;
  Pet interrupted; interrupted.begin();
  ck(primary.badgesSaved() && interrupted.badgeMask(1, false) == 31,
     "interruption before mirror update keeps a newer primary win");

  nvsFail = [](const char *k, bool write) { return write && !strcmp(k, "badhX"); };
  interrupted.winBadge(2, 0, true);
  // The reverse ordering: the newer mirror is the one we cannot read.
  nvsFail = [](const char *k, bool write) { return !write && !strcmp(k, "badgeCopy"); };
  Pet older; older.begin(); older.saveNow();
  nvsFail = nullptr;
  Pet mirror; mirror.begin();
  ck(interrupted.badgesSaved() && mirror.badgeMask(2, true) == 1 && mirror.badgeMask(1, false) == 31,
     "failed primary write preserves a newer mirror win without crossing ladders");

  nvsFail = [](const char *k, bool write) { return write && !strncmp(k, "bad", 3); };
  mirror.winBadge(0, 2, false);
  ck(!mirror.badgesSaved(), "failure of both writes is visible to the victory screen");
  nvsFail = nullptr;
  mirror.saveNow();
  Pet retried; retried.begin();
  ck(mirror.badgesSaved() && retried.badgeMask(0, false) == 7, "a later save retries a failed win");

  // Cold load after every leader, Elite Four member and champion in both modes.
  nvs().clear();
  Pet game; game.begin();
  uint16_t expected[2][GYM_REGIONS] = {};
  bool exact = true;
  for (int i = 0; i < TRAINER_COUNT; ++i)
    for (int r = 0; r < GYM_REGIONS; ++r)
      for (int d = 0; d < 2; ++d) {
        game.winBadge(r, i, d);
        expected[d][r] |= 1u << i;
        Pet reboot; reboot.begin();
        for (int a = 0; a < GYM_REGIONS; ++a)
          for (int b = 0; b < 2; ++b)
            if (reboot.badgeMask(a, b) != expected[b][a]) exact = false;
      }
  ck(exact, "all 182 individual wins survive immediate reload and stay isolated");
  nvs().clear();
}

int main(){
  checkBadgeStorage();
  Pet p; p.begin();
  if (p.awaitingStarter()) p.chooseStarter(4);
  if (p.isEgg()) p.dbgHatchAs(4,false);

  // Deferring a prompt affects this individual only.
  p.ageMinutes = 49 * MINUTES_PER_LEVEL;
  p.declineEvolve();
  ck(p.canEvolveNow() && !p.wantEvolveButton(), "evolution deferred for this level");
  p.newEgg();
  p.dbgHatchAs(4, false);
  p.ageMinutes = 15 * MINUTES_PER_LEVEL;
  ck(p.canEvolveNow() && p.wantEvolveButton(), "the next pet gets its first evolution prompt");
  p.dbgHatchAs(6, false);
  p.ageMinutes = FAREWELL_AGE_MIN;
  p.declineFarewell();
  ck(p.canFarewellNow() && !p.wantFarewellButton(), "farewell deferred for this pet");
  p.newEgg();
  p.dbgHatchAs(6, false);
  p.ageMinutes = FAREWELL_AGE_MIN;
  ck(p.canFarewellNow() && p.wantFarewellButton(), "the next pet gets its own farewell prompt");

  award(p);
  ck(intact(p), "progress is set");

  // 1. a new egg (what every ending eventually calls)
  p.newEgg();
  ck(intact(p), "survives newEgg()");

  // 2. a reload from NVS
  Pet q; q.begin();
  ck(intact(q), "survives a save/load round trip");

  // 3. each of the three endings, end to end
  const char *names[] = {"farewell","runaway","release"};
  for (int e=0;e<3;e++){
    Pet r; r.begin();
    if (r.isEgg()) r.dbgHatchAs(4,false);
    award(r);
    r.ageMinutes = 4UL*24*60;
    if (e==0) r.startFarewell(); else if (e==1) r.startRunaway(); else r.release();
    g_ms += 60000;                       // let the ceremony expire
    r.update(g_ms);
    char msg[64]; snprintf(msg,sizeof(msg),"survives a %s",names[e]);
    ck(intact(r), msg);
    Pet after; after.begin();
    snprintf(msg,sizeof(msg),"...and is still there after reloading (%s)",names[e]);
    ck(intact(after), msg);
  }
  // A missing first-boot marker must not let newEgg() overwrite a valid save.
  nvs().erase("init");
  Pet after; after.begin();
  ck(intact(after), "a missing startup marker does not erase earned progress");
  after.factoryReset();
  after.begin();
  ck(!after.badgeCount(false) && !after.badgeCount(true), "no old badges after a wipe and re-open");
  printf("%s\n", bad?"FAILURES":"all good");
  return bad?1:0;
}
