# Diode 77 panel v2: the plug-in's background (Assets/panel.jpg, 2544 x 1017) from the empty ChatGPT panel
# (Assets/ui_src_v2/panel_empty.png, 1984 x 793). The panel is scaled up, the switch area is rebuilt as two boxes
# (MODE, EDIT SOUND), and every label is printed here so the text is sharp, correct and carries no third-party brand.
# The moving parts (keys, knobs, faders, switch nubs, buttons, LEDs, LCD) are drawn by the plug-in.
# Usage: python3 tools/compose_panel_v2.py [--mock]   (--mock also draws the parts, for a preview)
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import math, sys
MOCK = '--mock' in sys.argv
SRC = Image.open('Assets/ui_src_v2/panel_empty.png').convert('RGB')
S = 2544 / SRC.width
W, H = 2544, round(SRC.height * S)
bg = SRC.resize((W, H), Image.LANCZOS).convert('RGBA')
d = ImageDraw.Draw(bg)
def s(v): return v * S
def F(sz): return ImageFont.truetype('Assets/fonts/Inter-Bold.otf', round(s(sz)))
def DJ(sz): return ImageFont.truetype('Assets/fonts/DejaVuSans-Bold.ttf', round(s(sz)))
def SER(sz): return ImageFont.truetype('Assets/fonts/DejaVuSerif-BoldItalic.ttf', round(s(sz)))
cream = (232, 226, 210, 255); yel = (240, 200, 60, 255); green = (40, 110, 70, 255); ink = (32, 32, 34, 255)
orange = (232, 102, 42, 255)
def text(t, x, y, f, fill=cream, anchor='mm'): d.text((s(x), s(y)), t, font=f, fill=fill, anchor=anchor)

