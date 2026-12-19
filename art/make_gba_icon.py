"""Gekido Advance icon: a generic landscape handheld (no brand marks) with the
red brush 激 on its screen. Original artwork, same style as gekido.ico."""
import numpy as np, cv2
from PIL import Image
import make_logos as L
from make_final import brush

import os
S = 1024; OUT = os.path.dirname(os.path.abspath(__file__)) + '/'
def sm(m, r=1.2): return cv2.GaussianBlur(m, (0, 0), r)

# body: wide capsule with rounded "wings"
body = np.zeros((S, S), np.uint8)
cy = 520
cv2.ellipse(body, (215, cy), (175, 235), 0, 0, 360, 255, -1, cv2.LINE_AA)
cv2.ellipse(body, (S - 215, cy), (175, 235), 0, 0, 360, 255, -1, cv2.LINE_AA)
cv2.rectangle(body, (215, cy - 215), (S - 215, cy + 215), 255, -1, cv2.LINE_AA)
img = np.zeros((S, S, 3), np.float32)
# silver body with vertical gradient
yy = np.linspace(0, 1, S)[:, None]
silver = np.dstack([np.repeat(205 - 70 * yy, S, 1)] * 3) + np.array([4, 0, -4])
img = L.comp(img, silver, body)
# dark rim
rim = cv2.subtract(body, cv2.erode(body, np.ones((15, 15), np.uint8)))
img = L.comp(img, np.full_like(img, (40, 38, 44)), sm(rim))
# screen bezel + screen
bez = np.zeros((S, S), np.uint8); cv2.rectangle(bez, (330, 330), (S - 330, 710), 255, -1)
bez = cv2.morphologyEx(bez, cv2.MORPH_OPEN, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (60, 60)))
img = L.comp(img, np.full_like(img, (22, 20, 26)), sm(bez))
scr = np.zeros((S, S), np.uint8); cv2.rectangle(scr, (372, 372), (S - 372, 668), 255, -1)
img = L.comp(img, np.full_like(img, (10, 10, 12)), scr)
k = L.text_mask('激', 'DelaGothicOne-Regular.ttf', 300, canvas=(S, S), center=(S // 2, 512))
k = cv2.warpAffine(k, cv2.getRotationMatrix2D((S / 2, 512), 3, 1.0), (S, S))
k = cv2.bitwise_and(k, scr)
img = L.comp(img, np.full_like(img, (30, 28, 190)), brush(k, 41, 0.6, streak=True))
# d-pad
dp = np.zeros((S, S), np.uint8)
cv2.rectangle(dp, (165, 490), (285, 550), 255, -1); cv2.rectangle(dp, (195, 460), (255, 580), 255, -1)
img = L.comp(img, np.full_like(img, (32, 30, 36)), sm(dp))
# A/B buttons in red
bt = np.zeros((S, S), np.uint8)
cv2.circle(bt, (S - 250, 485), 40, 255, -1, cv2.LINE_AA); cv2.circle(bt, (S - 165, 545), 40, 255, -1, cv2.LINE_AA)
img = L.comp(img, np.full_like(img, (30, 28, 190)), bt)
# white bar under the screen, like the PS1 icon
bar = np.zeros((S, S), np.uint8); cv2.rectangle(bar, (420, 738), (S - 420, 752), 255, -1)
img = L.comp(img, np.full_like(img, (238, 238, 242)), bar)

rgba = np.dstack([np.clip(img, 0, 255).astype(np.uint8), body])
rgba = cv2.resize(rgba, (512, 512), interpolation=cv2.INTER_AREA)
cv2.imwrite(OUT + 'gekido_advance_icon_512.png', rgba)
Image.fromarray(cv2.cvtColor(rgba, cv2.COLOR_BGRA2RGBA)).save(OUT + 'gekido_advance.ico',
    sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
