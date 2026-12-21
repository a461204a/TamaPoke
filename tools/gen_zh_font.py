#!/usr/bin/env python3
"""Generate zh_font.h: compact subsetted 12x12 and 16x16 1-bit bitmap fonts
for every non-ASCII UTF-8 character used in i18n.cpp, dex_names_zhtw.h, and
TamaPoke.ino string literals.

Uses WenQuanYi Zen Hei Sharp (embedded CJK pixel bitmaps) for crisp rendering.

Usage:
  python3 tools/gen_zh_font.py
"""
import os
import re
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT_PATH = "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc"
FONT_INDEX = 2  # WenQuanYi Zen Hei Sharp

SCAN_FILES = [
    os.path.join(ROOT, "i18n.cpp"),
    os.path.join(ROOT, "dex_names_zhtw.h"),
    os.path.join(ROOT, "move_names_zhtw.h"),
    os.path.join(ROOT, "trainer_names_zhtw.h"),
    os.path.join(ROOT, "TamaPoke.ino"),
]

# Extra characters always included (e.g. language selector label).
EXTRA_CHARS = "繁體中文"

STRING_RE = re.compile(r'"((?:\\.|[^"\\])*)"')


def strip_comments(src):
    # Remove // line comments outside strings (good enough for scanning literals).
    out = []
    for line in src.splitlines():
        if line.lstrip().startswith("//"):
            continue
        out.append(line)
    return "\n".join(out)


def collect_codepoints():
    cps = set(ord(ch) for ch in EXTRA_CHARS if ord(ch) >= 0x80)
    for path in SCAN_FILES:
        with open(path, encoding="utf-8") as f:
            text = strip_comments(f.read())
        for m in STRING_RE.finditer(text):
            s = m.group(1)
            for ch in s:
                cp = ord(ch)
                if cp >= 0x80:
                    if cp > 0xFFFF:
                        raise SystemExit(f"Non-BMP codepoint U+{cp:X} ({ch}) not supported in uint16_t table")
                    cps.add(cp)
    return sorted(cps)


def center_crop_to_cell(img_l, cell_size, thresh):
    """Threshold grayscale image and center its bounding box inside cell_size x cell_size."""
    bw = img_l.point(lambda p: 255 if p >= thresh else 0, mode="1")
    bbox = bw.getbbox()
    out = Image.new("1", (cell_size, cell_size), 0)
    if not bbox:
        return out
    x0, y0, x1, y1 = bbox
    gw, gh = x1 - x0, y1 - y0
    crop = bw.crop((x0, y0, x1, y1))
    if gw > cell_size or gh > cell_size:
        crop = crop.resize((min(gw, cell_size), min(gh, cell_size)), Image.NEAREST)
        gw, gh = crop.size
    dx = (cell_size - gw) // 2
    dy = (cell_size - gh) // 2
    out.paste(crop, (dx, dy))
    return out


def render_glyph(ch, font, size, thresh):
    # Clean handcrafted middle dot for 卡璞・鳴鳴 etc.
    if ch == "・":
        out = Image.new("1", (size, size), 0)
        d = ImageDraw.Draw(out)
        if size == 12:
            d.rectangle([5, 5, 6, 6], fill=1)
        else:
            d.rectangle([7, 7, 8, 8], fill=1)
        return out

    # Fullwidth punctuation looks best vertically centered/positioned nicely.
    pad = 4
    img = Image.new("L", (size + pad * 2, size + pad * 2), 0)
    d = ImageDraw.Draw(img)
    d.text((pad, pad), ch, fill=255, font=font)
    bw = img.point(lambda p: 255 if p >= thresh else 0, mode="1")

    # Use native baseline when it fits inside the cell cleanly; only recenter if clipped/off.
    # For WQY Sharp, drawing at (pad, pad) maps nicely to [pad..pad+size].
    cell = bw.crop((pad, pad, pad + size, pad + size))
    bbox_full = bw.getbbox()
    bbox_cell = cell.getbbox()
    if bbox_full is None:
        return Image.new("1", (size, size), 0)
    fx0, fy0, fx1, fy1 = bbox_full
    # If full glyph fits inside [pad..pad+size] without losing pixels, keep native position
    # except horizontally center very narrow punctuation like ！ ？ ：.
    if fx0 >= pad and fy0 >= pad and fx1 <= pad + size and fy1 <= pad + size:
        if ch in "！？：":
            return center_crop_to_cell(img, size, thresh)
        return cell
    return center_crop_to_cell(img, size, thresh)


