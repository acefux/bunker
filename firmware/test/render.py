"""Draws the commands the sketch sent to the screen, as the screen would."""
import glob, os
from PIL import Image, ImageDraw, ImageFont

def font(px):
    for p in ("/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf", "DejaVuSansMono-Bold.ttf"):
        try: return ImageFont.truetype(p, int(px * 0.82))
        except OSError: pass
    return ImageFont.load_default(px * 0.8)

S = 2
def rgb(c): c = int(c); return ((c >> 11) << 3, (c >> 5 & 63) << 2, (c & 31) << 3)

pages = sorted(glob.glob("out/*.txt"))
sheet = Image.new("RGB", (4 * 340 * S, 2 * 270 * S), "#888")
for i, path in enumerate(pages):
    im = Image.new("RGB", (320 * S, 240 * S)); d = ImageDraw.Draw(im)
    for line in open(path):
        op, rest = line.rstrip("\n").split(" ", 1)
        if op == "fill":
            x, y, w, h, c = map(int, rest.split(","))
            d.rectangle((x*S, y*S, (x+w)*S-1, (y+h)*S-1), fill=rgb(c))
        else:
            x, y, w, h, f, fg, bg, ax, ay, _, t = rest.split(",", 10)
            x, y, w, h = int(x)*S, int(y)*S, int(w)*S, int(h)*S
            d.rectangle((x, y, x+w-1, y+h-1), fill=rgb(bg))
            px = {"0": x, "1": x+w/2, "2": x+w-1}[ax]
            d.text((px, y+h/2), t.strip('"'), fill=rgb(fg), font=font((32 if f == "1" else 16)*S),
                   anchor={"0": "lm", "1": "mm", "2": "rm"}[ax])
    ox, oy = (i % 4)*340*S+20, (i // 4)*270*S+20
    sheet.paste(im, (ox, oy))
    ImageDraw.Draw(sheet).text((ox, oy+242*S), os.path.basename(path)[:-4], fill="black", font=font(14*S))
sheet.save("out/screens.png")
