#!/usr/bin/env python3
"""Schematic (KiCad style) and circuit diagram (bold colour) for the 2-digit P10 countdown.

Usage:  python3 gen_2digit_countdown.py <output_dir>
Writes schematic/2-digit-countdown-p10.svg and circuit/2-digit-countdown-p10.svg.
Pins come from p10_uno_countdown.ino / uno_countdown.ino and the two ESP8266 sketches.
"""
import os, sys

# ======================================================================
# renderers
# ======================================================================
NET = {"pwr": "#e53935", "gnd": "#111111", "uart": "#ff6d00", "i2c": "#00a83a", "pps": "#9c27b0",
       "lora": "#1e5bff", "tft": "#00a5a5", "led": "#d50000", "sig": "#455a64", "hw": "#6a1b9a"}
CLS = {"mcu": "#0d47a1", "gps": "#9c27b0", "lora": "#1e5bff", "tft": "#00a5a5", "conn": "#6a1b9a",
       "shield": "#00838f", "passive": "#455a64"}
TINT = {"mcu": "#e3f2fd", "gps": "#f3e5f5", "lora": "#e8eeff", "tft": "#e0f7f7", "conn": "#f3e5f5",
        "shield": "#e0f7fa", "passive": "#eceff1"}


def esc(s): return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


class Base:
    W, H = 1600, 1131

    def __init__(self):
        self.o = []

    def a(self, s): self.o.append(s)

    def t(self, x, y, s, size, anchor="start", weight="normal", c="#000", font=None, italic=False):
        f = f' font-family="{font}"' if font else ""
        it = ' font-style="italic"' if italic else ""
        self.a(f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" font-weight="{weight}" fill="{c}"{f}{it}>{esc(s)}</text>')

    def done(self):
        head = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.W}" height="{self.H}" '
                f'viewBox="0 0 {self.W} {self.H}" font-family="{self.FONT}">')
        return "\n".join([head] + self.o + ["</svg>"])


