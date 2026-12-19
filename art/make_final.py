"""Gekido Collection: final logo (direction C, kanji 激怒) + exe icon.
Original artwork: OFL fonts (Dela Gothic One, Russo One, Teko), procedural brush."""
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont
import make_logos as L

W, H = L.W, L.H
import os
OUT = os.path.dirname(os.path.abspath(__file__)) + '/'


def brush(mask, seed, rough=1.0, streak=True):
    """Ink-brush look: ragged edges, dry-brush streaks, a few splatters."""
    h, w = mask.shape
    m = mask.astype(np.float32) / 255
    n1 = L.fbm(h, w, 6, seed)
    n2 = L.fbm(h, w, 3, seed + 1)
    soft = cv2.GaussianBlur(m, (0, 0), 3.0 * rough)
    edge = soft + (n1 - 0.5) * 0.55 * rough
    ink = np.clip((edge - 0.42) * 9, 0, 1)
    if streak:  # dry-brush streaks along a slight diagonal
        s = L.fbm(h // 8, w, 4, seed + 2)
        s = cv2.resize(s, (w, h), interpolation=cv2.INTER_CUBIC)
        M = np.float32([[1, 0.18, 0], [0, 1, 0]])
        s = cv2.warpAffine(s, M, (w, h), borderMode=cv2.BORDER_REFLECT)
        dry = np.clip((s - 0.30) * 3.2, 0, 1)
        ink *= 0.55 + 0.45 * dry
    ink *= 0.85 + 0.15 * n2
    r = np.random.default_rng(seed)
    ys, xs = np.where(mask > 128)
    for _ in range(int(40 * rough)):
        i = r.integers(len(xs))
        ang = r.uniform(0, 2 * np.pi)
        d = r.uniform(30, 140)
        x, y = int(xs[i] + np.cos(ang) * d), int(ys[i] + np.sin(ang) * d)
        if 0 <= x < w and 0 <= y < h:
            cv2.circle(ink, (x, y), int(r.uniform(1, 6)), float(r.uniform(0.6, 1)), -1, cv2.LINE_AA)
    return (np.clip(ink, 0, 1) * 255).astype(np.uint8)


def logo(transparent=False):
    k = L.text_mask('激怒', 'DelaGothicOne-Regular.ttf', 560, spacing=-24, center=(W // 2, 360))
    k = cv2.warpAffine(k, cv2.getRotationMatrix2D((W / 2, 360), 3, 1.0), (W, H))
    ink = brush(k, 21, 1.0)
    m = L.text_mask('GEKIDO', 'RussoOne-Regular.ttf', 250, spacing=10, center=(W // 2, 330))
    st = L.dilate(m, 12)
    x0, y0, x1, y1 = L.tight_bbox(m)
    fill = L.vgrad([(0, (255, 255, 255)), (0.55, (226, 229, 233)), (1, (148, 153, 163))], H, y0, y1)
    sub = L.text_mask('COLLECTION', 'Teko[wght].ttf', 108, spacing=32, center=(W // 2, 592))
    bar = np.zeros((H, W), np.uint8)
    cv2.rectangle(bar, (x0 + 6, y1 + 34), (x1 - 6, y1 + 44), 255, -1, cv2.LINE_AA)

    red = np.full((H, W, 3), (28, 26, 182), np.float32)
    if transparent:
        img = np.zeros((H, W, 3), np.float32)
        alpha = np.zeros((H, W), np.float32)
    else:
        img = np.zeros((H, W, 3), np.float32); img[:] = (10, 10, 12)
        alpha = None
    layers = []
    glow = L.glow(ink, 50, (12, 10, 120), 0.8)
    if not transparent:
        img += glow
    for rgb, msk in [(red, ink), (np.zeros_like(red) + 5, st), (fill, m),
                     (red * 1.05, bar), (np.full_like(red, (236, 236, 241)), sub)]:
        img = L.comp(img, rgb, msk)
        if transparent:
            a = msk.astype(np.float32) / 255
            alpha = alpha + a * (1 - alpha)
    if transparent:
        rgba = np.dstack([np.clip(img, 0, 255), np.clip(alpha * 255, 0, 255)]).astype(np.uint8)
        x0b, y0b, x1b, y1b = L.tight_bbox((alpha * 255).astype(np.uint8))
        pad = 24
        rgba = rgba[max(0, y0b - pad):y1b + pad, max(0, x0b - pad):x1b + pad]
        cv2.imwrite(OUT + 'gekido_collection_logo.png', rgba)
    else:
        cv2.imwrite(OUT + 'gekido_collection_logo_dark.png', np.clip(img, 0, 255).astype(np.uint8))


def icon(size=512):
    s = size
    img = np.zeros((s, s, 3), np.float32); img[:] = (12, 12, 14)
    # rounded square alpha
    a = np.zeros((s, s), np.uint8)
    r = int(s * 0.18)
    cv2.rectangle(a, (r, 0), (s - r, s), 255, -1); cv2.rectangle(a, (0, r), (s, s - r), 255, -1)
    for cx, cy in [(r, r), (s - r, r), (r, s - r), (s - r, s - r)]:
        cv2.circle(a, (cx, cy), r, 255, -1, cv2.LINE_AA)
    k = L.text_mask('激', 'DelaGothicOne-Regular.ttf', int(s * 0.78), canvas=(s, s), center=(s // 2, int(s * 0.47)))
    k = cv2.warpAffine(k, cv2.getRotationMatrix2D((s / 2, s / 2), 3, 1.0), (s, s))
    ink = brush(k, 33, 0.45, streak=True)
    red = np.full((s, s, 3), (30, 28, 190), np.float32)
    img = L.comp(img, red, ink)
    bar = np.zeros((s, s), np.uint8)
    cv2.rectangle(bar, (int(s * 0.2), int(s * 0.86)), (int(s * 0.8), int(s * 0.9)), 255, -1, cv2.LINE_AA)
    img = L.comp(img, np.full_like(img, (238, 238, 242)), bar)
    rgba = np.dstack([np.clip(img, 0, 255).astype(np.uint8), a])
    cv2.imwrite(OUT + 'gekido_icon_512.png', rgba)
    pil = Image.fromarray(cv2.cvtColor(rgba, cv2.COLOR_BGRA2RGBA))
    pil.save(OUT + 'gekido.ico', sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])


logo(False); logo(True); icon()
print('ok')
