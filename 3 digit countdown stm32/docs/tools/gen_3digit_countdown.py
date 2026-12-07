#!/usr/bin/env python3
"""Circuit diagram for the 3-digit STM32 countdown timer.

Usage:  python3 gen_3digit_countdown.py <out.svg>
Pins come from 3DigitCountDownTimer.ino.
Relay is driven straight from PB5 through a BC547 (not through the ULN2803).
PB0 / DP segment is not used.
"""
import sys

W, H = 1300, 1108
O = []
LINE = "#111"
BODY = "#1f4e79"
PIN = "#c00000"
NETC = "#1f5fa8"
FILL = "#f4f6fa"
SERIF = "DejaVu Serif"
SANS = "DejaVu Sans"
MONO = "DejaVu Sans Mono"


def esc(s): return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def a(s): O.append(s)


def t(x, y, s, size=11, anchor="start", weight="normal", c="#111", font=SANS, italic=False):
    it = ' font-style="italic"' if italic else ""
    a(f'<text x="{x}" y="{y}" font-family="{font}" font-size="{size}" text-anchor="{anchor}" '
      f'font-weight="{weight}" fill="{c}"{it}>{esc(s)}</text>')


def wire(*pts, w=1.6, c=LINE, dash=None):
    d = f' stroke-dasharray="{dash}"' if dash else ""
    p = " ".join(f"{x},{y}" for x, y in pts)
    a(f'<polyline points="{p}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linejoin="round"{d}/>')


def dot(x, y): a(f'<circle cx="{x}" cy="{y}" r="2.8" fill="{LINE}"/>')


def box(x1, y1, x2, y2, fill=FILL, r=6):
    a(f'<rect x="{x1}" y="{y1}" width="{x2-x1}" height="{y2-y1}" rx="{r}" fill="{fill}" stroke="{BODY}" stroke-width="2"/>')


def netlabel(x, y, s, anchor="start"): t(x, y, s, 10, anchor, c=NETC, font=MONO)


def gnd(x, y):
    wire((x, y), (x, y + 8))
    for k, hw in enumerate((8, 5, 2)):
        wire((x - hw, y + 8 + k * 3.5), (x + hw, y + 8 + k * 3.5), w=1.4)


def vcc(x, y, label):          # T bar, wire goes down from (x,y)
    wire((x - 7, y), (x + 7, y), w=1.6)
    netlabel(x, y - 6, label, "middle")


def vcc_down(x, y, label):     # T bar below, label under it (wire comes from above)
    wire((x - 7, y), (x + 7, y), w=1.6)
    netlabel(x, y + 14, label, "middle")


def res_h(x1, y, ref, val, length=40):
    a(f'<rect x="{x1}" y="{y-5}" width="{length}" height="10" fill="#fff" stroke="{BODY}" stroke-width="1.6"/>')
    t(x1 + length / 2, y - 9, f"{ref} {val}", 10.5, "middle", "bold", font=SERIF)


def res_v(x, y1, ref, val, length=30, side="left"):
    a(f'<rect x="{x-5}" y="{y1}" width="10" height="{length}" fill="#fff" stroke="{BODY}" stroke-width="1.6"/>')
    if side == "left":
        t(x - 9, y1 + length / 2 + 4, f"{ref} {val}", 10, "end", "bold", font=SERIF)
    else:
        t(x + 9, y1 + length / 2 + 4, f"{ref} {val}", 10, "start", "bold", font=SERIF)


