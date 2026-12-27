// No hardware on the host. Count writes so the audio task test can check
// that a queued effect is serviced without opening a playback device.
#pragma once
#include <cstddef>
#include <cstdint>

enum { I2S_MODE_STD, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH };
struct I2SClass {
  size_t bytes = 0;
  void setPins(int, int, int, int, int) {}
  bool begin(int, int, int, int, int) { return true; }
  size_t write(const uint8_t *, size_t n) { bytes += n; return n; }
};
