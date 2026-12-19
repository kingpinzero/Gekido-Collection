"""Gekido Collection bezels (original artwork, no brand marks).
PS1: a 90s CRT TV seen from the front; only its sides show beside the 4:3 game
(1440x1080 centred in 1920x1080). GBA: a generic landscape handheld, the game
drawn in its screen at 960x640 (4x) -> bezel_gba.txt holds the screen rect."""
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops
import numpy as np, sys
OUT = sys.argv[1] if len(sys.argv) > 1 else '.'
S = 2                      # supersampling
W, H = 1920 * S, 1080 * S
import os
FONTS = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fonts') + '/'

def backdrop():
    y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    v = 1 - 0.6 * (((x / W - 0.5) * 1.3) ** 2 + ((y / H - 0.5) * 1.1) ** 2)
    glow = np.exp(-(((x / W - 0.5) / 0.55) ** 2 + ((y / H - 1.05) / 0.35) ** 2))
    r = 10 * v + 90 * glow; g = 9 * v + 8 * glow; b = 11 * v + 10 * glow
    rng = np.random.default_rng(7); n = rng.random((H, W)).astype(np.float32) * 5
    return Image.fromarray(np.dstack([r + n, g + n, b + n]).clip(0, 255).astype(np.uint8)).convert('RGBA')

def vgrad(w, h, top, bot):
    t = np.linspace(0, 1, h)[:, None, None]
    a = np.array(top, np.float32)[None, None, :]; b = np.array(bot, np.float32)[None, None, :]
    return Image.fromarray(np.repeat((a + (b - a) * t), w, 1).clip(0, 255).astype(np.uint8))

def rr_mask(w, h, box, r):
    m = Image.new('L', (w, h), 0); ImageDraw.Draw(m).rounded_rectangle(box, r, fill=255); return m

def paste_grad(img, box, r, top, bot):
    m = rr_mask(img.width, img.height, box, r)
    g = vgrad(img.width, img.height, top, bot).convert('RGBA')
    img.paste(g, (0, 0), m)
    return m