def bjt(cx, cy, ref, val, pnp=False):
    """Base from left. Returns base, top lead end, bottom lead end."""
    a(f'<circle cx="{cx}" cy="{cy}" r="16" fill="#fff" stroke="{LINE}" stroke-width="1.6"/>')
    wire((cx - 6, cy - 10), (cx - 6, cy + 10), w=2.4)
    wire((cx - 22, cy), (cx - 6, cy))
    wire((cx - 6, cy - 5), (cx + 8, cy - 14), (cx + 8, cy - 22))
    wire((cx - 6, cy + 5), (cx + 8, cy + 14), (cx + 8, cy + 22))
    if not pnp:   # arrow on emitter (bottom), pointing out
        a(f'<polygon points="{cx+8},{cy+14} {cx-1},{cy+13} {cx+3},{cy+7}" fill="{LINE}"/>')
    else:         # PNP: emitter at bottom, arrow pointing in
        a(f'<polygon points="{cx-6},{cy+5} {cx+3},{cy+6} {cx-1},{cy+12}" fill="{LINE}"/>')
    t(cx + 19, cy + 3, ref, 11, weight="bold", font=SERIF)
    t(cx + 19, cy + 14, val, 9.5)
    return (cx - 22, cy), (cx + 8, cy - 22), (cx + 8, cy + 22)


def button(x, y, name):   # contacts at x and x+40
    a(f'<circle cx="{x}" cy="{y}" r="2.6" fill="#fff" stroke="{BODY}" stroke-width="1.4"/>')
    a(f'<circle cx="{x+40}" cy="{y}" r="2.6" fill="#fff" stroke="{BODY}" stroke-width="1.4"/>')
    wire((x - 1, y - 9), (x + 41, y - 9), w=1.8)
    wire((x + 20, y - 9), (x + 20, y - 14), w=1.8)
    t(x + 20, y - 19, name, 10, "middle", "bold", font=SERIF)


# ======================================================================
a(f'<rect width="{W}" height="{H}" fill="#fff"/>')

# ---------------- MCU ----------------
MX1, MX2 = 392, 567
box(MX1, 34, MX2, 898)
t((MX1 + MX2) / 2, 55, "STM32F103C8T6", 15, "middle", "bold", font=SERIF)
t((MX1 + MX2) / 2, 70, "Blue Pill", 9.5, "middle", c="#555")


def lpin(name, y): t(MX1 + 10, y + 5, name, 12, weight="bold", c=PIN, font=SERIF)
def rpin(name, y): t(MX2 - 10, y + 5, name, 12, "end", "bold", c=PIN, font=SERIF)


# ---------------- DS3231 ----------------
box(35, 67, 275, 258)
t(65, 91, "DS3231", 14, weight="bold", font=SERIF)
t(68, 105, "RTC module", 9.5, c="#555")
a(f'<circle cx="92" cy="200" r="24" fill="#fff" stroke="{BODY}" stroke-width="1.6"/>')
t(92, 203, "CR2032", 9, "middle")
for name, y, mcu, net in (("VCC", 91, "3V3", "+3.3 V"), ("GND", 137, "GND", None),
                          ("SDA", 183, "PB9", "SDA"), ("SCL", 229, "PB8", "SCL")):
    t(265, y + 5, name, 12, "end", "bold", c=PIN, font=SERIF)
    wire((275, y), (MX1, y), w=1.4)
    lpin(mcu, y)
    if net: netlabel(320, y - 5, net)
gnd(317, 137); dot(317, 137)

# ---------------- buttons ----------------
for name, pin, y in (("SET", "PB1", 283), ("INC", "PA2", 329), ("DEC", "PA3", 375),
                     ("START", "PB11", 420), ("RESET", "PB10", 466)):
    button(330, y, name)
    wire((370, y), (MX1, y))
    wire((300, y), (330, y))
    if y != 283: dot(300, y)
    lpin(pin, y)
wire((300, 283), (300, 505))
gnd(300, 505)

# ---------------- supplies ----------------
box(75, 520, 275, 600)
t(150, 545, "5 V DC supply", 13, "middle", "bold", font=SERIF)
t(150, 560, "5 V adapter", 9.5, "middle", c="#555")
t(265, 546, "+5V", 12, "end", "bold", c=PIN, font=SERIF)
t(265, 588, "GND", 12, "end", "bold", c=PIN, font=SERIF)
wire((275, 541), (MX1, 541)); netlabel(320, 536, "+5 V"); lpin("5V", 541)
wire((275, 583), (317, 583)); gnd(317, 583)

