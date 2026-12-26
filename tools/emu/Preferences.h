// In-memory NVS, persisted to a file so the pet survives between runs.
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

typedef std::map<std::string, std::vector<uint8_t>> NvsStore;
inline NvsStore &nvs() { static NvsStore s; return s; }
// Optional fault injection for scalar and blob reads/writes in persistence tests.
inline bool (*nvsFail)(const char *key, bool writing) = nullptr;
void nvsLoad(const char *path);
void nvsSave(const char *path);

class Preferences {
  // ESP32 Preferences copies the NVS handle by value. Destruction closes
  // that handle even if the original object still exists. Each new begin()
  // has an independent handle, even for the same namespace.
  std::shared_ptr<bool> handle;
  bool readOnly = false;
  bool active() const { return handle && *handle; }
  bool writable() const { return active() && !readOnly; }

public:
  NvsStore &kv = nvs();
  ~Preferences() { end(); }
  bool begin(const char *, bool ro = false) {
    if (handle) return false;
    handle = std::make_shared<bool>(true);
    readOnly = ro;
    return true;
  }
  void end() {
    if (handle) *handle = false;
    handle.reset();
  }
  void clear() { if (writable()) kv.clear(); }
  bool remove(const char *k) { return writable() && kv.erase(k) > 0; }
  bool isKey(const char *k) { return active() && kv.count(k) != 0; }

  template <typename T> void putT(const char *k, T v) {
    if (!writable() || (nvsFail && nvsFail(k, true))) return;
    std::vector<uint8_t> b(sizeof(T));
    memcpy(b.data(), &v, sizeof(T));
    kv[k] = b;
  }
  template <typename T> T getT(const char *k, T d) {
    if (!active() || (nvsFail && nvsFail(k, false))) return d;
    auto it = kv.find(k);
    if (it == kv.end() || it->second.size() != sizeof(T)) return d;
    T v; memcpy(&v, it->second.data(), sizeof(T)); return v;
  }
  void putUChar(const char *k, uint8_t v) { putT(k, v); }
  uint8_t getUChar(const char *k, uint8_t d = 0) { return getT(k, d); }
  void putChar(const char *k, int8_t v) { putT(k, v); }
  int8_t getChar(const char *k, int8_t d = 0) { return getT(k, d); }
  void putBool(const char *k, bool v) { putT(k, v); }
  bool getBool(const char *k, bool d = false) { return getT(k, d); }
  void putUInt(const char *k, uint32_t v) { putT(k, v); }
  uint32_t getUInt(const char *k, uint32_t d = 0) { return getT(k, d); }
  void putShort(const char *k, int16_t v) { putT(k, v); }
  int16_t getShort(const char *k, int16_t d = 0) { return getT(k, d); }
  void putUShort(const char *k, uint16_t v) { putT(k, v); }
  uint16_t getUShort(const char *k, uint16_t d = 0) { return getT(k, d); }
  void putBytes(const char *k, const void *p, size_t n) {
    if (!writable() || (nvsFail && nvsFail(k, true))) return;
    const uint8_t *b = (const uint8_t *)p;
    kv[k] = std::vector<uint8_t>(b, b + n);
  }
  // Size of a stored blob, 0 if absent. The firmware uses it to tell an
  // old, shorter record layout from the current one (see Party::begin).
  size_t getBytesLength(const char *k) {
    if (!active()) return 0;
    auto it = kv.find(k);
    return it == kv.end() ? 0 : it->second.size();
  }
  // MATCHES THE HARDWARE, which is not the obvious behaviour. Arduino's
  // Preferences::getBytes reads the stored length first and, if it is LARGER
  // than the caller's buffer, logs and returns 0 WITHOUT COPYING ANYTHING:
  //
  //     if (len > maxLen) { log_e("not enough space in buffer"); return 0; }
  //
  // This stub used to truncate instead -- copying the first n bytes -- which is
  // the friendlier behaviour and made a whole class of save loss invisible here.
  // Flashing a build with a SMALLER DEX_COUNT over a newer save leaves dexReg,
  // the badge arrays and eggByRegion at their zero initialiser on a real board,
  // while every test on this stub happily read a sane prefix and passed.
  size_t getBytes(const char *k, void *p, size_t n) {
    if (!active() || (nvsFail && nvsFail(k, false))) return 0;
    auto it = kv.find(k);
    if (it == kv.end()) return 0;
    if (it->second.size() > n) return 0;      // hardware copies nothing here
    memcpy(p, it->second.data(), it->second.size());
    return it->second.size();
  }
  void putString(const char *k, const char *v) {
    if (!writable()) return;
    kv[k] = std::vector<uint8_t>(v, v + strlen(v) + 1);
  }
  size_t getString(const char *k, char *out, size_t n) {
    // The stored size already includes the terminator. ESP32 Preferences
    // copies the entire string on an exact fit and nothing on overflow.
    if (!active() || !k || !out || !n) return 0;
    auto it = kv.find(k);
    if (it == kv.end() || it->second.empty() || it->second.size() > n ||
        it->second.back() != 0) return 0;
    memcpy(out, it->second.data(), it->second.size());
    return it->second.size();
  }
};
