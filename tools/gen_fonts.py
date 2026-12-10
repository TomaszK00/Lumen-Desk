#!/usr/bin/env python3
"""
Generator wygładzanych czcionek (4 bity / piksel) dla Lumen Desk.
Wynik: src/fonts_aa.h  (Inter – SIL OFL 1.1, ikony Lucide – ISC)

Użycie:  python tools/gen_fonts.py [katalog_z_Inter] [lucide.ttf]
"""
import sys, os
from PIL import Image, ImageDraw, ImageFont

INTER = sys.argv[1] if len(sys.argv) > 1 else "/usr/share/fonts/opentype/inter"
LUCIDE = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(__file__), "lucide.ttf")
OUT = os.path.join(os.path.dirname(__file__), "..", "src", "fonts_aa.cpp")
OUTH = os.path.join(os.path.dirname(__file__), "..", "src", "fonts_aa.h")

TEXT = "".join(chr(c) for c in range(32, 127)) + "ąćęłńóśźżĄĆĘŁŃÓŚŹŻ°·–…•€£×→←↑↓"
NUM = "0123456789:.,-+% °"

# nazwa, plik, rozmiar px, znaki, tnum (cyfry o stałej szerokości)
FONTS = [
    ("F11", "Inter-Medium.otf", 11, TEXT, True),
    ("F13", "Inter-Medium.otf", 13, TEXT, True),
    ("F13B", "Inter-SemiBold.otf", 13, TEXT, True),
    ("F16", "Inter-SemiBold.otf", 16, TEXT, True),
    ("F20", "Inter-SemiBold.otf", 20, TEXT, True),
    ("F26", "InterDisplay-SemiBold.otf", 26, TEXT, True),
    ("N34", "InterDisplay-Medium.otf", 34, NUM + "$€£ABCDEFGHIJKLMNOPQRSTUVWXYZ", True),
    ("N40", "InterDisplay-Medium.otf", 40, NUM, True),
    ("N48", "InterDisplay-Medium.otf", 48, NUM + "$€£", True),
    ("N64", "InterDisplay-Light.otf", 64, NUM, True),
    ("N104", "InterDisplay-ExtraLight.otf", 104, NUM, True),
]

ICONS = {  # nazwa: kod w lucide.ttf
    "droplet": 0xE0B8, "wind": 0xE1AF, "gauge": 0xE1BE, "sunrise": 0xE17C, "sunset": 0xE17D, "wifi": 0xE1AD,
    "cpu": 0xE0AD, "thermo": 0xE185, "memory": 0xE449, "disk": 0xE0F0, "down": 0xE046, "up": 0xE04E, "sun": 0xE17B,
    "moon": 0xE121, "clock": 0xE08B, "timer": 0xE1DF, "calendar": 0xE067, "bell": 0xE05D, "alarm": 0xE03A,
    "image": 0xE0F9, "bitcoin": 0xE05F, "trendup": 0xE190, "trenddown": 0xE18F, "globe": 0xE0EB, "refresh": 0xE148,
    "pin": 0xE114, "umbrella": 0xE198, "zap": 0xE1B3, "monitor": 0xE120, "router": 0xE3C2, "activity": 0xE038,
    "leaf": 0xE2DD, "cloudrain": 0xE092, "coins": 0xE09B, "banknote": 0xE056, "gift": 0xE0E4, "party": 0xE346,
    "play": 0xE13F, "pause": 0xE131, "reset": 0xE14B, "skip": 0xE163, "plus": 0xE140, "minus": 0xE11F,
    "check": 0xE070, "x": 0xE1B1, "sliders": 0xE299, "sundim": 0xE298, "signal": 0xE25E, "info": 0xE0FE,
    "server": 0xE156, "hourglass": 0xE295, "radio": 0xE408, "landmark": 0xE239, "eye": 0xE0BE,
    "volume": 0xE1AA, "sunmoon": 0xE2B1, "palette": 0xE1DC, "download": 0xE08D,
    "cloudup": 0xE095, "github": 0xE0E9, "usb": 0xE359, "alert": 0xE192, "circlecheck": 0xE225, "circlex": 0xE088,
}
ICON_SIZES = [16, 22, 30]