box(75, 633, 275, 712)
t(150, 658, "12 V DC supply", 13, "middle", "bold", font=SERIF)
t(150, 673, "12 V adapter", 9.5, "middle", c="#555")
t(265, 659, "+12V", 12, "end", "bold", c=PIN, font=SERIF)
t(265, 700, "GND", 12, "end", "bold", c=PIN, font=SERIF)
wire((275, 654), (333, 654), (333, 646)); vcc(333, 646, "+12 V")
wire((275, 695), (317, 695)); gnd(317, 695)

# ---------------- display ----------------
DX1, DX2, DY1, DY2 = 942, 1200, 50, 590
box(DX1, DY1, DX2, DY2)
t(1071, 75, "3-digit 7-segment display", 14.5, "middle", "bold", font=SERIF)
t(1071, 90, "common anode · 12 V digits", 9, "middle", c="#555")


def seven(x, y, s=1.0):
    """pale 8 glyph, top-left (x,y), 50 wide x 84 tall."""
    c = "#e8c2c4"
    w, h, th = 50 * s, 84 * s, 8 * s
    segs = [(x + th, y, w - 2 * th, th), (x + w - th, y + th, th, h / 2 - 1.5 * th),
            (x + w - th, y + h / 2 + th / 2, th, h / 2 - 1.5 * th), (x + th, y + h - th, w - 2 * th, th),
            (x, y + h / 2 + th / 2, th, h / 2 - 1.5 * th), (x, y + th, th, h / 2 - 1.5 * th),
            (x + th, y + h / 2 - th / 2, w - 2 * th, th)]
    for sx, sy, sw, sh in segs:
        a(f'<rect x="{sx:.1f}" y="{sy:.1f}" width="{sw:.1f}" height="{sh:.1f}" fill="{c}"/>')


for k, lab in enumerate(("hundreds", "tens", "units")):
    gx = 978 + k * 72
    seven(gx, 275)
    t(gx + 25, 391, lab, 9.5, "middle", c="#555")

# ---------------- segment drivers (PB0 / DP removed) ----------------
SEG_ROWS = [("PB12", "a", "A"), ("PB13", "b", "B"), ("PB14", "c", "C"), ("PB15", "d", "D"),
            ("PA8", "e", "E"), ("PA11", "f", "F"), ("PA12", "g", "G")]
for i, (pin, seg, SEG) in enumerate(SEG_ROWS):
    Y = 99 + i * 77
    rpin(pin, Y)
    wire((MX2, Y), (650, Y), w=2.0)
    # pull-up
    vcc(625, Y - 50, "+3.3 V")
    wire((625, Y - 50), (625, Y - 42))
    res_v(625, Y - 42, f"R{1+i}", "4.7kΩ", length=28)
    wire((625, Y - 14), (625, Y))
    dot(625, Y)
    # base resistor
    res_h(650, Y, f"R{8+i}", "10kΩ")
    b, c, e = bjt(735, Y, f"Q{1+i}", "BC547")
    wire((690, Y), b)
    gnd(e[0], e[1])
    # collector -> 1k -> segment
    wire(c, (c[0], Y - 27), (795, Y - 27))
    res_h(795, Y - 27, f"R{15+i}", "1kΩ")
    wire((835, Y - 27), (DX1, Y - 27), w=2.0)
    netlabel(868, Y - 32, f"SEG {SEG}")
    t(DX1 + 7, Y - 23, seg, 11, weight="bold", c=PIN, font=SERIF)