def pack_bits(img_1):
    w, h = img_1.size
    px = img_1.load()
    bits = []
    for y in range(h):
        for x in range(w):
            bits.append(1 if px[x, y] else 0)
    # Pad to byte boundary (12*12=144 bits = 18 bytes; 16*16=256 bits = 32 bytes)
    out = bytearray()
    for i in range(0, len(bits), 8):
        b = 0
        for j in range(8):
            if i + j < len(bits) and bits[i + j]:
                b |= 1 << (7 - j)
        out.append(b)
    return bytes(out)


def fmt_bytes(data, per_line=18):
    lines = []
    for i in range(0, len(data), per_line):
        chunk = data[i:i + per_line]
        lines.append("  " + ", ".join(f"0x{b:02X}" for b in chunk) + ",")
    return "\n".join(lines)


def main():
    cps = collect_codepoints()
    print(f"Collected {len(cps)} unique non-ASCII codepoints")

    f12 = ImageFont.truetype(FONT_PATH, 12, index=FONT_INDEX)
    f16 = ImageFont.truetype(FONT_PATH, 16, index=FONT_INDEX)

    data12 = bytearray()
    data16 = bytearray()
    for cp in cps:
        ch = chr(cp)
        g12 = render_glyph(ch, f12, 12, 100)
        g16 = render_glyph(ch, f16, 16, 100)
        data12.extend(pack_bits(g12))
        data16.extend(pack_bits(g16))

    cp_bytes = len(cps) * 2
    total = cp_bytes + len(data12) + len(data16)
    print(f"Size: table={cp_bytes}B, 12x12={len(data12)}B, 16x16={len(data16)}B, total={total}B ({total/1024:.1f} KB)")

    out_path = os.path.join(ROOT, "zh_font.h")
    cp_lines = []
    for i in range(0, len(cps), 12):
        chunk = cps[i:i + 12]
        cp_lines.append("  " + ", ".join(f"0x{c:04X}" for c in chunk) + ",")

    content = f"""#pragma once
#include <stdint.h>
#ifdef ARDUINO
#include <pgmspace.h>
#else
#ifndef PROGMEM
#define PROGMEM
#endif
#ifndef pgm_read_byte
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#endif
#ifndef pgm_read_word
#define pgm_read_word(p) (*(const uint16_t *)(p))
#endif
#endif

// GENERATED by tools/gen_zh_font.py from WenQuanYi Zen Hei Sharp.
// Do not edit by hand; run `python3 tools/gen_zh_font.py` after changing zh-TW strings.
// Glyphs: {len(cps)} (table {cp_bytes}B + 12x12 {len(data12)}B + 16x16 {len(data16)}B = {total}B)

#define ZH_GLYPH_COUNT {len(cps)}
#define ZH_BYTES_12 18
#define ZH_BYTES_16 32

static const uint16_t ZH_CP[ZH_GLYPH_COUNT] PROGMEM = {{
{chr(10).join(cp_lines)}
}};

// Tightly packed 12x12 1-bit bitmaps, row-major MSB-first (18 bytes/glyph).
static const uint8_t ZH_BM_12[ZH_GLYPH_COUNT * ZH_BYTES_12] PROGMEM = {{
{fmt_bytes(data12, 18)}
}};

// Tightly packed 16x16 1-bit bitmaps, row-major MSB-first (32 bytes/glyph).
static const uint8_t ZH_BM_16[ZH_GLYPH_COUNT * ZH_BYTES_16] PROGMEM = {{
{fmt_bytes(data16, 16)}
}};
"""
    with open(out_path, "w", encoding="utf-8") as f:
        f.write(content)
    print(f"Wrote {out_path}")


if __name__ == "__main__":
    main()