class KiCad(Base):
    """KiCad 7-like look."""
    FONT = "'DejaVu Sans', Arial, sans-serif"
    WIRE = "#008400"; BODY = "#840000"; FILL = "#ffffc2"; PIN = "#840000"; TXT = "#006464"
    NUM = "#a90000"; NOTE = "#0000c2"; FRAME = "#840000"

    def frame(self, title, sub, sheet, of, fname):
        self.a(f'<rect width="{self.W}" height="{self.H}" fill="#f5f4ef"/>')
        self.a(f'<rect x="20" y="20" width="{self.W-40}" height="{self.H-40}" fill="#ffffff" stroke="{self.FRAME}" stroke-width="1.5"/>')
        self.a(f'<rect x="34" y="34" width="{self.W-68}" height="{self.H-68}" fill="none" stroke="{self.FRAME}" stroke-width="1"/>')
        for i in range(6):   # zone markers
            x = 34 + (self.W-68)*(i+0.5)/6
            self.t(x, 31, str(i+1), 11, "middle", c=self.FRAME); self.t(x, self.H-23, str(i+1), 11, "middle", c=self.FRAME)
            if i: xs = 34 + (self.W-68)*i/6; self.a(f'<line x1="{xs}" y1="20" x2="{xs}" y2="34" stroke="{self.FRAME}"/><line x1="{xs}" y1="{self.H-34}" x2="{xs}" y2="{self.H-20}" stroke="{self.FRAME}"/>')
        for j, L in enumerate("ABCD"):
            y = 34 + (self.H-68)*(j+0.5)/4
            self.t(27, y+4, L, 11, "middle", c=self.FRAME); self.t(self.W-27, y+4, L, 11, "middle", c=self.FRAME)
        # title block
        x1, y1, x2, y2 = self.W-34-560, self.H-34-130, self.W-34, self.H-34
        self.a(f'<rect x="{x1}" y="{y1}" width="{x2-x1}" height="{y2-y1}" fill="#ffffff" stroke="{self.FRAME}" stroke-width="1.5"/>')
        for yy in (y1+26, y1+56, y1+100):
            self.a(f'<line x1="{x1}" y1="{yy}" x2="{x2}" y2="{yy}" stroke="{self.FRAME}"/>')
        self.a(f'<line x1="{x1+280}" y1="{y1+100}" x2="{x1+280}" y2="{y2}" stroke="{self.FRAME}"/>')
        self.t(x1+8, y1+18, "Infra DigiTech Pvt Ltd", 13, weight="bold", c=self.FRAME)
        self.t(x2-8, y1+18, f"Sheet {sheet} / {of}", 12, "end", c=self.FRAME)
        self.t(x1+8, y1+46, f"File: {fname}", 12, c=self.FRAME)
        self.t(x1+8, y1+74, "Title:", 11, c=self.FRAME); self.t(x1+52, y1+76, title, 15, weight="bold", c="#000")
        self.t(x1+52, y1+93, sub, 11, c="#333")
        self.t(x1+8, y1+120, "Size: A4    Date: 2026-12-07", 12, c=self.FRAME)
        self.t(x1+288, y1+120, "Rev: 1.0    COUNTDOWN_TIMER", 12, c=self.FRAME)

    # --- primitives
    def wire(self, pts, net="sig"):
        p = " ".join(f"{x},{y}" for x, y in pts)
        self.a(f'<polyline points="{p}" fill="none" stroke="{self.WIRE}" stroke-width="2"/>')

    def junction(self, x, y, net="sig"): self.a(f'<circle cx="{x}" cy="{y}" r="4" fill="{self.WIRE}"/>')

    def nc(self, x, y):
        c = "#0000c8"
        self.a(f'<path d="M{x-5},{y-5} L{x+5},{y+5} M{x-5},{y+5} L{x+5},{y-5}" stroke="{c}" stroke-width="1.8"/>')

    def glabel(self, x, y, text, d, net="sig"):
        w = 7.2*len(text) + 18
        if d == "right":   # label starts at x and extends right
            pts = f"{x},{y} {x+8},{y-9} {x+w},{y-9} {x+w},{y+9} {x+8},{y+9}"; tx, ta = x+12, "start"
        else:
            pts = f"{x},{y} {x-8},{y-9} {x-w},{y-9} {x-w},{y+9} {x-8},{y+9}"; tx, ta = x-12, "end"
        self.a(f'<polygon points="{pts}" fill="#ffffff" stroke="{self.BODY}" stroke-width="1.5"/>')
        self.t(tx, y+4, text, 11, ta, c="#840000")

    def llabel(self, x, y, text, d, net="sig"):
        self.t(x + (4 if d == "right" else -4), y-4, text, 11, "start" if d == "right" else "end", c="#000")

    def power(self, x, y, kind, net=None):
        c = self.BODY
        if kind == "GND":
            self.a(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y+10}" stroke="{c}" stroke-width="1.8"/>')
            self.a(f'<polygon points="{x-9},{y+10} {x+9},{y+10} {x},{y+20}" fill="none" stroke="{c}" stroke-width="1.8"/>')
            self.t(x, y+33, "GND", 10, "middle", c=self.TXT)
        else:
            self.a(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y-12}" stroke="{c}" stroke-width="1.8"/>')
            self.a(f'<polyline points="{x-6},{y-8} {x},{y-16} {x+6},{y-8}" fill="none" stroke="{c}" stroke-width="1.8"/>')
            self.t(x, y-21, kind, 11, "middle", c=self.TXT)

    def sym(self, x, y, w, ref, val, left, right, cls="mcu", pitch=30, nums=True, extra=None):
        n = max(len(left), len(right))
        h = (n+1)*pitch
        self.a(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{self.FILL}" stroke="{self.BODY}" stroke-width="2"/>')
        self.t(x, y-8, ref, 13, c=self.TXT); self.t(x, y+h+17, val, 13, c=self.TXT)
        if extra: self.t(x, y+h+33, extra, 11, c=self.TXT, italic=True)
        pins = {}
        for side, lst in (("L", left), ("R", right)):
            for i, p in enumerate(lst):
                if p is None: continue
                num, name = p
                py = y + (i+1)*pitch
                if side == "L":
                    self.a(f'<line x1="{x-30}" y1="{py}" x2="{x}" y2="{py}" stroke="{self.PIN}" stroke-width="1.8"/>')
                    if nums and num: self.t(x-14, py-4, num, 10, "middle", c=self.NUM)
                    self.t(x+7, py+4, name, 12, c=self.TXT); pins[name] = (x-30, py)
                else:
                    self.a(f'<line x1="{x+w}" y1="{py}" x2="{x+w+30}" y2="{py}" stroke="{self.PIN}" stroke-width="1.8"/>')
                    if nums and num: self.t(x+w+14, py-4, num, 10, "middle", c=self.NUM)
                    self.t(x+w-7, py+4, name, 12, "end", c=self.TXT); pins[name] = (x+w+30, py)
        return pins

    def res(self, x, y, ref, val):      # horizontal, x..x+60
        c = self.BODY
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+15}" y2="{y}" stroke="{c}" stroke-width="1.8"/><line x1="{x+45}" y1="{y}" x2="{x+60}" y2="{y}" stroke="{c}" stroke-width="1.8"/>')
        self.a(f'<rect x="{x+15}" y="{y-6}" width="30" height="12" fill="none" stroke="{c}" stroke-width="1.8"/>')
        self.t(x+30, y-11, ref, 11, "middle", c=self.TXT); self.t(x+30, y+21, val, 11, "middle", c=self.TXT)

    def led(self, x, y, ref, val):      # x..x+30, anode right (current flows right->left)
        c = self.BODY
        self.a(f'<polygon points="{x+24},{y-8} {x+24},{y+8} {x+8},{y}" fill="none" stroke="{c}" stroke-width="1.8"/>')
        self.a(f'<line x1="{x+8}" y1="{y-8}" x2="{x+8}" y2="{y+8}" stroke="{c}" stroke-width="1.8"/>')
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+8}" y2="{y}" stroke="{c}" stroke-width="1.8"/><line x1="{x+24}" y1="{y}" x2="{x+30}" y2="{y}" stroke="{c}" stroke-width="1.8"/>')
        self.a(f'<path d="M{x+12},{y-11} l-5,-7 M{x+18},{y-11} l-5,-7" stroke="{c}" stroke-width="1.4"/>')
        self.t(x+15, y-21, ref, 11, "middle", c=self.TXT); self.t(x+15, y+22, val, 11, "middle", c=self.TXT)

    def ant(self, x, y, ref="AE1"):
        c = self.BODY
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+30}" y2="{y}" stroke="{self.WIRE}" stroke-width="2"/>')
        self.a(f'<line x1="{x+30}" y1="{y}" x2="{x+30}" y2="{y-30}" stroke="{c}" stroke-width="1.8"/>')
        self.a(f'<polyline points="{x+18},{y-46} {x+30},{y-30} {x+42},{y-46}" fill="none" stroke="{c}" stroke-width="1.8"/><line x1="{x+30}" y1="{y-46}" x2="{x+30}" y2="{y-30}" stroke="{c}" stroke-width="1.8"/>')
        self.t(x+48, y-34, ref, 11, c=self.TXT); self.t(x+48, y-20, "SMA antenna", 11, c=self.TXT)

    def group(self, x1, y1, x2, y2, title):
        self.a(f'<rect x="{x1}" y="{y1}" width="{x2-x1}" height="{y2-y1}" fill="none" stroke="{self.NOTE}" stroke-width="1.2" stroke-dasharray="8 5"/>')
        self.t(x1+10, y1+20, title, 14, weight="bold", c=self.NOTE)

    def note(self, x, y, lines, size=12):
        for k, s in enumerate(lines): self.t(x, y + k*(size+6), s, size, c=self.NOTE)

    def notes_block(self, x, y, lines):
        self.note(x, y, lines)