# ---------------- ULN2803 + digit drivers ----------------
UX1, UX2, UY1, UY2 = 633, 717, 650, 800
box(UX1, UY1, UX2, UY2, fill="#fbfaf2", r=5)
a(f'<text x="{(UX1+UX2)/2+5}" y="{(UY1+UY2)/2}" font-family="{SERIF}" font-size="13" font-weight="bold" '
  f'text-anchor="middle" transform="rotate(-90 {(UX1+UX2)/2+5} {(UY1+UY2)/2})">ULN2803</text>')
# COM pin 10 -> +12V
wire((UX1 + 65, UY1), (UX1 + 65, UY1 - 12)); vcc(UX1 + 65, UY1 - 12, "+12 V")
t(UX1 + 52, UY1 + 13, "COM", 9, "middle", "bold", c=PIN, font=SERIF)
t(UX1 + 72, UY1 - 3, "10", 8, c="#555")
# GND pin 9
t(UX1 + 25, UY2 - 6, "GND", 9, "middle", "bold", c=PIN, font=SERIF)
wire((UX1 + 25, UY2), (UX1 + 25, UY2 + 4)); gnd(UX1 + 25, UY2 + 4)
t(UX1 + 31, UY2 + 11, "9", 8, c="#555")

DIG = [("PA15", 1, 18, 990, "CA1"), ("PB3", 2, 17, 1083, "CA2"), ("PB4", 3, 16, 1176, "CA3")]
for k, (pin, inn, outn, qx, ca) in enumerate(DIG):
    Y = 672 + k * 42
    rpin(pin, Y)
    wire((MX2, Y), (UX1, Y), w=2.0)
    t(UX1 - 6, Y - 4, str(inn), 8, "end", c="#555")
    t(UX1 + 5, Y + 4, f"IN{inn}", 9, weight="bold", c=PIN, font=SERIF)
    t(UX2 - 5, Y + 4, f"OUT{inn}", 9, "end", "bold", c=PIN, font=SERIF)
    t(UX2 + 4, Y - 4, str(outn), 8, c="#555")
    wire((UX2, Y), (740, Y))
    res_h(740, Y, f"R{22+k}", "4.7kΩ")
    q = 9 + k
    b, c, e = bjt(qx, 630, f"Q{q}", "BC557", pnp=True)
    bx = b[0] - 18
    wire((780, Y), (bx, Y), (bx, 630), b)
    wire(c, (c[0], DY2))
    t(c[0] + 4, DY2 + 11, ca, 8.5, c="#333")
    wire(e, (e[0], e[1] + 6))
    vcc_down(e[0], e[1] + 6, "+12 V")

