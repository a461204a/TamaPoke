#include "ui_text.h"
#include "zh_font.h"
#include <stddef.h>

uint32_t uiUtf8Next(const char **p) {
  const unsigned char *s = (const unsigned char *)*p;
  if (!s || !*s) return 0;
  uint8_t c = s[0];
  if (c < 0x80) {
    *p += 1;
    return c;
  }
  if ((c & 0xE0) == 0xC0 && (s[1] & 0xC0) == 0x80) {
    uint32_t cp = ((uint32_t)(c & 0x1F) << 6) | (s[1] & 0x3F);
    if (cp >= 0x80) {
      *p += 2;
      return cp;
    }
  }
  if ((c & 0xF0) == 0xE0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
    uint32_t cp = ((uint32_t)(c & 0x0F) << 12) | ((uint32_t)(s[1] & 0x3F) << 6) | (s[2] & 0x3F);
    if (cp >= 0x800) {
      *p += 3;
      return cp;
    }
  }
  if ((c & 0xF8) == 0xF0 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80 && (s[3] & 0xC0) == 0x80) {
    uint32_t cp = ((uint32_t)(c & 0x07) << 18) | ((uint32_t)(s[1] & 0x3F) << 12) |
                  ((uint32_t)(s[2] & 0x3F) << 6) | (s[3] & 0x3F);
    if (cp >= 0x10000 && cp <= 0x10FFFF) {
      *p += 4;
      return cp;
    }
  }
  *p += 1;
  return '?';
}

bool uiHasNonAscii(const char *s) {
  if (!s) return false;
  for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
    if (*p >= 0x80) return true;
  }
  return false;
}

static inline int zhGlyphAdvance(uint8_t size) {
  if (size <= 1) return 13;  // 12px glyph + 1px spacing
  if (size == 2) return 17;  // 16px glyph + 1px spacing
  if (size == 3) return 26;  // 24px (12x2) + 2px spacing
  if (size == 4) return 34;  // 32px (16x2) + 2px spacing
  int scale = size / 2;
  return 16 * scale + scale;
}

int uiTextWidth(const char *s, uint8_t size) {
  if (!s) return 0;
  if (!size) size = 1;
  const char *p = s;
  int w = 0, maxW = 0;
  while (uint32_t cp = uiUtf8Next(&p)) {
    if (cp == '\n') {
      if (w > maxW) maxW = w;
      w = 0;
      continue;
    }
    if (cp < 0x80) w += 6 * size;
    else w += zhGlyphAdvance(size);
  }
  return w > maxW ? w : maxW;
}

int uiZhGlyphIndex(uint32_t cp) {
  if (cp > 0xFFFF) return -1;
  uint16_t target = (uint16_t)cp;
  int lo = 0, hi = ZH_GLYPH_COUNT - 1;
  while (lo <= hi) {
    int mid = (lo + hi) >> 1;
    uint16_t v = pgm_read_word(&ZH_CP[mid]);
    if (v == target) return mid;
    if (v < target) lo = mid + 1;
    else hi = mid - 1;
  }
  return -1;
}

static inline bool readBit(const uint8_t *bm, int bitIdx) {
  uint8_t b = pgm_read_byte(bm + (bitIdx >> 3));
  return (b >> (7 - (bitIdx & 7))) & 1;
}

int uiDrawZhGlyph(uint32_t cp, int x, int y, uint8_t size, uint16_t color,
                  UiFillRectFn fillFn, void *ctx) {
  if (!size) size = 1;
  bool use12 = (size == 1 || size == 3);
  int gsize = use12 ? 12 : 16;
  int scale = (size == 1 || size == 2) ? 1 : (size == 3 || size == 4 ? 2 : size / 2);
  // Vertically align with the 8*size ASCII box.
  int gy = (size == 1) ? (y - 2) : y;
  int adv = zhGlyphAdvance(size);

  int idx = uiZhGlyphIndex(cp);
  if (idx < 0) {
    // Missing glyph fallback: crisp hollow box.
    int bw = gsize * scale;
    fillFn(ctx, x, gy, bw, scale, color);
    fillFn(ctx, x, gy + bw - scale, bw, scale, color);
    fillFn(ctx, x, gy, scale, bw, color);
    fillFn(ctx, x + bw - scale, gy, scale, bw, color);
    return adv;
  }

  const uint8_t *bm = use12 ? (ZH_BM_12 + (size_t)idx * ZH_BYTES_12)
                            : (ZH_BM_16 + (size_t)idx * ZH_BYTES_16);
  for (int row = 0; row < gsize; row++) {
    int base = row * gsize;
    int col = 0;
    while (col < gsize) {
      if (!readBit(bm, base + col)) { col++; continue; }
      int start = col;
      while (col < gsize && readBit(bm, base + col)) col++;
      fillFn(ctx, x + start * scale, gy + row * scale, (col - start) * scale, scale, color);
    }
  }
  return adv;
}