class Bold(Base):
    """Bold colour look (same layout)."""
    FONT = "Arial, Helvetica, sans-serif"

    def frame(self, title, sub, sheet, of, fname):
        self.a(f'<rect width="{self.W}" height="{self.H}" fill="#ffffff"/>')
        self.a(f'<rect x="0" y="0" width="{self.W}" height="80" fill="#0d47a1"/>')
        self.t(self.W/2, 37, title, 25, "middle", "bold", "#fff"); self.t(self.W/2, 63, sub, 14, "middle", c="#bbdefb")

    def wire(self, pts, net="sig"):
        p = " ".join(f"{x},{y}" for x, y in pts)
        self.a(f'<polyline points="{p}" fill="none" stroke="{NET[net]}" stroke-width="3.4" stroke-linejoin="round" stroke-linecap="round"/>')

    def junction(self, x, y, net="sig"): self.a(f'<circle cx="{x}" cy="{y}" r="5.5" fill="{NET[net]}"/>')

    def nc(self, x, y):
        self.a(f'<path d="M{x-5},{y-5} L{x+5},{y+5} M{x-5},{y+5} L{x+5},{y-5}" stroke="#90a4ae" stroke-width="2.4"/>')

    def glabel(self, x, y, text, d, net="sig"):
        c = NET[net]; w = 7.6*len(text) + 18
        if d == "right":
            pts = f"{x},{y} {x+9},{y-12} {x+w},{y-12} {x+w},{y+12} {x+9},{y+12}"; tx, ta = x+12, "start"
        else:
            pts = f"{x},{y} {x-9},{y-12} {x-w},{y-12} {x-w},{y+12} {x-9},{y+12}"; tx, ta = x-12, "end"
        self.a(f'<polygon points="{pts}" fill="{c}" stroke="{c}"/>')
        self.t(tx, y+5, text, 12, ta, "bold", "#fff")

    llabel = glabel

    def power(self, x, y, kind, net=None):
        if kind == "GND":
            c = NET["gnd"]
            self.a(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y+10}" stroke="{c}" stroke-width="3.4"/>')
            for k, hw in enumerate((12, 8, 4)):
                self.a(f'<line x1="{x-hw}" y1="{y+10+k*6}" x2="{x+hw}" y2="{y+10+k*6}" stroke="{c}" stroke-width="3.4"/>')
        else:
            c = NET["pwr"]
            self.a(f'<line x1="{x}" y1="{y}" x2="{x}" y2="{y-11}" stroke="{c}" stroke-width="3.4"/><line x1="{x-11}" y1="{y-11}" x2="{x+11}" y2="{y-11}" stroke="{c}" stroke-width="3.4"/>')
            self.t(x, y-18, kind, 13, "middle", "bold", c)

    def sym(self, x, y, w, ref, val, left, right, cls="mcu", pitch=30, nums=True, extra=None):
        c, f = CLS[cls], TINT[cls]
        n = max(len(left), len(right)); h = (n+1)*pitch
        self.a(f'<rect x="{x}" y="{y-26}" width="{w}" height="{h+26}" rx="10" fill="{f}" stroke="{c}" stroke-width="3.5"/>')
        self.a(f'<path d="M{x+1.75},{y+6} V{y-16} Q{x+1.75},{y-24.25} {x+10},{y-24.25} H{x+w-10} Q{x+w-1.75},{y-24.25} {x+w-1.75},{y-16} V{y+6} Z" fill="{c}"/>')
        self.t(x+w/2, y-5, f"{val}", 14, "middle", "bold", "#fff")
        self.t(x+w, y+h+18, ref, 12, "end", "bold", c)
        if extra: self.t(x, y+h+18, extra, 12, c="#455a64", italic=True)
        pins = {}
        for side, lst in (("L", left), ("R", right)):
            for i, p in enumerate(lst):
                if p is None: continue
                num, name = p
                py = y + (i+1)*pitch
                if side == "L":
                    self.a(f'<line x1="{x-30}" y1="{py}" x2="{x}" y2="{py}" stroke="#263238" stroke-width="3"/>')
                    if nums and num: self.t(x-15, py-6, num, 10, "middle", "bold", c)
                    self.t(x+9, py+5, name, 13, "start", "bold"); pins[name] = (x-30, py)
                else:
                    self.a(f'<line x1="{x+w}" y1="{py}" x2="{x+w+30}" y2="{py}" stroke="#263238" stroke-width="3"/>')
                    if nums and num: self.t(x+w+15, py-6, num, 10, "middle", "bold", c)
                    self.t(x+w-9, py+5, name, 13, "end", "bold"); pins[name] = (x+w+30, py)
        return pins

    def res(self, x, y, ref, val):
        c = NET["led"]
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+60}" y2="{y}" stroke="{c}" stroke-width="3.4"/>')
        self.a(f'<rect x="{x+12}" y="{y-8}" width="36" height="16" rx="2" fill="#fff" stroke="{c}" stroke-width="3"/>')
        self.t(x+30, y-13, f"{ref} {val}", 12, "middle", "bold")

    def led(self, x, y, ref, val):
        c = NET["led"]
        self.a(f'<polygon points="{x+24},{y-10} {x+24},{y+10} {x+6},{y}" fill="{c}" stroke="{c}" stroke-width="2"/>')
        self.a(f'<line x1="{x+6}" y1="{y-10}" x2="{x+6}" y2="{y+10}" stroke="{c}" stroke-width="3.4"/>')
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+6}" y2="{y}" stroke="{c}" stroke-width="3.4"/><line x1="{x+24}" y1="{y}" x2="{x+30}" y2="{y}" stroke="{c}" stroke-width="3.4"/>')
        self.a(f'<path d="M{x+12},{y-13} l-6,-9 M{x+19},{y-13} l-6,-9" stroke="{c}" stroke-width="2"/>')
        self.t(x+15, y+26, f"{ref} {val}", 12, "middle", "bold", c)

    def ant(self, x, y, ref="AE1"):
        c = "#455a64"
        self.a(f'<line x1="{x}" y1="{y}" x2="{x+32}" y2="{y}" stroke="{c}" stroke-width="3.4"/><line x1="{x+32}" y1="{y}" x2="{x+32}" y2="{y-32}" stroke="{c}" stroke-width="3.4"/>')
        self.a(f'<polyline points="{x+16},{y-52} {x+32},{y-32} {x+48},{y-52}" fill="none" stroke="{c}" stroke-width="3.4"/><line x1="{x+32}" y1="{y-52}" x2="{x+32}" y2="{y-32}" stroke="{c}" stroke-width="3.4"/>')
        self.t(x+54, y-36, "antenna", 12, "start", "bold", c)
        self.t(x+54, y-21, "fit before power", 11, "start", "bold", "#c62828")

    def group(self, x1, y1, x2, y2, title):
        self.a(f'<rect x="{x1}" y="{y1}" width="{x2-x1}" height="{y2-y1}" rx="12" fill="none" stroke="#ff8f00" stroke-width="3" stroke-dasharray="12 7"/>')
        w = 8.4*len(title) + 24
        self.a(f'<rect x="{x1+16}" y="{y1-14}" width="{w}" height="28" rx="6" fill="#ff8f00"/>')
        self.t(x1+28, y1+5, title, 14, "start", "bold", "#fff")

    def note(self, x, y, lines, size=13):
        for k, s in enumerate(lines): self.t(x, y + k*(size+7), s, size, "start", "bold" if k == 0 and s.isupper() else "normal", "#263238")

    def notes_block(self, x, y, lines):
        w, h = max(700, 6.6*max(len(l) for l in lines) + 40), 26 + len(lines)*20
        self.a(f'<rect x="{x-14}" y="{y-26}" width="{w}" height="{h}" rx="8" fill="#fafafa" stroke="#37474f" stroke-width="2.5"/>')
        for k, s in enumerate(lines): self.t(x, y + k*20, s, 13, c="#263238")

    def legend(self, x, y, items):
        for n, c in items:
            self.a(f'<line x1="{x}" y1="{y}" x2="{x+26}" y2="{y}" stroke="{NET[c]}" stroke-width="5"/>')
            self.t(x+32, y+5, n, 12, "start", "bold"); x += 32 + 7*len(n) + 24




