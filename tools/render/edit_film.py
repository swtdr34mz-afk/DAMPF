#!/usr/bin/env python3
"""The YouTube demo of DAMPF, cut from what tools/render/film.cpp filmed (the panel at 1.5x, every frame, its sound).

  edit_film.py FILMDIR OUT.mp4 [section ...]      (or: edit_film.py FILMDIR --stills frame ...)

One minute, 32 bars at 128 BPM, 1920x1080 at 30 fps, as the DRUMFRUIT INSECT film: no zooming - fixed framings of
the real panel, hard cuts on the beat with a short RGB/slice glitch, split screens, a spotlight, the frame kicked by
every kick, big kinetic type wiped in and glitched out, a thin HUD. The classic first (cyan), then the monster woken
(green); the BOLT on the drop crackles the picture (ice blue). The end: a quiet card - no explosion.
"""
import csv, math, os, subprocess, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

W, H, FPS, BPM = 1920, 1080, 30, 128.0
FPB = FPS * 60.0 / BPM
SRC = 1.5                         # the panel's pixels a unit in the filmed frames
PW, PH = 2080, 1160               # the panel, in units
CYAN = (0, 229, 255)
GREEN = (77, 255, 116)
ICE = (190, 224, 255)
FONT_BIG = "/usr/share/fonts/truetype/google-fonts/ofl/anton/Anton-Regular.ttf"
FONT_SUB = "/usr/share/fonts/opentype/inter/InterDisplay-SemiBold.otf"
FONT_MONO = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"

FILM = sys.argv[1]
OUT = sys.argv[2]
STILLS = OUT == "--stills"
ONLY = set(int(s) for s in sys.argv[3:]) if not STILLS else set()
STILL_FRAMES = [int(s) for s in sys.argv[3:]] if STILLS else []

# ------------------------------------------------------------------------------------------------ framings
T = {   # tight (16:9, in panel units)
    "vco": (92, 52, 640, 360), "mixer": (330, 52, 640, 360), "filter": (600, 52, 640, 360), "vca": (720, 52, 640, 360),
    "clock": (80, 520, 560, 315), "steps": (330, 540, 640, 360), "steps_r": (580, 540, 640, 360),
    "stepsel": (330, 760, 640, 360), "patch": (1220, 40, 640, 360), "patch_lo": (1220, 420, 640, 360),
    "frank": (1560, 20, 450, 253), "display": (1600, 190, 400, 225), "layers": (1590, 290, 420, 236),
    "voice": (1590, 455, 420, 236), "body": (1590, 560, 420, 236), "env": (1590, 665, 420, 236),
    "step": (1590, 770, 420, 236), "perform": (1240, 770, 600, 338), "seam": (1080, 120, 360, 203),
}
M = {   # medium: 960 x 540 units
    "left": (80, 30, 960, 540), "right": (1120, 30, 960, 540), "bottom": (280, 560, 960, 540), "monster": (1120, 560, 960, 540),
}
def pane(cx, y=60, w=200, h=360):  # a column for a split screen (portrait)
    return (min(max(cx - w / 2, 0), PW - w), y, w, h)

def C(r, **k): return dict(kind="crop", rect=r, **k)
def S(*rs, **k): return dict(kind="split", rects=rs, **k)
def F(**k): return dict(kind="full", **k)
SHOTS = []
def add(b0, b1, shot): SHOTS.append((b0, b1, shot))

# bars 0-1: the cold open - a strobe of close framings on the kicks, then the title
for i, name in enumerate(["vco", "steps", "patch", "frank", "filter", "clock"]):
    add(i, i + 1, dict(kind="strobe", rect=T[name]))
