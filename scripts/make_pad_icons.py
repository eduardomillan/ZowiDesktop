#!/usr/bin/env python3
"""Draws the gamepad buttons pad_jump_button.png and pad_ascending_turn_button.png.

They are built from pieces of the existing pad_*.png icons, so they keep the same
look: the button background comes from pad_updown_button.png, the upright robot is
the right half of pad_flapping_button.png mirrored, and the tiptoe robot is the one
of pad_updown_button.png without its vibration marks. Motion marks are drawn in
white at 50% (peach over the orange), like the other icons.

Usage:  python3 scripts/make_pad_icons.py [SRC_DIR [OUT_DIR]]
        (both default to images/android; needs Pillow and NumPy)
"""
import sys, os, numpy as np
from PIL import Image, ImageDraw
from collections import deque
_default = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "images", "android")
src = sys.argv[1] if len(sys.argv) > 1 else _default
out = sys.argv[2] if len(sys.argv) > 2 else src
ORANGE = np.array([255, 80, 0]); WHITE = np.array([254, 254, 254])
ACCENT_A = 0.5   # motion marks: white at ~50% over the button colour (255,167,128)

def load(n): return np.array(Image.open(f"{src}/{n}").convert("RGBA")).astype(float)

def components(mask):
    lab = np.zeros(mask.shape, int); k = 0
    for y, x in zip(*np.nonzero(mask)):
        if lab[y, x]: continue
        k += 1; q = deque([(y, x)]); lab[y, x] = k
        while q:
            cy, cx = q.popleft()
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    ny, nx = cy + dy, cx + dx
                    if 0 <= ny < mask.shape[0] and 0 <= nx < mask.shape[1] and mask[ny, nx] and not lab[ny, nx]:
                        lab[ny, nx] = k; q.append((ny, nx))
    return lab, k

def base():
    """Clean orange button: the updown button with its face area wiped."""
    a = load("pad_updown_button.png")
    a[50:300, 60:292, :3] = ORANGE
    return a

# Upright, symmetric robot: right half of the flapping robot mirrored (pixel axis 177.5).
fl = load("pad_flapping_button.png")
fa = np.clip(fl[:, :, 1] / 254.0, 0, 1)
fa[:, :178] = 0; fa[290:] = 0; fa[:80] = 0; fa[185:260, 178:190] = 0
upright = fa.copy()
upright[:, 4:178] = fa[:, 355 - np.arange(4, 178)]

# Tiptoe robot: the updown robot without its vibration marks.
ud = load("pad_updown_button.png")
ua = np.clip((ud[:, :, 1] - 80) / 174.0, 0, 1); ua[290:] = 0; ua[:80] = 0
lab, k = components(ua > 0.05)
sizes = [(lab == i).sum() for i in range(1, k + 1)]
keep = np.zeros_like(ua, bool)
for i, s in enumerate(sizes, 1):
    if s > 300: keep |= lab == i
tiptoe = np.where(keep, ua, 0)

def shift(alpha, dx, dy):
    return np.roll(np.roll(alpha, dy, 0), dx, 1)

def layer(draw_fn, ss=4):
    """Antialiased alpha layer drawn at ss x and downsampled."""
    im = Image.new("L", (352 * ss, 384 * ss), 0)
    draw_fn(ImageDraw.Draw(im), ss)
    return np.array(im.resize((352, 384), Image.LANCZOS)).astype(float) / 255.0

def over(a, alpha, color=WHITE, opacity=1.0):
    al = (alpha * opacity)[:, :, None]
    a[:, :, :3] = a[:, :, :3] * (1 - al) + color * al

def save(a, name):
    Image.fromarray(np.clip(a, 0, 255).round().astype(np.uint8), "RGBA").save(f"{out}/{name}", optimize=True)

def rline(d, s, pts, w):
    P = [(x * s, y * s) for x, y in pts]
    d.line(P, fill=255, width=int(w * s), joint="curve")
    r = w * s / 2
    for x, y in (P[0], P[-1]):
        d.ellipse((x - r, y - r, x + r, y + r), fill=255)

# ---------- Jump: robot up in the air, speed lines below, ground shadow ----------
a = base()
robot = shift(upright, -2, -14)
def jump_marks(d, s):
    for x in (152, 176, 200):                 # speed lines under the feet
        rline(d, s, [(x, 254), (x, 266)], 6)
    d.rounded_rectangle((132 * s, 280 * s, 220 * s, 288 * s), radius=4 * s, fill=255)  # shadow on the floor
over(a, layer(jump_marks), opacity=ACCENT_A)
over(a, robot)
save(a, "pad_jump_button.png")

# ---------- Ascending turn: robot on tiptoe with a turn arrow around its feet ----------
import math
a = base()
robot = shift(tiptoe, 2, -8)
cx, cy, rx, ry = 176, 252, 92, 22
def ell(t): return (cx + rx * math.cos(t), cy + ry * math.sin(t))
def arc(d, s, t0, t1, w=6):
    n = 60
    rline(d, s, [ell(t0 + (t1 - t0) * i / n) for i in range(n + 1)], w)
def back(d, s):   arc(d, s, math.radians(200), math.radians(340))
def front(d, s):
    arc(d, s, math.radians(10), math.radians(160))
    # arrowhead at the left end, pointing up along the ellipse (turning direction)
    t = math.radians(160); x, y = ell(t)
    tx, ty = -rx * math.sin(t), ry * math.cos(t)          # tangent (direction of increasing t)
    L = math.hypot(tx, ty); tx, ty = tx / L, ty / L
    nx, ny = -ty, tx
    tip = (x + tx * 16, y + ty * 16)
    p1 = (x + nx * 10 - tx * 2, y + ny * 10 - ty * 2); p2 = (x - nx * 10 - tx * 2, y - ny * 10 - ty * 2)
    d.polygon([(p[0] * s, p[1] * s) for p in (tip, p1, p2)], fill=255)
over(a, layer(back), opacity=ACCENT_A)
over(a, robot)
over(a, layer(front), opacity=ACCENT_A)
save(a, "pad_ascending_turn_button.png")
