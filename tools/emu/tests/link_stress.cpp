// Standalone ESP-NOW transport simulation. Run from the repository root:
// g++ -std=c++17 -O2 -Itools/emu -I. tools/emu/tests/link_stress.cpp link.cpp -o /tmp/link_stress
// /tmp/link_stress
//
// The regular lossy_test targets specific packet sequences. This longer
// experiment uses five fixed random streams for repeatable aggregate results.
// HP is scripted so we can check the guest against an independent expectation.
#include "link.h"
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>

struct Frame {
  Link *peer;
  uint8_t size, bytes[2 + LINK_MAX_PAYLOAD];
  int at;
};

static Link host, guest;
static std::mt19937 rng;
static std::vector<Frame> frames;
static int now, sent, dropped, duplicated;

static void transmit(void *ctx, const uint8_t *data, uint8_t size) {
  ++sent;
  if (rng() % 100 < 10) { ++dropped; return; }
  int copies = 1 + (rng() % 100 < 10);
  duplicated += copies - 1;
  for (int k = 0; k < copies; ++k) {
    Frame f{};
    f.peer = static_cast<Link *>(ctx);
    f.at = now + 1 + rng() % 6;  // 25-150 ms, so delivery can be out of order
    f.size = size;
    memcpy(f.bytes, data, size);
    frames.push_back(f);
  }
}

static void run(int steps) {
  for (int j = 0; j < steps; ++j) {
    ++now;
    for (size_t i = 0; i < frames.size();) {
      if (frames[i].at > now) { ++i; continue; }
      // onPacket can send more frames, so remove this one before calling it.
      Frame f = frames[i];
      frames[i] = frames.back();
      frames.pop_back();
      f.peer->onPacket(f.bytes, f.size);
    }
    host.tick(now * 25);
    guest.tick(now * 25);
  }
}

static int paired, turns, ended, correct, rematched;
static void match(int index) {
  frames.clear();
  now = 0;
  host = Link{};
  guest = Link{};
  host.send = guest.send = transmit;
  host.ctx = &guest;
  guest.ctx = &host;
  host.begin(true, "A");
  guest.begin(false, "B");
  host.id = 1;
  guest.id = 2;
  LinkMon mon{};
  mon.maxHp = 120;
  for (int k = 0; k < TRAINER_TEAM_MAX; ++k) {
    mon.dex = k + 1;
    host.addMon(mon);
    mon.dex = k + 21;
    guest.addMon(mon);
  }
  host.start();
  guest.start();
  run(300);
  if (!host.ready() || !guest.ready() || host.theirsN != TRAINER_TEAM_MAX ||
      guest.theirsN != TRAINER_TEAM_MAX) return;
  ++paired;

  for (int i = 0; i < 12; ++i) {
    uint8_t choice = LINK_ACT_MOVE(i % MOVE_SLOTS);
    guest.sendAct(choice);
    for (int w = 0; w < 200 && !host.hasPeerAct(); ++w) run(1);
    if (host.pendingAct != choice) return;
    LinkResult result{};
    result.hostHp = 110 - i;
    result.guestHp = 110 - 10 * i;
    if (i == 11) result.flags = 4;
    host.sendResult(reinterpret_cast<const uint8_t *>(&result), sizeof(result));
    ++turns;
    if (i == 11) { host.sendEnd(true); break; }
    for (int w = 0; w < 200 && !guest.resultNew; ++w) run(1);
    if (!guest.resultNew || host.turn != guest.turn) return;
    guest.resultNew = false;
    run(12);
  }
  run(96);
  if (host.state != LINK_DONE || guest.state != LINK_DONE || guest.youWon) return;
  ++ended;
  LinkResult got{};
  memcpy(&got, guest.result, sizeof(got));
  if (guest.resultNew && guest.turn == 12 && got.guestHp == 0 && got.hostHp == 99) ++correct;
  guest.resultNew = guest.endPending = false;
  (index % 2 ? host : guest).sendRematch();
  run(120);
  if (host.ready() && guest.ready() && !host.turn && !guest.turn) ++rematched;
}

int main() {
  for (int seed = 1; seed <= 5; ++seed) {
    rng.seed(seed * 111111u);
    for (int i = 0; i < 2000; ++i) match(i);
  }
  printf("paired %d, turns %d, ended %d, final HP correct %d, rematched %d\n",
         paired, turns, ended, correct, rematched);
  printf("sent %d, dropped %d, duplicated %d\n", sent, dropped, duplicated);
  return paired == 10000 && turns == 120000 && ended == 10000 &&
         correct == 10000 && rematched == 10000 ? 0 : 1;
}
