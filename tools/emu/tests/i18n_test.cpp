// Checks the positional STRINGS table: a language row with too few entries is
// zero-padded by the compiler with no diagnostic, which silently shifts every
// string after the gap. Also enforces the ASCII-only rule (the bitmap font has
// no glyphs for accents).
#include "Arduino.h"
#include "Preferences.h"
// linked against the same core as every other suite, so it needs the same
// hardware stubs even though it only exercises the string table
uint32_t g_seed = 1;
FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
bool wasPressed = false;
uint32_t millis() { return 0; }
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void sfxPlay(uint8_t) {}
#include "i18n.h"
#include "ui_text.h"
#include "dex.h"
#include "moves.h"
#include "trainers.h"
#include <cstdio>
#include <cstring>
#include <string>

static const char *LANG[] = { "ES", "EN", "FR", "DE", "IT", "PT", "ZH_TW" };

static std::string extractFmts(const char *s) {
  std::string out;
  for (const char *p = s; *p; p++) {
    if (*p != '%') continue;
    p++;
    if (*p == '%') continue;
    std::string f = "%";
    while (*p && ((*p >= '0' && *p <= '9') || *p == '.' || *p == 'l')) f += *p++;
    if (*p) f += *p;
    out += f + ",";
  }
  return out;
}

static void checkGlyphs(const char *label, int id, const char *s, int &bad) {
  if (!s || !s[0]) { printf("EMPTY_%s  #%d\n", label, id); bad++; return; }
  const char *p = s;
  while (uint32_t cp = uiUtf8Next(&p)) {
    if (cp >= 0x80 && uiZhGlyphIndex(cp) < 0) {
      printf("MISSING_%s_GLYPH  #%d U+%04X in \"%s\"\n", label, id, cp, s);
      bad++;
    }
  }
}

int main() {
  int bad = 0;
  for (int l = 0; l < LANG_COUNT; l++) {
    for (int s = 0; s < STR_COUNT; s++) {
      setLang((Lang)l);
      const char *v = T((StrId)s);
      if (!v) { printf("NULL  %s index %d\n", LANG[l], s); bad++; continue; }
      if (l == LANG_ZH_TW) {
        const char *p = v;
        while (uint32_t cp = uiUtf8Next(&p)) {
          if (cp >= 0x80 && uiZhGlyphIndex(cp) < 0) {
            printf("MISSING_GLYPH  ZH_TW index %d U+%04X in \"%s\"\n", s, cp, v);
            bad++;
          }
        }
        setLang(LANG_EN);
        std::string fe = extractFmts(T((StrId)s));
        std::string fz = extractFmts(v);
        if (fe != fz) {
          printf("FMT_MISMATCH  ZH_TW index %d: EN=[%s] ZH=[%s] \"%s\"\n", s, fe.c_str(), fz.c_str(), v);
          bad++;
        }
      } else {
        for (const unsigned char *p = (const unsigned char *)v; *p; p++)
          if (*p > 0x7F) { printf("NON-ASCII  %s index %d: \"%s\"\n", LANG[l], s, v); bad++; break; }
      }
    }
  }
  setLang(LANG_ZH_TW);
  for (int d = 1; d <= DEX_COUNT; d++) checkGlyphs("DEX", d, dexName(d), bad);
  for (int m = 1; m < MOVE_COUNT; m++) checkGlyphs("MOVE", m, moveName(m), bad);
  for (int t = 0; t < TYPE_COUNT; t++) checkGlyphs("TYPE", t, typeNameLoc(t), bad);
  for (int r = 0; r < REGION_COUNT; r++) checkGlyphs("REGION", r, regionNameLoc(r), bad);
  for (int r = 0; r < GYM_REGIONS; r++) {
    for (int i = 0; i < TRAINER_COUNT; i++) {
      checkGlyphs("TRAINER", r * 100 + i, trainerNameLoc(r, i), bad);
      checkGlyphs("PLACE", r * 100 + i, trainerPlaceLoc(r, i), bad);
    }
  }
  printf("%s: %d languages x %d strings + %d dex + %d moves + %d types + %d regions + %d trainers\n",
         bad ? "FAIL" : "PASS", LANG_COUNT, STR_COUNT, DEX_COUNT, MOVE_COUNT - 1,
         TYPE_COUNT, REGION_COUNT, GYM_REGIONS * TRAINER_COUNT);
  return bad ? 1 : 0;
}
