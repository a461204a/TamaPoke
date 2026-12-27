// Run the firmware audio task itself. A synth-only test cannot detect a task
// that skips both the renderer and the blocking queue wait, starving IDLE0.
#include "Arduino.h"
#include "audio.h"

FakeSerial Serial;
FakeWire Wire;
uint32_t millis() { return 1000; }
enum { HIGH = 1, LOW = 0, pdTRUE = 1 };
void digitalWrite(int, int) {}
void vTaskDelay(uint32_t) {}
uint32_t pdMS_TO_TICKS(uint32_t ms) { return ms; }
using QueueHandle_t = void *;
QueueHandle_t xQueueCreate(int, size_t) { return nullptr; }
void xQueueSend(QueueHandle_t, uint8_t *, int) {}
void xTaskCreatePinnedToCore(void (*)(void *), const char *, int, void *, int, void *, int) {}

struct Blocked {};
struct Spinning {};
static int polls, queued;
static int xQueueReceive(QueueHandle_t, uint8_t *id, uint32_t ticks) {
  if (queued) {
    // A tap can dismiss the win screen while audioTask is already running.
    audioMusic(MUS_NONE);
    --queued;
    *id = SFX_TAP;
    return pdTRUE;
  }
  // Stop the infinite task at the first real wait, or bound a failing run.
  if (ticks) throw Blocked{};
  if (++polls == 4096) throw Spinning{};
  return 0;
}

#include "audio.cpp"

static int failures = 0;
static void checkIdle(const char *label, bool tap = false) {
  polls = 0;
  queued = tap ? 1 : 0;
  i2s.bytes = 0;
  bool blocked = false;
  try {
    audioTask(nullptr);
  } catch (Blocked &) {
    blocked = true;
  } catch (Spinning &) {}
  bool ok = blocked && polls == 0 && !gSyn.busy() && (tap ? i2s.bytes > 0 : !i2s.bytes);
  printf("%s  %s (empty polls %d)\n", ok ? "PASS" : "FAIL", label, polls);
  if (!ok) ++failures;
}

int main() {
  gReady = true;
  checkIdle("silent task waits for work");
  // Pause between render chunks. No further render is scheduled after
  // stopping, even if the second voice has a longer tail than the first.
  gSyn.note(0, 1000, 1, 8, 0, 0, 300);
  pump(60);
  if (!gSyn.busy()) return 1;
  audioMusic(MUS_NONE);
  checkIdle("exit battle mid-note");

  gSyn.note(0, 1000, 1, 8, 0, 0, 60);
  gSyn.note(1, 1000, 1, 8, 0, 0, 300);
  pump(60);
  if (!gSyn.busy()) return 1;
  audioMusic(MUS_NONE);
  checkIdle("victory ends with second voice active");

  audioMusic(MUS_VICTORY);
  gSyn.note(1, 1000, 1, 8, 0, 0, 300);
  checkIdle("tap on exit still plays and returns to a wait", true);
  audioMusic(MUS_BATTLE);
  gSleeping = true;
  checkIdle("sleep interrupts playback");
  gSleeping = false;
  gOn = false;
  checkIdle("disabled sound blocks even with an active request");
  return failures ? 1 : 0;
}