add(6, 8, dict(kind="title"))
# bars 2-7: the classic
add(8, 10, F(text="THE CLASSIC", sub="two VCOs · ladder filter · 8 steps", tag="FRANKENSTEIN: ASLEEP"))
add(10, 12, C(T["vco"], spot=385, spotw=70))
add(12, 14, C(T["filter"], text="LADDER FILTER", sub="cutoff · resonance · LP / HP", spot=752, spotw=130))
add(14, 15, S(pane(395), pane(752), pane(412, 560), pane(622, 560)))
add(15, 16, C(T["clock"]))
add(16, 17, C(T["display"]))
add(17, 19, C(T["steps"], text="8 STEPS", sub="pitch + velocity per step", tag="ACID KOLBEN"))
add(19, 20, C(T["filter"]))
add(20, 22, C(T["steps_r"]))
add(22, 23, S(pane(752), pane(1047), pane(570, 560)))
add(23, 24, C(T["filter"], glitch=3))
add(24, 26, C(T["vco"], text="HARD SYNC · 1-2 FM", sub="the VCOs fight", tag="MOTORBLOCK"))
add(26, 27, C(T["mixer"]))
add(27, 28, C(T["vco"], glitch=3))
add(28, 30, C(T["patch"], text="PATCHBAY", sub="real cables · drag & drop", tag="VCO EG > VCF CUTOFF"))
add(30, 31, C(T["patch_lo"]))
add(31, 32, C(T["frank"], accent=GREEN))
# bar 8: it wakes
add(32, 34, C(T["frank"], text="FRANKENSTEIN MODE", sub="press the green button", accent=GREEN, tag="IT'S ALIVE", flash=1.0, glitch=4))
add(34, 35, F(flash=0.7, shake=2.5, accent=GREEN))
add(35, 36, C(T["seam"], accent=GREEN, glitch=3))
# bars 9-10: four layers
add(36, 38, C(T["layers"], text="4 LAYERS", sub="4 voices · 4 sequencers · 4 outs", accent=GREEN, tag="POLYMETER"))
add(38, 39, C(M["right"], accent=GREEN))
add(39, 40, S(pane(412, 560), pane(622, 560), pane(832, 560), pane(1042, 560), accent=GREEN))
add(40, 42, F(accent=GREEN))
add(42, 43, C(T["display"], accent=GREEN))
add(43, 44, C(T["layers"], accent=GREEN, glitch=3))
# bar 11: chance and ratchets
add(44, 46, C(T["step"], text="CHANCE · RATCHETS", sub="per step · up to 32 steps", accent=GREEN, tag="STEP"))
add(46, 48, C(T["stepsel"], accent=GREEN))
# bars 12-13: locks
add(48, 50, C(T["filter"], text="PARAMETER LOCKS", sub="any knob · its own value per step", accent=GREEN, tag="LOCK"))
add(50, 51, C(T["stepsel"], accent=GREEN))
add(51, 52, C(T["step"], accent=GREEN))
add(52, 54, S(pane(645), pane(752), pane(860), accent=GREEN))
add(54, 55, C(T["display"], accent=GREEN))
add(55, 56, C(T["filter"], accent=GREEN, glitch=3))
# bars 14-15: the body
add(56, 58, C(T["body"], text="BODY", sub="membrane · plate · bell · tube", accent=GREEN, tag="RESONATOR"))
add(58, 59, C(T["layers"], accent=GREEN))
add(59, 60, C(T["body"], accent=GREEN))
add(60, 62, C(M["monster"], accent=GREEN))
add(62, 64, C(T["body"], accent=GREEN, glitch=3))
# bars 16-17: fold, TZFM, filter morph
add(64, 66, C(T["voice"], text="FOLD · TZFM", sub="the wave folded · through-zero FM", accent=GREEN, tag="VOICE +"))
add(66, 67, C(T["vco"], accent=GREEN))
add(67, 68, C(T["voice"], accent=GREEN))
add(68, 70, C(T["voice"], text="LP · BP · HP", sub="the filter morphing · drive", accent=GREEN))
add(70, 71, S(pane(1680, 460), pane(1850, 460), pane(752), accent=GREEN))
add(71, 72, C(T["filter"], accent=GREEN, glitch=3))
# bars 18-19: MORPH
add(72, 74, C(T["perform"], text="MORPH", sub="from A to B · the whole pattern", accent=GREEN, tag="PERFORM"))
add(74, 75, C(T["steps"], accent=GREEN))
add(75, 76, C(T["perform"], accent=GREEN))
add(76, 78, S(pane(412, 560), pane(1390, 790, 260), pane(832, 560), accent=GREEN))
add(78, 80, C(T["perform"], accent=GREEN, glitch=3))
# bars 20-21: MUTATE
add(80, 82, C(T["perform"], text="MUTATE", sub="the pitches wander by themselves", accent=GREEN, tag="LAYER IV"))
add(82, 84, C(T["steps_r"], accent=GREEN))
add(84, 85, C(T["display"], accent=GREEN))
add(85, 86, C(T["layers"], accent=GREEN))
add(86, 88, C(T["perform"], accent=GREEN, glitch=3))
# bars 22-23: AGE - the breakdown
add(88, 91, C(T["perform"], text="AGE", sub="from clean to attic find", accent=GREEN, tag="BREAKDOWN", top=True))
add(91, 93, C(T["vco"], accent=GREEN))
add(93, 94, C(T["env"], accent=GREEN))
add(94, 95, C(T["filter"], accent=GREEN))
add(95, 96, C(T["frank"], accent=ICE, glitch=4))
# bars 24-27: the drop - the BOLT
drop = [F(flash=1.0, shake=2.5, accent=ICE, tag="BOLT"), C(T["frank"], text="THE BOLT", sub="hold it · let go", accent=ICE),
        S(pane(412, 560), pane(752), pane(1478), accent=ICE), C(M["right"], accent=ICE),
        C(T["steps"], accent=ICE), C(T["seam"], accent=ICE), S(pane(1318), pane(1478), pane(1715, 40, 220), accent=ICE), C(T["vco"], accent=ICE),
        C(T["patch"], accent=ICE), C(T["layers"], accent=ICE), C(M["left"], accent=ICE), C(T["frank"], accent=ICE),
        F(accent=ICE), C(T["filter"], accent=ICE), C(T["display"], accent=ICE), F(flash=0.6, accent=ICE)]
