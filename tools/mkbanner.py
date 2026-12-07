#!/usr/bin/env python3
"""Makes a GameCube banner (BNR1, 6496 bytes) for Swiss: apps/<name>/default.dol + opening.bnr.
  mkbanner.py make <wolf3d|spear> opening.bnr [preview.png]"""
import struct, sys, os
from PIL import Image, ImageDraw, ImageFont
W, H = 96, 32
def enc(img):
    out = bytearray()
    for ty in range(0, H, 4):
        for tx in range(0, W, 4):
            for y in range(4):
                for x in range(4):
                    r, g, b, a = img.getpixel((tx + x, ty + y))
                    out += struct.pack(">H", 0x8000 | (r >> 3) << 10 | (g >> 3) << 5 | (b >> 3) if a >= 224 else (a >> 5) << 12 | (r >> 4) << 8 | (g >> 4) << 4 | (b >> 4))
    return bytes(out)
def dec(data):
    img = Image.new("RGBA", (W, H)); o = 0
    for ty in range(0, H, 4):
        for tx in range(0, W, 4):
            for y in range(4):
                for x in range(4):
                    v = struct.unpack_from(">H", data, o)[0]; o += 2
                    if v & 0x8000: px = (((v >> 10) & 31) * 255 // 31, ((v >> 5) & 31) * 255 // 31, (v & 31) * 255 // 31, 255)
                    else: px = (((v >> 8) & 15) * 17, ((v >> 4) & 15) * 17, (v & 15) * 17, ((v >> 12) & 7) * 255 // 7)
                    img.putpixel((tx + x, ty + y), px)
    return img
def fixed(s, n): return s.encode("latin-1", "replace")[:n - 1].ljust(n, b"\0")
def font(size, bold):
    for p in ("/usr/share/fonts/google-noto/NotoSans-%s.ttf" % ("Bold" if bold else "Regular"), "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans%s.ttf" % ("-Bold" if bold else ""),
              "/usr/share/fonts/liberation-sans/LiberationSans-%s.ttf" % ("Bold" if bold else "Regular")):
        if os.path.exists(p): return ImageFont.truetype(p, size)
    return ImageFont.load_default()
GAMES = {"wolf3d": ("Wolfenstein 3D", "Wolfenstein", (150, 20, 20)), "spear": ("Spear of Destiny", "Spear of Destiny", (40, 40, 130))}
def art(game):
    title, short, (r, g, b) = GAMES[game]
    S = 4; im = Image.new("RGBA", (W * S, H * S)); d = ImageDraw.Draw(im)
    for y in range(H * S):   # vertical gradient
        t = y / (H * S); d.line([(0, y), (W * S, y)], fill=(int(r - r * 0.5 * t), int(g - g * 0.5 * t), int(b - b * 0.5 * t), 255))
    size = 16 * S
    while d.textlength(short, font=font(size, True)) > (W - 8) * S:
        size -= S
    d.text((4 * S, 2 * S), short, font=font(size, True), fill=(255, 255, 255, 255))
    d.text((4 * S, 20 * S), "GameCube", font=font(8 * S, False), fill=(255, 235, 150, 255))
    return im.resize((W, H), Image.LANCZOS)
if __name__ == "__main__":
    a = sys.argv[1:]
    if a[:1] == ["make"] and len(a) >= 3 and a[1] in GAMES:
        im = art(a[1]); name = GAMES[a[1]][0]
        b = b"BNR1" + b"\0" * 28 + enc(im) + fixed(name, 32) + fixed("Intenseflow", 32) + fixed(name, 64) + fixed("Intenseflow", 64) + fixed("Wolf4SDL/Intenseflow engine port (GPL-2). Game files are not included: put your own in this folder.", 128)
        assert len(b) == 6496; open(a[2], "wb").write(b)
        if len(a) > 3: im.resize((W * 6, H * 6), Image.NEAREST).save(a[3])
    else: sys.exit(__doc__)