def render_font(path, size, chars, tnum):
    f = ImageFont.truetype(path, size, layout_engine=ImageFont.Layout.RAQM)
    feats = ["tnum"] if tnum else None
    asc, desc = f.getmetrics()
    glyphs = []
    for ch in sorted(set(chars)):
        try:
            bbox = f.getbbox(ch, anchor="ls", features=feats)
        except Exception:
            continue
        adv = round(f.getlength(ch, features=feats))
        x0, y0, x1, y1 = bbox
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        data = b""
        if w and h:
            im = Image.new("L", (w, h), 0)
            ImageDraw.Draw(im).text((-x0, -y0), ch, font=f, anchor="ls", fill=255, features=feats)
            px = list(im.tobytes())
            nib = [min(15, (p + 8) // 17) for p in px]
            if len(nib) % 2:
                nib.append(0)
            data = bytes((nib[i] << 4) | nib[i + 1] for i in range(0, len(nib), 2))
        glyphs.append((ord(ch), w, h, x0, y0, adv, data))
    return glyphs, asc, desc


HDR = []


def emit(name, glyphs, asc, desc, out):
    bm, entries, off = bytearray(), [], 0
    for code, w, h, x0, y0, adv, data in glyphs:
        entries.append(f"{{0x{code:04X},{w},{h},{x0},{y0},{adv},{off}}}")
        bm += data
        off += len(data)
    out.append(f"static const uint8_t {name}_bm[] PROGMEM = {{{','.join(str(b) for b in bm)}}};")
    out.append(f"static const AAGlyph {name}_g[] PROGMEM = {{{','.join(entries)}}};")
    out.append(f"const AAFont {name} = {{{name}_g, {len(glyphs)}, {name}_bm, {asc}, {desc}}};")
    HDR.append(f"extern const AAFont {name};")
    return len(bm)


def main():
    out = ["// Wygenerowane przez tools/gen_fonts.py – nie edytować ręcznie.",
           "// Inter (c) Rasmus Andersson, SIL OFL 1.1; ikony Lucide, licencja ISC.",
           "#include \"fonts_aa.h\""]
    total = 0
    for name, file, size, chars, tnum in FONTS:
        g, a, d = render_font(os.path.join(INTER, file), size, chars, tnum)
        total += emit(name, g, a, d, out)
    for s in ICON_SIZES:
        f = ImageFont.truetype(LUCIDE, s)
        glyphs = []
        for k, code in sorted(ICONS.items(), key=lambda kv: kv[1]):
            ch = chr(code)
            bbox = f.getbbox(ch, anchor="ls")
            x0, y0, x1, y1 = bbox
            w, h = x1 - x0, y1 - y0
            im = Image.new("L", (w, h), 0)
            ImageDraw.Draw(im).text((-x0, -y0), ch, font=f, anchor="ls", fill=255)
            px = list(im.tobytes())
            nib = [min(15, (p + 8) // 17) for p in px]
            if len(nib) % 2:
                nib.append(0)
            data = bytes((nib[i] << 4) | nib[i + 1] for i in range(0, len(nib), 2))
            glyphs.append((code, w, h, x0, y0, round(f.getlength(ch)), data))
        a, d = f.getmetrics()
        total += emit(f"I{s}", glyphs, a, d, out)
    hdr = ["// Wygenerowane przez tools/gen_fonts.py – nie edytować ręcznie.", "#pragma once", "#include \"gfx2.h\""] + HDR
    hdr.append("// kody ikon (Lucide)")
    for k, code in ICONS.items():
        hdr.append(f"#define IC_{k.upper()} \"{chr(code)}\"")
    open(OUT, "w", encoding="utf-8").write("\n".join(out) + "\n")
    open(OUTH, "w", encoding="utf-8").write("\n".join(hdr) + "\n")
    print(f"OK: {OUT}  ({total / 1024:.0f} kB bitmap)")


if __name__ == "__main__":
    main()