# ---------------- relay driver: PB5 -> BC547 -> relay (direct from MCU) ----------------
RY = 870
rpin("PB5", RY)
wire((MX2, RY), (790, RY), w=2.0)
res_h(790, RY, "R25", "1kΩ")
wire((830, RY), (878, RY))
dot(852, RY)
wire((852, RY), (852, RY + 12))
res_v(852, RY + 12, "R26", "10kΩ", length=28)
wire((852, RY + 40), (852, RY + 48)); gnd(852, RY + 48)
b, c, e = bjt(900, RY, "Q8", "BC547")
gnd(e[0], e[1])
# relay coil (vertical) between +12V (top) and collector (bottom)
CX = c[0]                      # 908
CT, CB = 800, 842
wire(c, (CX, CB))
dot(CX, CB)
vcc(CX, CT - 10, "+12 V")
wire((CX, CT - 10), (CX, CT))
dot(CX, CT)
a(f'<rect x="{CX-9}" y="{CT+6}" width="18" height="30" fill="#fff" stroke="{BODY}" stroke-width="1.6"/>')
wire((CX - 9, CT + 33), (CX + 9, CT + 9), w=1.3)
wire((CX, CT), (CX, CT + 6)); wire((CX, CT + 36), (CX, CB))
# flyback diode D1 (cathode to +12V)
DXp = CX - 45
wire((CX, CT), (DXp, CT), (DXp, CT + 10))
wire((DXp, CB), (CX, CB))
wire((DXp, CB), (DXp, CT + 32))
a(f'<polygon points="{DXp-8},{CT+32} {DXp+8},{CT+32} {DXp},{CT+18}" fill="#fff" stroke="{BODY}" stroke-width="1.6"/>')
wire((DXp - 8, CT + 18), (DXp + 8, CT + 18), w=2.0, c=BODY)
wire((DXp, CT + 10), (DXp, CT + 18))
t(DXp - 12, CT + 22, "D1", 10.5, "end", "bold", font=SERIF)
t(DXp - 12, CT + 34, "1N4007", 9, "end")
# contacts
SWX = 1010
wire((CX + 9, CT + 21), (SWX - 4, CT + 21), w=1.2, dash="4 3")
vcc(SWX, CT - 10, "+12 V")
wire((SWX, CT - 10), (SWX, CT + 8))
a(f'<circle cx="{SWX}" cy="{CT+8}" r="2.4" fill="#fff" stroke="{LINE}" stroke-width="1.3"/>')
wire((SWX, CT + 8), (SWX + 10, CT + 34), w=1.8)
a(f'<circle cx="{SWX}" cy="{CT+38}" r="2.4" fill="{LINE}"/>')
t(SWX - 8, CT + 12, "COM", 8, "end", c="#333")
t(SWX - 8, CT + 42, "NO", 8, "end", c="#333")
wire((SWX, CT + 38), (SWX, CT + 62), (1060, CT + 62), (1060, CT - 8), (1080, CT - 8), (1080, CT + 2))
t((CX + SWX) / 2 + 15, CB + 85, "RL1 12 V relay", 10.5, "middle", "bold", font=SERIF)
# buzzer
a(f'<rect x="{1065}" y="{CT+2}" width="30" height="36" rx="2" fill="#fff" stroke="{BODY}" stroke-width="1.8"/>')
t(1080, CT + 14, "+", 11, "middle", "bold")
t(1080, CT + 31, "BZ", 9, "middle")
wire((1080, CT + 38), (1080, CT + 48)); gnd(1080, CT + 48)
t(1102, CT + 12, "BZ1", 11, weight="bold", font=SERIF)
t(1102, CT + 24, "12 V buzzer", 9)

# ---------------- notes ----------------
wire((33, 1003), (1267, 1003), w=0.8, c="#bbb")
left = ["All GND symbols are one common ground (12 V supply, 5 V supply, Blue Pill).",
        "+3.3 V = Blue Pill 3V3 pin (segment pull-ups and DS3231 only).",
        "+12 V net: 12 V supply → ULN2803 COM (pin 10), BC557 emitters, relay coil, relay COM.",
        "Segments: pin → 4.7 kΩ pull-up to 3.3 V → 10 kΩ → BC547 base; collector → 1 kΩ → segment.",
        "Digits: pin → ULN2803 → 4.7 kΩ → BC557 base; emitter +12 V, collector → digit anode."]
right = ["Relay: PB5 → 1 kΩ → BC547 (Q8) base, 10 kΩ pull-down; collector → relay coil.",
         "D1 1N4007 across the coil (cathode to +12 V). Relay NO contact switches the buzzer.",
         "DP segment not used: PB0 not connected. ULN2803 IN4 / OUT4 left unused.",
         "Pin HIGH = segment on, pin HIGH = digit on, PB5 HIGH = buzzer on.",
         "Buttons need no resistors (internal pull-ups). PA15 / PB3 / PB4 freed by disabling JTAG."]
for k, s in enumerate(left): t(33, 1025 + k * 16, s, 9.5, weight="bold", font=SERIF)
for k, s in enumerate(right): t(675, 1025 + k * 16, s, 9.5, weight="bold", font=SERIF)

svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">\n'
       + "\n".join(O) + "\n</svg>\n")
open(sys.argv[1], "w", encoding="utf-8").write(svg)