# ======================================================================
# 2-digit countdown P10
# ======================================================================
UNO_L = [("RST", "~RESET"), ("5V", "+5V"), ("3V3", "+3V3"), ("VIN", "VIN"), ("GND", "GND"), None,
         ("A0", "A0"), ("A1", "A1"), ("A2", "A2"), ("A3", "A3"), ("A4", "A4/SDA"), ("A5", "A5/SCL"), ("AREF", "AREF")]
UNO_R = [("D0", "D0/RX"), ("D1", "D1/TX"), ("D2", "D2"), ("D3", "D3"), ("D4", "D4"), ("D5", "D5"), ("D6", "D6"),
         ("D7", "D7"), ("D8", "D8"), ("D9", "D9"), ("D10", "D10/SS"), ("D11", "D11/MOSI"), ("D12", "D12/MISO"), ("D13", "D13/SCK")]


def pw(r, pins, name, kind, dx=-30):
    x, y = pins[name]
    r.wire([(x, y), (x+dx, y)], "gnd" if kind == "GND" else "pwr")
    r.power(x+dx, y, kind)


def ncs(r, pins, names):
    for n in names: r.nc(*pins[n])


def sheet_countdown(r):
    r.frame("2-DIGIT COUNTDOWN — UNO + 1 × P10 + ESP8266",
            "Sketches: P10 uno pgm + COUNTDOWN_ESP_2DIGIT, or coundown buzzer", 1, 1,
            "2-digit-countdown-p10")
    ux, uy = 560, 230
    u = r.sym(ux, uy, 220, "A1", "Arduino UNO R3 (ATmega328P)", UNO_L, UNO_R, "mcu", extra="DMD2 SPIDMD(1, 1) · brightness 40")
    # ---- ESP8266
    e = r.sym(1080, uy, 250, "U1", "ESP8266 (ESP-01 / NodeMCU)", [("", "TX0 / GPIO1"), ("", "RX0 / GPIO3")],
              [("", "3V3"), ("", "EN / CH_PD"), ("", "GND")], "gps", nums=False, extra="Wi-Fi AP · web page 192.168.4.1")
    r.wire([u["D0/RX"], e["TX0 / GPIO1"]], "uart")
    r.t((u["D0/RX"][0] + e["TX0 / GPIO1"][0]) / 2, u["D0/RX"][1]-5, "← SET,n · START · HOLD · RESET (9600)", 10, "middle", c="#555")
    r.nc(*e["RX0 / GPIO3"]); r.nc(*u["D1/TX"])
    x3, y3 = e["3V3"]; xe, ye = e["EN / CH_PD"]
    r.wire([(x3, y3), (x3+20, y3), (x3+20, ye), (xe, ye)], "pwr"); r.junction(x3+20, y3, "pwr")
    r.wire([(x3+20, y3), (x3+45, y3)], "pwr"); r.power(x3+45, y3, "+3V3")
    pw(r, e, "GND", "GND", 30)
    # ---- buzzer
    bz = r.sym(940, uy+60, 100, "BZ1", "Buzzer", [("", "IN"), ("", "VCC"), ("", "GND")], [], "conn", nums=False, pitch=30)
    bx, by = bz["IN"]
    r.wire([u["D2"], (u["D2"][0]+15, u["D2"][1]), (u["D2"][0]+15, by), (bx, by)], "led")
    pw(r, bz, "VCC", "+5V", -20); pw(r, bz, "GND", "GND", -20)
    # ---- P10 HUB12
    yD6 = u["D6"][1]
    j = r.sym(1080, yD6-30, 180, "J1", "P10 HUB12 input (2×8)",
              [("3", "A"), ("5", "B"), ("11", "LAT"), ("1", "OE"), None, ("13", "R"), None, ("9", "CLK")],
              [("2…16", "GND (even)"), ("7", "C"), ("15", "G")], "tft", extra="1 × P10 32 × 16 · pin 1 = arrow")
    for a, b in (("D6", "A"), ("D7", "B"), ("D8", "LAT"), ("D9", "OE"), ("D11/MOSI", "R"), ("D13/SCK", "CLK")):
        r.wire([u[a], j[b]], "lora")
    pw(r, j, "GND (even)", "GND", 30); r.nc(*j["C"]); r.nc(*j["G"])
    ncs(r, u, ["D3", "D4", "D5", "D10/SS", "D12/MISO", "~RESET", "VIN", "+3V3", "A0", "A1", "A2", "A3", "A4/SDA", "A5/SCL", "AREF"])
    pw(r, u, "+5V", "+5V"); pw(r, u, "GND", "GND")
    # ---- buzzer polarity table
    tx, ty = 90, 765
    rows = [("Sketch pair", "Buzzer on D2", "Alarm"), ("P10 uno pgm + COUNTDOWN_ESP_2DIGIT", "active LOW", "3 s fixed"),
            ("coundown buzzer (uno + esp)", "active HIGH", "0–60 s from web")]
    r.group(tx-20, ty-35, tx+640, ty+80, "BUZZER POLARITY")
    for k, (a_, b_, c_) in enumerate(rows):
        wgt = "bold" if k == 0 else "normal"
        r.t(tx, ty+10+k*26, a_, 12, weight=wgt); r.t(tx+330, ty+10+k*26, b_, 12, weight=wgt); r.t(tx+470, ty+10+k*26, c_, 12, weight=wgt)
    r.notes_block(70, 900, [
        "UNO → P10 (DMD2 SPIDMD defaults): D9 OE · D6 A · D7 B · D8 LAT · D11 R data · D13 CLK · even pins GND.",
        "ESP8266 TX0 (GPIO1) → UNO D0, 9600 baud, one way. Join GND. ESP runs on 3.3 V (EN high).",
        "Upload the UNO sketch with the ESP disconnected from D0. ESP must not print debug text on Serial.",
        "Wi-Fi: TIMER01 (P10 uno pgm pair) or DTTIMER (coundown buzzer pair), password 12345678.",
        "Buzzer: a module, or a transistor stage matching the polarity above. Panel 5 V supply not shown.",
    ])


def render(cls, fn):
    r = cls(); fn(r)
    if isinstance(r, Bold):
        r.legend(70, r.H-30, [("Power", "pwr"), ("GND", "gnd"), ("ESP → UNO serial", "uart"), ("Buzzer", "led"),
                              ("P10 signals", "lora")])
    return r.done()


if __name__ == "__main__":
    out = sys.argv[1]
    for sub in ("schematic", "circuit"): os.makedirs(os.path.join(out, sub), exist_ok=True)
    open(os.path.join(out, "schematic", "2-digit-countdown-p10.svg"), "w").write(render(KiCad, sheet_countdown))
    open(os.path.join(out, "circuit", "2-digit-countdown-p10.svg"), "w").write(render(Bold, sheet_countdown))
    print("ok")
