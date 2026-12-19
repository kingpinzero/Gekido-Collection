"""Three original logo directions for Gekido Collection (no traced artwork).
Fonts: OFL (Google Fonts). Effects: masks + OpenCV compositing, uint8."""
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont

import os
F = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fonts') + '/'
W, H = 1600, 760
rng = np.random.default_rng(7)


def text_mask(text, font, size, spacing=0, shear=0.0, canvas=(W, H), center=None):
    f = ImageFont.truetype(F + font, size)
    # measure
    widths = [f.getbbox(c)[2] - f.getbbox(c)[0] for c in text]
    total = sum(f.getlength(c) for c in text) + spacing * (len(text) - 1)
    img = Image.new('L', canvas, 0)
    d = ImageDraw.Draw(img)
    asc, desc = f.getmetrics()
    cx, cy = center if center else (canvas[0] // 2, canvas[1] // 2)
    x = cx - total / 2
    y = cy - (asc + desc) / 2
    for c in text:
        d.text((x, y), c, font=f, fill=255)
        x += f.getlength(c) + spacing
    m = np.array(img)
    if shear:
        M = np.float32([[1, -shear, shear * cy], [0, 1, 0]])
        m = cv2.warpAffine(m, M, canvas, flags=cv2.INTER_LINEAR)
    return m


def tight_bbox(m):
    ys, xs = np.where(m > 0)
    return xs.min(), ys.min(), xs.max(), ys.max()


def vgrad(stops, h, y0, y1):
    """stops: list of (t, (b,g,r)); returns HxWx3 column gradient between y0..y1."""
    col = np.zeros((h, 3), np.float32)
    ys = np.clip((np.arange(h) - y0) / max(1, (y1 - y0)), 0, 1)
    ts = [s[0] for s in stops]
    for ch in range(3):
        col[:, ch] = np.interp(ys, ts, [s[1][ch] for s in stops])
    return np.repeat(col[:, None, :], W, axis=1)


def dilate(m, r):
    k = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (2 * r + 1, 2 * r + 1))
    return cv2.dilate(m, k)


