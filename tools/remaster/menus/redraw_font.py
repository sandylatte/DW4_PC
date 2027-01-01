"""Redraws the basic letters, digits and signs of the game's lettering sheet from a clean outline font.
Each new letter fills the box the old one filled, so spacing and line breaks stay the same.
The font must be a thin one: every line is then drawn with a round pen as wide as the old letters' lines.
    python -I redraw_font.py SOURCE.png CELLS.tsv SHEET_4X.png OUT.png THIN_FONT.ttf"""
import csv, sys
import cv2, numpy as np
from PIL import Image, ImageDraw, ImageFont
src_p, cells_p, sheet_p, out_p, font_p = sys.argv[1:]
src, out = cv2.imread(src_p, -1), cv2.imread(sheet_p, -1)
assert out.shape[0] == src.shape[0] * 4 and src.shape[2] == out.shape[2] == 4
SS = 4  # drawn 4x larger than the final sheet, then averaged down
font = ImageFont.truetype(font_p, 1000)
THIN = 7  # what the thin font itself adds, in drawn pixels
PEN = 3.0  # line width of the old letters in texels
KEEP = set("~^_<>-+")  # simple strokes whose shape differs between fonts
n = 0
for r in csv.DictReader(open(cells_p), delimiter="\t"):
    if r["source"] != "font" or not r["label"].startswith("U+"):
        continue
    ch = chr(int(r["label"][2:], 16))
    if not (" " < ch < "\x7f") or ch in KEEP:
        continue
    x0, y0, x1, y1 = (int(r[k]) for k in ("x0", "y0", "x1", "y1"))
    a = src[y0:y1, x0:x1, 3].astype(np.float32) / 255
    a = a[::-1]  # the sheet is stored upside down
    ys, xs = np.nonzero(a.max(1) > .15)[0], np.nonzero(a.max(0) > .15)[0]
    if not len(ys):
        continue
    # box edges at a fraction of a texel: a faint first or last row counts for as much as it covers
    t, b = ys[0] + 1 - a[ys[0]].max(), ys[-1] + a[ys[-1]].max()
    l, rr = xs[0] + 1 - a[:, xs[0]].max(), xs[-1] + a[:, xs[-1]].max()
    h, w = y1 - y0, x1 - x0
    # clear edges, so no thin lines from the neighbour letter: moved aside where there is room, narrowed where not
    wide = rr - l
    l = max(l, .6); rr = min(l + wide, w - .6); l = max(.6, rr - wide)
    k = 4 * SS
    gw, gh = max(1, round((rr - l) * k)), max(1, round((b - t) * k))
    g = Image.new("L", (3000, 3000))
    ImageDraw.Draw(g).text((800, 800), ch, fill=255, font=font)
    g = np.array(g.crop(g.getbbox()))
    # the thin letter fills the box less half a pen on each side, then the pen goes over it
    pen = round(min(PEN * k, gw, gh)) - THIN
    iw, ih = max(1, gw - pen), max(1, gh - pen)
    big = np.zeros((h * k + 2 * k, w * k + 2 * k), np.uint8)
    px, py = round(l * k) + k + (gw - iw) // 2, round(t * k) + k + (gh - ih) // 2
    big[py:py + ih, px:px + iw] = cv2.resize(g, (iw, ih), interpolation=cv2.INTER_AREA)
    big = np.where(big > 40, 255, 0).astype(np.uint8)
    big = cv2.dilate(big, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (pen, pen)))[k:-k, k:-k]
    alpha = cv2.resize(big, (w * 4, h * 4), interpolation=cv2.INTER_AREA)[::-1]
    solid = src[y0:y1, x0:x1][src[y0:y1, x0:x1, 3] == 255]
    cell = out[y0 * 4:y1 * 4, x0 * 4:x1 * 4]
    cell[..., :3] = np.median(solid[:, :3], axis=0) if len(solid) else 239
    cell[..., 3] = alpha
    n += 1
assert n > 70, n
cv2.imwrite(out_p, out)
print(n, "letters redrawn")