# --- the switch area: blank panel, then two boxes like the knob boxes, each with a slot
patch = bg.crop((round(s(700)), round(s(300)), round(s(870)), round(s(380))))   # plain panel texture
x0, y0, x1, y1 = round(s(686)), round(s(80)), round(s(870)), round(s(300))
for yy in range(y0, y1, patch.height):
    for xx in range(x0, x1, patch.width):
        t = patch.transpose(Image.FLIP_TOP_BOTTOM) if ((yy - y0) // patch.height) % 2 else patch
        bg.paste(t.crop((0, 0, min(t.width, x1 - xx), min(t.height, y1 - yy))), (xx, yy))   # never past the area
d = ImageDraw.Draw(bg)
def box(l, t, r, b):
    d.rectangle([s(l), s(t), s(r), s(b)], outline=(6, 6, 6, 255), width=round(s(3)))
    d.line([s(l) + s(3), s(b) + s(2), s(r) + s(2), s(b) + s(2)], fill=(100, 100, 100, 255), width=round(s(1.5)))   # lit lower edge
    d.line([s(r) + s(2), s(t) + s(3), s(r) + s(2), s(b) + s(2)], fill=(100, 100, 100, 255), width=round(s(1.5)))
def slot(cx, cy, hw=44):
    d.rounded_rectangle([s(cx - hw), s(cy - 16), s(cx + hw), s(cy + 16)], radius=s(3), fill=(8, 8, 8, 255), outline=(70, 70, 70, 255), width=round(s(1.2)))
    d.rounded_rectangle([s(cx - hw + 4), s(cy - 12), s(cx + hw - 4), s(cy - 7)], radius=s(2), fill=(20, 20, 20, 255))
box(690, 82, 868, 188); box(690, 193, 868, 298)
slot(779, 140, 62); slot(779, 247)   # MODE has three positions: WRITE, TRAIN(ING), PLAY
text('WRITE', 731, 106, F(12)); text('TRAIN', 779, 106, F(12)); text('PLAY', 827, 106, F(12)); text('MODE', 779, 172, F(17))
text('FADERS', 738, 213, F(14)); text('SOUND', 818, 213, F(14)); text('EDIT SOUND', 779, 279, F(17))
# LED windows (the plug-in draws the LEDs): top-left of the MODE box and of the tempo box
for (x, y) in [(712, 88), (896, 88)]:
    d.rectangle([s(x - 20), s(y - 8), s(x + 20), s(y + 8)], fill=(18, 18, 20, 255))

# --- tempo, faders, volume
cx, cy = 991, 197   # the centre of the tempo well (measured)
for i in range(11):   # tempo scale dots
    a = math.radians(-135 + 27 * i); r = 88
    d.ellipse([s(cx + r * math.sin(a)) - s(2.6), s(cy - r * math.cos(a)) - s(2.6), s(cx + r * math.sin(a)) + s(2.6), s(cy - r * math.cos(a)) + s(2.6)], fill=cream)
text('SLOW', 991 - 86, 283, F(16)); text('FAST', 991 + 86, 283, F(16)); text('TEMPO', 991, 322, F(18))
text('MAX', 1148, 119, F(11)); text('MIN', 1148, 276, F(11)); text('MAX', 1684, 119, F(11)); text('MIN', 1684, 276, F(11))
for x, n in zip([1191.5, 1268, 1343.5, 1418, 1494, 1569, 1645], ['METRONOME', 'ACCENT', 'BD', 'SD', 'HH', 'CYM/CLPS', 'TOM']):
    text(n, x - (8 if n == 'METRONOME' else 0), 322, F(15 if len(n) < 9 else 12.5))
cx = 1844.5   # the centre of the volume well (measured), cy as above
for i in range(11):   # volume scale 0..10
    a = math.radians(-135 + 27 * i); r = 96
    text(str(i), cx + r * math.sin(a), cy - r * math.cos(a), F(12))
text('VOLUME', 1844.5, 322, F(18))

# --- LCD frame: cover the small button the empty panel had (the plug-in draws its own), then the buttons' labels
fr = bg.crop((round(s(160)), round(s(244)), round(s(205)), round(s(280))))
bg.paste(fr.resize((round(s(48)), round(s(36)))), (round(s(98)), round(s(244))))
d = ImageDraw.Draw(bg)
grey = (60, 60, 62, 255)
text('LIGHT', 152, 262, F(14), fill=grey, anchor='lm'); text('LOCK', 270, 262, F(14), fill=grey, anchor='lm'); text('METRO', 388, 262, F(14), fill=grey, anchor='lm')

# --- brand
def hexlogo(x, y, r, col):
    pts = [(s(x) + s(r) * math.cos(math.radians(60 * i + 30)), s(y) + s(r) * math.sin(math.radians(60 * i + 30))) for i in range(6)]
    d.polygon(pts, outline=col, width=round(s(3.2))); d.text((s(x), s(y) + s(1)), 'TR', font=F(r * 0.95), fill=col, anchor='mm')
hexlogo(84, 333, 26, orange)
text('TRANSISTOR LABS', 120, 333, F(25), fill=cream, anchor='lm')
text('DIODE 77', 430, 318, F(40), fill=orange, anchor='lm')
text('PROGRAMMABLE RHYTHM', 432, 352, F(17), anchor='lm')

# --- lower deck: headers on the navy bars
for t, x in [('BASIC BANK', 575), ('FUNC SET', 1169), ('GROUP', 1407), ('CHAIN BANK', 1703), ('BASIC', 1882)]:
    text(t, x, 417, F(18))
# instrument strips between the key rows, one per key pair like the original (keys 1-8 above, 9-16 below);
# the empty panel's continuous strips are covered with the navy below the keys first
band = bg.crop((round(s(60)), round(s(684)), round(s(1090)), round(s(734))))
bg.paste(band, (round(s(60)), round(s(539))))
d = ImageDraw.Draw(bg)
holes = [(74, 156), (206, 287), (339, 419), (470, 552), (601, 683), (731, 812), (861, 943), (991, 1072)]
stripcol = (216, 204, 183, 255)
def strip(l, t, r, b, label, y=None):
    d.rectangle([s(l), s(t), s(r), s(b)], fill=stripcol)
    if label: text(label, (l + r) / 2, (t + b) / 2 + 0.5 if y is None else y, F(12.5), fill=green)
for k, (a, b) in enumerate([('ACCENT', 'BASS DRUM'), (None, 'SNARE DRUM'), ('OPEN HH', 'CLOSED HH'), ('HIGH TOM', 'LOW TOM')]):
    L, R = holes[2 * k][0] - 2, holes[2 * k + 1][1] + 2
    if a: strip(L, 536, R, 551, a)
    else:   # CYM / CLPS: one strip that steps down in the middle, CYM on the left, CLPS on the right
        m = (L + R) / 2
        d.polygon([(s(L), s(533)), (s(m - 10), s(533)), (s(m + 6), s(541)), (s(R), s(541)), (s(R), s(555)), (s(m + 2), s(555)),
                   (s(m - 14), s(547)), (s(L), s(547))], fill=stripcol)
        text('CYM', (L + m - 10) / 2, 540.5, F(12.5), fill=green); text('CLPS', (m + 6 + R) / 2, 548.5, F(12.5), fill=green)
    strip(L, 574, R, 589, b)
# under keys 11-16
for x, t in zip([380, 512, 642, 772], ['\u2669 = 4', '\u2669 = 6', '\u2669 = 8', '\u2669 = 12']): text(t, x, 699, DJ(15), fill=yel)
text('\u00a7  \u2016:', 772, 722, DJ(13), fill=yel)
for x, t in [(902, 'CYM/CLPS'), (1032, 'TOM FLAM')]:
    w = d.textlength(t, font=F(13)) / S
    d.rectangle([s(x - w / 2 - 4), s(690), s(x + w / 2 + 4), s(709)], outline=yel, width=round(s(1.6))); text(t, x, 699.5, F(13), fill=yel)
text(':\u2016', 902, 722, DJ(13), fill=yel)
text('\u2016 Fine/D.S.', 1032, 722, SER(13), fill=yel)
# right half
text('BASIC F.', 1168, 445, F(13), fill=yel); text('CHAIN F.', 1168, 547, F(13), fill=yel)
text('SAVE', 1295, 547, F(13)); text('LOAD TAPE', 1408, 547, F(13)); text('CHECK', 1520, 547, F(13))
text('CHAIN VIEW', 1703, 549, F(14), fill=yel); text('BASIC VIEW', 1882, 549, F(12), fill=(110, 200, 130, 255))
# ERASE <- ALL INST under CHAIN WRITE / STEP DOWN, BAR SELECT under D.C. / D.S.
def tagbox(x, y, w, t, arrow):
    pts = [(s(x - w / 2), s(y - 9)), (s(x + w / 2), s(y - 9)), (s(x + w / 2), s(y + 9)), (s(x - w / 2), s(y + 9))]
    if arrow: pts = [(s(x - w / 2 - 9), s(y))] + pts[:3] + [(s(x - w / 2), s(y + 9))]
    d.polygon(pts, fill=(205, 220, 205, 255), outline=(30, 60, 90, 255))
    text(t, x, y, F(13), fill=(30, 60, 90, 255))
tagbox(1180, 729, 92, 'ERASE', True); tagbox(1306, 729, 96, 'ALL INST', True)
text('BAR SELECT', 1600, 729, F(15), fill=ink)

if MOCK:   # the parts, roughly, to see the whole
    def put(n, cx, cy, w, h=None):
        im = Image.open('Assets/' + n + '.png').convert('RGBA')
        h = h or w * im.height / im.width
        im = im.resize((round(s(w)), round(s(h))), Image.LANCZOS)
        bg.alpha_composite(im, (round(s(cx) - im.width / 2), round(s(cy) - im.height / 2)))
    for x in [115, 246, 379, 511, 642, 772, 902, 1032]:
        put('key_up', x, 492, 94, 82); put('key_up', x, 641, 94, 82)
    for x in [1168, 1295, 1408, 1520, 1650, 1756, 1883]: put('key_up', x, 492, 84, 82)
    for i, x in enumerate([1176, 1306, 1440, 1590, 1718, 1872]): put('start_up' if i == 5 else 'key_up', x, 652, 100 if i < 5 else 108, 108)
    put('knob', 990, 180, 152); put('knob', 1844, 180, 152)
    for x in [1191.5, 1268, 1343.5, 1418, 1494, 1569, 1645]: put('fader', x, 240, 52)
    put('switch_nub', 801, 140, 38); put('switch_nub', 757, 247, 38)
    for x in [122, 240, 358]: put('button_black', x, 262, 40, 28)
    bg.convert('RGB').save('/tmp/panel_v2_mock.png')
else:
    bg.convert('RGB').save('Assets/panel.jpg', quality=93)
print(W, H)