for j, sh in enumerate(drop):
    sh.setdefault("glitch", 2)
    b0 = 96 + j
    if j == 1:
        add(b0, b0 + 1, sh)
    else:
        add(b0, b0 + 1, sh)
# bars 28-29: living cables
add(112, 114, C(T["patch"], text="LIVING CABLES", sub="amount · slew · sample & hold · comparator", accent=GREEN, tag="EG 3 > VCF CUTOFF"))
add(114, 115, C(T["patch_lo"], accent=GREEN))
add(115, 116, S(pane(1318), pane(1398), pane(1478), pane(1558), accent=GREEN))
add(116, 118, F(accent=GREEN))
add(118, 119, C(T["vco"], accent=GREEN))
add(119, 120, C(T["frank"], accent=GREEN, glitch=3))
# bar 30: it sleeps; bars 30-31: the end card (quiet)
add(120, 122, C(T["frank"], text="SLEEP TIGHT", sub="the monster sleeps · the classic stays", accent=GREEN))
add(122, 128, dict(kind="end"))
SHOTS.sort(key=lambda s: s[0])

# ------------------------------------------------------------------------------------------------ helpers
def font(path, size):
    return ImageFont.truetype(path, size)

meters = []
with open(os.path.join(FILM, "meters.csv")) as f:
    for row in csv.DictReader(f):
        if all(v not in (None, "") for v in row.values()):
            meters.append(row)
NF = len(meters)
kick = np.array([float(r["KICK"]) for r in meters])
bolt = np.array([float(r["BOLT"]) for r in meters])
onset = np.zeros(NF)
for i in range(1, NF):
    if kick[i] > 0.05 and kick[i] > kick[i - 1] * 1.25 + 0.01:
        onset[i] = min(1.0, kick[i] * 2.0)
