#pragma once
#include <stdint.h>

// Decode one UTF-8 codepoint from *p and advance *p.
// Returns 0 at end-of-string. Invalid sequences return '?' and advance 1 byte.
uint32_t uiUtf8Next(const char **p);

// Returns true if the UTF-8 string contains any non-ASCII byte (>= 0x80).
bool uiHasNonAscii(const char *s);

// Measure exact rendered pixel width of a UTF-8 string at the given textSize.
// For pure ASCII strings this equals strlen(s) * 6 * size (exact match with GLCD 5x7).
int uiTextWidth(const char *s, uint8_t size);

// Look up a codepoint in the compact zh-TW bitmap table. Returns index >= 0 or -1.
int uiZhGlyphIndex(uint32_t cp);

// Draw a single CJK/fullwidth glyph using a horizontal-run fill callback.
// Returns the horizontal advance in pixels.
typedef void (*UiFillRectFn)(void *ctx, int x, int y, int w, int h, uint16_t color);
int uiDrawZhGlyph(uint32_t cp, int x, int y, uint8_t size, uint16_t color,
                  UiFillRectFn fillFn, void *ctx);

// Helper templates so the exact same code compiles against both Arduino_Canvas
// (Arduino_GFX on ESP32-S3) and the desktop emulator's Arduino_Canvas shim.
template <typename Gfx>
static inline void uiGfxFillRectThunk(void *ctx, int x, int y, int w, int h, uint16_t color) {
  static_cast<Gfx *>(ctx)->fillRect(x, y, w, h, color);
}

template <typename Gfx>
static inline int uiDrawText(Gfx *gfx, const char *s, int x, int y, uint8_t size, uint16_t color) {
  if (!s) return x;
  if (!size) size = 1;
  gfx->setTextSize(size);
  gfx->setTextColor(color);
  // Fast path: pure ASCII keeps exact native draw behavior.
  if (!uiHasNonAscii(s)) {
    gfx->setCursor(x, y);
    gfx->print(s);
    int w = 0;
    for (const char *q = s; *q; q++) w += 6 * size;
    return x + w;
  }
  const char *p = s;
  int cx = x;
  while (uint32_t cp = uiUtf8Next(&p)) {
    if (cp == '\n') {
      cx = x;
      y += (size == 1 ? 12 : 8 * size);
      continue;
    }
    if (cp < 0x80) {
      gfx->setCursor(cx, y);
      gfx->print((char)cp);
      cx += 6 * size;
    } else {
      cx += uiDrawZhGlyph(cp, cx, y, size, color, uiGfxFillRectThunk<Gfx>, gfx);
    }
  }
  return cx;
}

template <typename Gfx>
static inline int uiDrawCentered(Gfx *gfx, const char *s, int centerX, int y, uint8_t size, uint16_t color) {
  int w = uiTextWidth(s, size);
  return uiDrawText(gfx, s, centerX - w / 2, y, size, color);
}

template <typename Gfx>
static inline int uiDrawRight(Gfx *gfx, const char *s, int rightX, int y, uint8_t size, uint16_t color) {
  int w = uiTextWidth(s, size);
  return uiDrawText(gfx, s, rightX - w, y, size, color);
}