def glow(m, radius, color, strength=1.0):
    small = cv2.resize(m, (W // 4, H // 4), interpolation=cv2.INTER_AREA)
    small = cv2.GaussianBlur(small, (0, 0), radius / 4)
    g = cv2.resize(small, (W, H), interpolation=cv2.INTER_LINEAR).astype(np.float32) / 255 * strength
    return g[..., None] * np.array(color, np.float32)[None, None, :]


def comp(base, layer_rgb, mask):
    a = (mask.astype(np.float32) / 255)[..., None]
    return base * (1 - a) + layer_rgb * a


def fbm(h, w, octaves=5, seed=1):
    r = np.random.default_rng(seed)
    out = np.zeros((h, w), np.float32)
    amp, tot = 1.0, 0.0
    for o in range(octaves):
        gh, gw = max(2, h // (64 >> o)), max(2, w // (64 >> o))
        n = r.random((gh, gw)).astype(np.float32)
        out += amp * cv2.resize(n, (w, h), interpolation=cv2.INTER_CUBIC)
        tot += amp
        amp *= 0.5
    return out / tot


def flames(height_frac=0.55, seed=3, tint=1.0):
    """Procedural fire rising from the bottom, BGR float."""
    h4, w4 = H // 2, W // 2
    n = fbm(h4 * 2, w4, 6, seed)[:h4]
    n = cv2.resize(n, (w4, h4))
    y = np.linspace(0, 1, h4)[:, None]  # 1 at bottom
    stretch = fbm(h4, w4, 4, seed + 9)
    heat = (n * 0.9 + stretch * 0.4) + (y - (1 - height_frac)) * 1.6 - 0.9
    heat = np.clip(heat, 0, 1)
    heat = cv2.GaussianBlur(heat, (0, 0), 2)
    heat = cv2.resize(heat, (W, H))
    b = np.clip(heat * 3 - 2, 0, 1) * 120
    g = np.clip(heat * 2.2 - 0.6, 0, 1) * 200
    r = np.clip(heat * 1.8, 0, 1) * 255
    return np.dstack([b, g, r]).astype(np.float32) * tint


def embers(img, n, seed=5):
    r = np.random.default_rng(seed)
    for _ in range(n):
        x, y = int(r.uniform(0, W)), int(r.uniform(H * 0.25, H))
        rad = r.uniform(1, 3.2)
        c = (40, 150 + r.uniform(0, 90), 255)
        cv2.circle(img, (x, y), int(rad), c, -1, lineType=cv2.LINE_AA)
    return img


def save(img, name):
    cv2.imwrite(os.path.dirname(os.path.abspath(__file__)) + '/' + name, np.clip(img, 0, 255).astype(np.uint8))


# ---------------- A: steel & fire ----------------
def logo_a():
    bg = np.zeros((H, W, 3), np.float32)
    bg[:] = (14, 10, 12)
    bg += flames(0.55, 3, 0.9)
    vign = cv2.GaussianBlur(np.zeros((H, W), np.float32), (1, 1), 0)
    m = text_mask('GEKIDO', 'Kanit-BlackItalic.ttf', 330, spacing=6, center=(W // 2, 300))
    # claw slash: three diagonal cuts through the word
    cut = np.zeros_like(m)
    for k in range(3):
        x0 = 980 + k * 34
        cv2.line(cut, (x0, 110), (x0 - 240, 480), 255, 13, lineType=cv2.LINE_AA)
    letters = cv2.subtract(m, cut)
    x0, y0, x1, y1 = tight_bbox(m)
    fill = vgrad([(0, (120, 255, 255)), (0.35, (40, 200, 255)), (0.62, (20, 90, 235)), (1, (20, 20, 140))], H, y0, y1)
    stroke1 = cv2.subtract(dilate(m, 7), cut)
    stroke2 = dilate(m, 15)
    img = bg + glow(stroke2, 40, (30, 110, 255), 1.6)
    img = comp(img, np.full_like(img, (8, 4, 6)), stroke2)
    img = comp(img, np.full_like(img, (30, 20, 150)), stroke1)
    img = comp(img, fill, letters)
    # top highlight band
    hl = np.zeros((H, W), np.uint8)
    hl[y0:y0 + int((y1 - y0) * 0.22)] = 255
    hl = cv2.bitwise_and(hl, letters)
    hl = cv2.GaussianBlur(hl, (0, 0), 2)
    img = comp(img, np.full_like(img, (230, 255, 255)), (hl * 0.55).astype(np.uint8))
    # subtitle
    s = text_mask('COLLECTION', 'Teko[wght].ttf', 120, spacing=26, center=(W // 2, 560))
    img = comp(img, np.full_like(img, (5, 5, 5)), dilate(s, 6))
    img = comp(img, np.full_like(img, (240, 245, 250)), s)
    cv2.line(img, (300, 625), (1300, 625), (30, 60, 230), 4, lineType=cv2.LINE_AA)
    img = embers(img, 120)
    save(img, 'logo_A_acciaio_fuoco.png')


# ---------------- B: night neon ----------------
def logo_b():
    bg = np.zeros((H, W, 3), np.float32)
    bg[:] = vgrad([(0, (40, 12, 18)), (1, (12, 6, 8))], H, 0, H)
    # rain streaks
    r = np.random.default_rng(11)
    rain = np.zeros((H, W), np.uint8)
    for _ in range(260):
        x, y = int(r.uniform(0, W)), int(r.uniform(-50, H))
        cv2.line(rain, (x, y), (x - 6, y + int(r.uniform(18, 40))), int(r.uniform(30, 90)), 1, cv2.LINE_AA)
    bg += rain[..., None] * np.array([1.0, 0.8, 0.7])[None, None, :] * 0.6
    m = text_mask('GEKIDO', 'BlackOpsOne-Regular.ttf', 300, spacing=14, shear=0.12, center=(W // 2, 270))
    outline = cv2.subtract(dilate(m, 6), cv2.erode(m, np.ones((7, 7), np.uint8)))
    img = bg + glow(outline, 60, (255, 60, 255), 1.4) + glow(outline, 16, (255, 120, 255), 1.0)
    img = comp(img, np.full_like(img, (40, 10, 50)), m)
    img = comp(img, np.full_like(img, (255, 200, 255)), outline)
    # reflection on wet asphalt
    s = text_mask('COLLECTION', 'BebasNeue-Regular.ttf', 100, spacing=30, center=(W // 2, 500))
    so = cv2.subtract(dilate(s, 3), s)
    img = img + glow(s, 30, (255, 230, 80), 1.2)
    img = comp(img, np.full_like(img, (255, 245, 170)), s)
    y = 590
    src = img[590 - (H - y) - 20:590 - 20].copy()
    refl = cv2.flip(src, 0)
    refl = cv2.GaussianBlur(refl, (0, 0), 3)
    fade = np.linspace(0.35, 0, refl.shape[0])[:, None, None]
    img[y:] = img[y:] * (1 - fade) + refl * fade
    cv2.line(img, (0, y), (W, y), (90, 40, 90), 1, cv2.LINE_AA)
    save(img, 'logo_B_neon_notturno.png')


# ---------------- C: kanji rage ----------------
def logo_c():
    bg = np.zeros((H, W, 3), np.float32)
    bg[:] = (10, 10, 12)
    k = text_mask('激怒', 'DelaGothicOne-Regular.ttf', 560, spacing=-20, center=(W // 2, 360))
    # rough brush edge: erode with noise
    noise = (fbm(H, W, 5, 21) * 255).astype(np.uint8)
    k = np.where(noise > 70, k, (k * 0.25)).astype(np.uint8)
    k = cv2.GaussianBlur(k, (0, 0), 1.2)
    img = comp(bg, np.full_like(bg, (24, 24, 175)), (k * 0.85).astype(np.uint8))
    img += glow(k, 50, (10, 10, 120), 0.9)
    m = text_mask('GEKIDO', 'RussoOne-Regular.ttf', 250, spacing=10, center=(W // 2, 330))
    img = comp(img, np.full_like(img, (5, 5, 5)), dilate(m, 12))
    x0, y0, x1, y1 = tight_bbox(m)
    fill = vgrad([(0, (255, 255, 255)), (0.55, (225, 228, 232)), (1, (150, 155, 165))], H, y0, y1)
    img = comp(img, fill, m)
    cv2.rectangle(img, (x0, y1 + 30), (x1, y1 + 40), (30, 30, 210), -1, lineType=cv2.LINE_AA)
    s = text_mask('COLLECTION', 'Teko[wght].ttf', 110, spacing=30, center=(W // 2, 590))
    img = comp(img, np.full_like(img, (235, 235, 240)), s)
    save(img, 'logo_C_kanji.png')


logo_a(); logo_b(); logo_c()
print('ok')