# the kick's push, decaying over a few frames
push = np.zeros(NF)
for i in range(NF):
    for k in range(5):
        if i - k >= 0 and onset[i - k] > 0:
            push[i] = max(push[i], onset[i - k] * (1 - k / 5) ** 1.6)

_src_cache = {}
def source(f):
    f = min(max(f, 0), NF - 1)
    if f not in _src_cache:
        if len(_src_cache) > 4:
            _src_cache.clear()
        _src_cache[f] = Image.open(os.path.join(FILM, "f%05d.jpg" % f)).convert("RGB")
    return _src_cache[f]

def crop(src, rect, size):
    x, y, w, h = rect
    x = min(max(x, 0), PW - w)
    y = min(max(y, 0), PH - h)
    im = src.resize(size, Image.LANCZOS, box=(x * SRC, y * SRC, (x + w) * SRC, (y + h) * SRC))
    if size[0] / (w * SRC) > 1.05:
        im = im.filter(ImageFilter.UnsharpMask(radius=1.6, percent=70, threshold=2))
    return im

def full(src):
    """the whole panel, its height filling the frame, on a dark, blurred copy of itself"""
    small = src.resize((240, 176), Image.BILINEAR).filter(ImageFilter.GaussianBlur(6))
    bg = small.resize((W, int(W * 176 / 240)), Image.BILINEAR).crop((0, 0, W, H))
    bg = Image.fromarray((np.asarray(bg).astype(np.float32) * 0.22).astype(np.uint8))
    ph = H - 40
    pw = int(ph * PW / PH)
    pan = src.resize((pw, ph), Image.LANCZOS)
    bg.paste(pan, ((W - pw) // 2, 20))
    return bg

def split(src, rects, accent):
    n = len(rects)
    gap = 6
    pw = (W - gap * (n - 1)) // n
    out = Image.new("RGB", (W, H), (0, 0, 0))
    for i, r in enumerate(rects):
        x, y, w, h = r
        # the pane's own shape: keep its framing's height, fit its width
        want_w = h * pw / H
        r2 = (x + (w - want_w) / 2, y, want_w, h)
        out.paste(crop(src, r2, (pw, H)), (i * (pw + gap), 0))
    d = ImageDraw.Draw(out)
    for i in range(1, n):
        x = i * (pw + gap) - gap // 2 - 1
        d.rectangle((x - 1, 0, x + 1, H), fill=accent)
    return out

_vign = None
_grain = None
def finish(a, f):
    """vignette and a little film grain"""
    global _vign, _grain
    if _vign is None:
        yy, xx = np.mgrid[-1:1:H * 1j, -1:1:W * 1j]
        _vign = (1 - 0.30 * np.clip((xx ** 2 * 0.6 + yy ** 2) - 0.3, 0, 1))[..., None].astype(np.float32)
        rng = np.random.default_rng(7)
        _grain = [rng.normal(0, 4.0, (H // 2, W // 2)).astype(np.float32) for _ in range(6)]
    g = np.repeat(np.repeat(_grain[f % 6], 2, 0), 2, 1)[..., None]
    return a * _vign + g

def glitch(a, f, strength):
    """an RGB split and slices of the frame thrown sideways"""
    rng = np.random.default_rng(f * 31 + 5)
    s = int(14 * strength)
    out = a.copy()
    out[..., 0] = np.roll(a[..., 0], s, axis=1)
    out[..., 2] = np.roll(a[..., 2], -s, axis=1)
    for _ in range(int(3 + 5 * strength)):
        y0 = rng.integers(0, H - 20)
        hh = rng.integers(6, 60)
        out[y0:y0 + hh] = np.roll(out[y0:y0 + hh], int(rng.integers(-90, 90) * strength), axis=1)
    return out

def shake(a, amt, f):
    if amt <= 0.05:
        return a
    rng = np.random.default_rng(f)
    dx, dy = int(rng.integers(-1, 2) * amt * 4), int(amt * 5 + rng.integers(-1, 2) * amt * 2)
    return np.roll(np.roll(a, dy, axis=0), dx, axis=1)

_text_cache = {}
def text_layer(text, sub, accent, tag, top=False):
    key = (text, sub, accent, tag, top)
    if key in _text_cache:
        return _text_cache[key]
    lay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    x0, y0 = (110, 130) if top else (110, 700)
    if text:
        size = 170 if len(text) < 12 else 130
        fb = font(FONT_BIG, size)
        tb = d.textbbox((0, 0), text, font=fb)
        # a dark band under it (legible on anything)
        band = Image.new("L", (W, H), 0)
        bd = ImageDraw.Draw(band)
        bd.rectangle((0, 0, W, y0 + 330) if top else (0, y0 - 40, W, H), fill=150)
        band = band.filter(ImageFilter.GaussianBlur(70))
        dark = Image.new("RGBA", (W, H), (0, 0, 0, 255))
        lay = Image.composite(dark, lay, band)
        d = ImageDraw.Draw(lay)
        d.rectangle((x0 - 40, y0 + 18, x0 - 28, y0 + (tb[3] - tb[1]) + 22), fill=accent + (255,))
        d.text((x0, y0 - tb[1] + 10), text, font=fb, fill=(255, 255, 255, 255))
        if sub:
            fs = font(FONT_SUB, 40)
            d.text((x0 + 4, y0 + (tb[3] - tb[1]) + 40), sub.upper(), font=fs, fill=accent + (255,))
    if tag:
        fm = font(FONT_MONO, 26)
        d.rectangle((60, 54, 72, 90), fill=accent + (255,))
        d.text((88, 56), tag, font=fm, fill=(235, 245, 250, 230))
    _text_cache[key] = lay
    return lay

def wipe(layer, t_in, t_out):
    """the text wiped in from the left (6 frames), glitched out (the last 3)"""
    a = np.asarray(layer).astype(np.float32)
    if t_in < 6:
        k = (t_in + 1) / 6.0
        k = 1 - (1 - k) ** 3
        cut = int(W * k)
        a = a.copy()
        a[:, cut:, 3] = 0
        a = np.roll(a, int((1 - k) * -60), axis=1)
    if t_out < 3:
        rng = np.random.default_rng(t_out + 99)
        a = a.copy()
        for _ in range(8):
            y0 = rng.integers(0, H - 30)
            a[y0:y0 + 30] = np.roll(a[y0:y0 + 30], int(rng.integers(-120, 120)), axis=1)
        a[..., 3] *= t_out / 3.0
    return a

def over(base, a):
    al = a[..., 3:4] / 255.0
    return base * (1 - al) + a[..., :3] * al

# the title and the end card
def title_card(src, f, t):
    bg = np.asarray(full(src)).astype(np.float32) * 0.32
    lay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    fb = font(FONT_BIG, 400)
    tb = d.textbbox((0, 0), "DAMPF", font=fb)
    d.text(((W - (tb[2] - tb[0])) // 2, 230 - tb[1]), "DAMPF", font=fb, fill=(255, 255, 255, 255))
    fs = font(FONT_MONO, 30)
    sub = "PERCUSSION SYNTHESIZER  //  FRANKENSTEIN MODE  //  VST3 · AU · LV2"
    tb = d.textbbox((0, 0), sub, font=fs)
    d.text(((W - tb[2]) // 2, 800), sub, font=fs, fill=GREEN + (255,))
    a = np.asarray(lay).astype(np.float32)
    s = int(max(0, 6 - t) * 9 + push[f] * 10)
    out = over(bg, a)
    if s > 0:
        out[..., 0] = np.roll(out[..., 0], s, axis=1)
        out[..., 2] = np.roll(out[..., 2], -s, axis=1)
    return out

def end_card(src, f, t):
    """quiet: the panel darkens, the name and the links come up - no explosion"""
    bg = np.asarray(full(src)).astype(np.float32)
    k = min(1.0, t / 14.0)
    bg *= 1.0 - 0.72 * k
    lay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(lay)
    fb = font(FONT_BIG, 230)
    tb = d.textbbox((0, 0), "DAMPF", font=fb)
    d.text(((W - (tb[2] - tb[0])) // 2, 210 - tb[1]), "DAMPF", font=fb, fill=(255, 255, 255, 255))
    fs = font(FONT_SUB, 46)
    for i, (line, col_) in enumerate((("FREE  ·  VST3 · AU · LV2 · STANDALONE", GREEN), ("WINDOWS  ·  MAC  ·  LINUX", (235, 235, 235)))):
        tb = d.textbbox((0, 0), line, font=fs)
        d.text(((W - tb[2]) // 2, 520 + i * 70), line, font=fs, fill=col_ + (255,))
    fm = font(FONT_MONO, 34)
    line = "swtdr34mz-afk.github.io   ·   link in the description"
    tb = d.textbbox((0, 0), line, font=fm)
    d.text(((W - tb[2]) // 2, 770), line, font=fm, fill=(200, 240, 210, 255))
    a = np.asarray(lay).astype(np.float32)
    a[..., 3] *= min(1.0, t / 10.0)
    return over(bg, a)

# ------------------------------------------------------------------------------------------------ a frame
def frame(f):
    beat = f / FPB
    shot, b0, b1 = None, 0, 0
    for s0, s1, sh in SHOTS:
        if s0 <= beat < s1:
            shot, b0, b1 = sh, s0, s1
    if shot is None:
        shot, b0, b1 = SHOTS[-1][2], SHOTS[-1][0], SHOTS[-1][1]
    f0, f1 = int(round(b0 * FPB)), int(round(b1 * FPB))
    t_in, t_out = f - f0, f1 - 1 - f
    src = source(f)
    kind = shot["kind"]
    accent = shot.get("accent", CYAN)
    if kind == "title":
        a = title_card(src, f, t_in)
        return finish(a, f)
    if kind == "end":
        a = end_card(src, f, t_in)
        return finish(a, f)
    if kind == "strobe":
        # a close framing lit for a few frames on the kick, black between
        a = np.asarray(crop(src, shot["rect"], (W, H))).astype(np.float32)
        k = 1.0 if t_in < 5 else max(0.0, 1.0 - (t_in - 5) / 3.0)
        a *= k
        if t_in < 2:
            a = a + (255 - a) * (0.55 if t_in == 0 else 0.2)
        a = glitch(a, f, 0.8) if t_in < 2 else a
        return finish(shake(a, push[f] * 1.5, f), f)
    if kind == "crop":
        im = crop(src, shot["rect"], (W, H))
    elif kind == "split":
        im = split(src, shot["rects"], accent)
    else:
        im = full(src)
    a = np.asarray(im).astype(np.float32)
    if kind == "crop" and shot.get("spot"):
        # the spotlight: the instrument's column lit, the rest of the panel in shade
        x, y, w, h = shot["rect"]
        x = min(max(x, 0), PW - w)
        cx = (shot["spot"] - x) / w * W
        hw = shot.get("spotw", 62) / w * W
        d = np.abs(np.arange(W, dtype=np.float32) - cx)
        m = np.clip((d - hw) / (hw * 0.6), 0, 1)
        m = m * m * (3 - 2 * m)
        a = a * (1 - 0.55 * m)[None, :, None]
    a = shake(a, push[f] * shot.get("shake", 1.0), f)
    g = shot.get("glitch", 2)
    if t_in < g:
        a = glitch(a, f, 1.0 - t_in / max(1, g))
    fl = shot.get("flash", 0.0)
    if fl > 0 and t_in < 4:
        a = a + (255 - a) * fl * (1 - t_in / 4.0) ** 2
    # the BOLT held: the picture crackles - ice-blue flicker, a jolt, slices thrown
    bl = bolt[min(f, NF - 1)]
    if bl > 0.05:
        rng = np.random.default_rng(f * 7 + 3)
        if rng.random() < 0.6:
            a = glitch(a, f, 0.5 * bl)
        a = a + (np.array(ICE, np.float32) - a) * (0.18 * bl * rng.random())
        a = shake(a, 1.5 * bl, f + 1)
    if shot.get("text") or shot.get("tag"):
        a = over(a, wipe(text_layer(shot.get("text"), shot.get("sub"), accent, shot.get("tag"), shot.get("top", False)), t_in, t_out))
    # the HUD: the bar counter and a thin progress line
    return finish(a, f)

_hud = {}
def hud(a, f):
    bar = int(f / FPB / 4) + 1
    key = bar
    if key not in _hud:
        lay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        d = ImageDraw.Draw(lay)
        fm = font(FONT_MONO, 22)
        d.text((W - 300, 58), "BAR %02d / 32   128 BPM" % bar, font=fm, fill=(230, 240, 245, 170))
        d.text((W - 200, H - 70), "swtdr34mz", font=fm, fill=(230, 240, 245, 150))
        _hud.clear()
        _hud[key] = np.asarray(lay).astype(np.float32)
    a = over(a, _hud[key])
    p = int(W * f / NF)
    a[H - 6:H - 2, :p] = a[H - 6:H - 2, :p] * 0.3 + np.array(GREEN if f / FPB >= 32 else CYAN, np.float32) * 0.7
    return a

# ------------------------------------------------------------------------------------------------ render
def render_section(i, f0, f1, path):
    tmp = path + ".part.mp4"
    p = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "%dx%d" % (W, H),
                          "-r", str(FPS), "-i", "-", "-c:v", "libx264", "-crf", "17", "-preset", "veryfast",
                          "-pix_fmt", "yuv420p", "-r", str(FPS), tmp], stdin=subprocess.PIPE)
    for f in range(f0, f1):
        a = frame(f)
        beat = f / FPB
        if beat < 120 and beat >= 8:
            a = hud(a, f)
        p.stdin.write(np.clip(a, 0, 255).astype(np.uint8).tobytes())
    p.stdin.close()
    if p.wait() == 0:
        os.replace(tmp, path)
    else:
        raise SystemExit("ffmpeg failed in section %d" % i)

if __name__ == "__main__" and STILLS:
    for f in STILL_FRAMES:
        a = frame(f)
        if 8 <= f / FPB < 120:
            a = hud(a, f)
        Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).save(os.path.join(FILM, "still_%05d.jpg" % f), quality=90)
        print("still", f)
    sys.exit(0)

if __name__ == "__main__":
    work = os.path.join(FILM, "sections")
    os.makedirs(work, exist_ok=True)
    bounds = [int(round(b * 8 * FPB)) for b in range(17)]
    bounds[-1] = NF
    files = []
    for i in range(16):
        path = os.path.join(work, "s%02d.mp4" % i)
        files.append(path)
        if (not ONLY and not os.path.exists(path)) or i in ONLY:
            render_section(i, bounds[i], bounds[i + 1], path)
            print("section", i, "done", flush=True)
    with open(os.path.join(work, "list.txt"), "w") as f:
        for p in files:
            f.write("file '%s'\n" % os.path.abspath(p))
    video = os.path.join(work, "video.mp4")
    subprocess.check_call(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", os.path.join(work, "list.txt"), "-c", "copy", video])
    # the sound: as the plugin played it, brought to YouTube's loudness
    subprocess.check_call(["ffmpeg", "-y", "-loglevel", "error", "-i", video, "-i", os.path.join(FILM, "audio.wav"), "-map", "0:v", "-map", "1:a",
                           "-c:v", "copy", "-af", "loudnorm=I=-14:TP=-1.0:LRA=9", "-ar", "48000", "-c:a", "aac", "-b:a", "320k", "-shortest", OUT])
    print("done:", OUT)
