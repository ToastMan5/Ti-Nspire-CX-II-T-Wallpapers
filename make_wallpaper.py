#!/usr/bin/env python3
"""Convert images to calculator wallpapers (320x240 raw RGB565, little-endian).

  pip install pillow

One image -> one file:
  python make_wallpaper.py photo.jpg --dim 0.7                 # writes wallpaper.bin.tns
  python make_wallpaper.py photo.jpg -o wp1.bin.tns --dim 0.7

Several images -> a numbered set for the wallpaper menu (wp1.bin.tns, wp2.bin.tns, ...):
  python make_wallpaper.py a.jpg b.png c.jpg --dim 0.7 --outdir wallpapers

Options:
  --dim 0.6    darker (0..1), keeps white text readable
  --fit        letterbox instead of cropping to fill
"""
import argparse, os, struct
from PIL import Image, ImageEnhance

W, H = 320, 240

def convert(path, dim, fit):
    im = Image.open(path).convert("RGB")
    if fit:
        im.thumbnail((W, H), Image.LANCZOS)
        bg = Image.new("RGB", (W, H), (0, 0, 0))
        bg.paste(im, ((W - im.width) // 2, (H - im.height) // 2))
        im = bg
    else:
        s = max(W / im.width, H / im.height)
        im = im.resize((round(im.width * s), round(im.height * s)), Image.LANCZOS)
        l, t = (im.width - W) // 2, (im.height - H) // 2
        im = im.crop((l, t, l + W, t + H))
    if dim != 1.0:
        im = ImageEnhance.Brightness(im).enhance(dim)
    out = bytearray()
    for r, g, b in im.tobytes()[0:0] or zip(*[iter(im.tobytes())] * 3):
        out += struct.pack("<H", ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3))
    assert len(out) == W * H * 2
    return bytes(out)

ap = argparse.ArgumentParser()
ap.add_argument("images", nargs="+")
ap.add_argument("-o", "--out", help="output file (single image only)")
ap.add_argument("--outdir", help="write wp1.bin.tns, wp2.bin.tns, ... into this folder")
ap.add_argument("--dim", type=float, default=1.0)
ap.add_argument("--fit", action="store_true")
a = ap.parse_args()

if a.outdir or len(a.images) > 1:
    outdir = a.outdir or "wallpapers"
    os.makedirs(outdir, exist_ok=True)
    for n, p in enumerate(a.images, 1):
        dest = os.path.join(outdir, "wp%d.bin.tns" % n)
        open(dest, "wb").write(convert(p, a.dim, a.fit))
        print("wrote", dest, "<-", p)
else:
    dest = a.out or "wallpaper.bin.tns"
    open(dest, "wb").write(convert(a.images[0], a.dim, a.fit))
    print("wrote", dest, W * H * 2, "bytes")