def shadow(img, mask, off=12 * S, blur=26 * S, alpha=170):
    sh = Image.new('RGBA', img.size, (0, 0, 0, 0)); a = mask.filter(ImageFilter.GaussianBlur(blur)).point(lambda v: v * alpha // 255)
    sh.putalpha(a); img.alpha_composite(sh, (0, off) if False else (0, 0))

# ------------------------------------------------------------------ PS1 TV
def tv():
    img = backdrop(); d = ImageDraw.Draw(img)
    gx0, gx1 = 240 * S, 1680 * S                 # the game covers this
    box = (gx0 - 205 * S, 50 * S, gx1 + 205 * S, H - 50 * S)
    m = rr_mask(W, H, box, 70 * S); shadow(img, m)
    paste_grad(img, box, 70 * S, (44, 44, 50), (18, 18, 22))
    # glossy top edge and darker lower lip
    d.rounded_rectangle(box, 70 * S, outline=(70, 70, 78), width=3 * S)
    # glass: dark rounded rim around the picture
    d.rounded_rectangle((gx0 - 34 * S, 90 * S, gx1 + 34 * S, H - 90 * S), 60 * S, fill=(8, 8, 10))
    d.rounded_rectangle((gx0 - 34 * S, 90 * S, gx1 + 34 * S, H - 90 * S), 60 * S, outline=(30, 30, 36), width=4 * S)
    # left: speaker grille
    lx0, lx1 = box[0] + 40 * S, gx0 - 60 * S
    for i in range(26):
        y = 230 * S + i * 24 * S
        d.rounded_rectangle((lx0, y, lx1, y + 10 * S), 5 * S, fill=(10, 10, 12))
        d.line((lx0 + 4 * S, y + 11 * S, lx1 - 4 * S, y + 11 * S), fill=(62, 62, 70), width=1 * S)
    # right: control panel
    rx0, rx1 = gx1 + 60 * S, box[2] - 40 * S; cx = (rx0 + rx1) // 2
    d.rounded_rectangle((rx0, 200 * S, rx1, 760 * S), 18 * S, fill=(24, 24, 28), outline=(58, 58, 66), width=2 * S)
    for k, y in enumerate((280, 420)):       # two knobs
        r = 46 * S
        d.ellipse((cx - r, y * S - r, cx + r, y * S + r), fill=(14, 14, 16))
        d.ellipse((cx - r + 6 * S, y * S - r + 6 * S, cx + r - 6 * S, y * S + r - 6 * S), fill=(52, 52, 58))
        d.rectangle((cx - 4 * S, y * S - r + 10 * S, cx + 4 * S, y * S - 8 * S), fill=(190, 190, 198))
    for i in range(4):                       # channel buttons
        y = 530 * S + i * 46 * S
        d.rounded_rectangle((cx - 44 * S, y, cx + 44 * S, y + 30 * S), 6 * S, fill=(40, 40, 46), outline=(80, 80, 88), width=1 * S)
    d.ellipse((cx - 11 * S, 820 * S, cx + 11 * S, 842 * S), fill=(230, 40, 40))       # power LED
    glow = Image.new('RGBA', img.size, (0, 0, 0, 0)); ImageDraw.Draw(glow).ellipse((cx - 30 * S, 801 * S, cx + 30 * S, 861 * S), fill=(255, 40, 40, 110))
    img.alpha_composite(glow.filter(ImageFilter.GaussianBlur(14 * S)))
    d.rounded_rectangle((cx - 38 * S, 880 * S, cx + 38 * S, 920 * S), 8 * S, fill=(36, 36, 40), outline=(90, 90, 98), width=2 * S)   # power
    # badge: 激 in red on the right, under the panel
    f = ImageFont.truetype(FONTS + 'DelaGothicOne-Regular.ttf', 64 * S)
    d.text((cx, 980 * S), '激', font=f, fill=(205, 32, 38), anchor='mm')
    d.rectangle((gx0, 0, gx1, H), fill=(0, 0, 0))           # under the game
    return img

# ------------------------------------------------------------------ GBA console
GBA_SCREEN = (480, 150, 960, 640)   # x, y, w, h in the 1920x1080 image (4x)
def gba():
    img = backdrop(); d = ImageDraw.Draw(img)
    x, y, w, h = [v * S for v in GBA_SCREEN]
    cy = y + h // 2 + 20 * S
    body = Image.new('L', (W, H), 0); bd = ImageDraw.Draw(body)
    bd.rounded_rectangle((x - 300 * S, y - 70 * S, x + w + 300 * S, y + h + 150 * S), 120 * S, fill=255)
    for sx in (x - 250 * S, x + w + 250 * S):   # rounded wings
        bd.ellipse((sx - 210 * S, cy - 320 * S, sx + 210 * S, cy + 320 * S), fill=255)
    shadow(img, body)
    g = vgrad(W, H, (58, 58, 66), (26, 26, 30)).convert('RGBA'); img.paste(g, (0, 0), body)
    edge = ImageChops.subtract(body, body.filter(ImageFilter.MinFilter(9)))
    img.paste((90, 90, 100, 255), (0, 0), edge)
    # shoulder buttons
    for sx, a0 in ((x - 250 * S, 205), (x + w + 250 * S, 285)):
        d.arc((sx - 216 * S, cy - 326 * S, sx + 216 * S, cy + 326 * S), a0, a0 + 50, fill=(110, 110, 120), width=14 * S)
    # screen bezel
    d.rounded_rectangle((x - 46 * S, y - 46 * S, x + w + 46 * S, y + h + 70 * S), 30 * S, fill=(12, 12, 14), outline=(44, 44, 50), width=3 * S)
    d.rectangle((x - 2 * S, y - 2 * S, x + w + 2 * S, y + h + 2 * S), fill=(0, 0, 0))
    f = ImageFont.truetype(FONTS + 'RussoOne-Regular.ttf', 26 * S)
    d.text((x + w // 2, y + h + 34 * S), 'GEKIDO  ADVANCE', font=f, fill=(150, 150, 160), anchor='mm')
    d.ellipse((x - 30 * S, y + h // 2 - 8 * S, x - 14 * S, y + h // 2 + 8 * S), fill=(230, 40, 40))   # power LED
    # d-pad (left wing)
    px, py, a, b = x - 250 * S, cy - 20 * S, 46 * S, 130 * S
    d.rounded_rectangle((px - b // 2, py - a // 2, px + b // 2, py + a // 2), 8 * S, fill=(16, 16, 18))
    d.rounded_rectangle((px - a // 2, py - b // 2, px + a // 2, py + b // 2), 8 * S, fill=(16, 16, 18))
    d.ellipse((px - 14 * S, py - 14 * S, px + 14 * S, py + 14 * S), fill=(30, 30, 34))
    # A / B (right wing), red like the icon
    for bx, by in ((x + w + 310 * S, cy - 70 * S), (x + w + 200 * S, cy + 10 * S)):
        r = 46 * S
        d.ellipse((bx - r, by - r + 6 * S, bx + r, by + r + 6 * S), fill=(70, 12, 14))
        d.ellipse((bx - r, by - r, bx + r, by + r), fill=(205, 32, 38))
        d.ellipse((bx - r + 12 * S, by - r + 8 * S, bx - 4 * S, by - 10 * S), fill=(232, 80, 84))
    # start / select pills under the screen
    for i in range(2):
        sx = x + w // 2 - 120 * S + i * 160 * S; sy = y + h + 112 * S
        d.rounded_rectangle((sx, sy, sx + 80 * S, sy + 22 * S), 11 * S, fill=(18, 18, 20), outline=(80, 80, 88), width=2 * S)
    # speaker holes (lower right)
    for i in range(3):
        for j in range(4):
            hx = x + w + 170 * S + j * 34 * S + i * 17 * S; hy = cy + 170 * S + i * 30 * S
            d.ellipse((hx - 7 * S, hy - 7 * S, hx + 7 * S, hy + 7 * S), fill=(12, 12, 14))
    fk = ImageFont.truetype(FONTS + 'DelaGothicOne-Regular.ttf', 44 * S)
    d.text((x - 250 * S, cy + 220 * S), '激', font=fk, fill=(205, 32, 38), anchor='mm')
    return img

def save(img, name):
    img.convert('RGB').resize((1920, 1080), Image.LANCZOS).save(f'{OUT}/{name}')
save(tv(), 'bezel_tv.png'); save(gba(), 'bezel_gba.png')
open(f'{OUT}/bezel_gba.txt', 'w').write('%d %d %d %d\n' % GBA_SCREEN)
