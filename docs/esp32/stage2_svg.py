"""Draws the ESP32 breadboard (build stage 2): the top of the stage-1 breadboard with the
DevKitC in place of the T-Cobbler. Output: site/src/assets/esp32/stage2.svg"""
import sys
P = 22                                   # px per hole
COLS = "abcdefghij"
def cx(c):                               # column letter or rail -> x
    base = {"T+": 0, "T-": 1, "B+": 16, "B-": 17}
    if c in base: return 40 + base[c] * P
    i = COLS.index(c)
    return 40 + (3 + i + (2 if i >= 5 else 0)) * P
def cy(r): return 46 + (r - 1) * P
def at(h):
    if h[:2] in ("T+", "T-", "B+", "B-"): return cx(h[:2]), cy(int(h[2:]))
    return cx(h[0]), cy(int(h[1:]))
ROWS = 36
W, H = 1000, cy(ROWS) + 40
s = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" font-family="Inter,system-ui,sans-serif" font-size="12">',
     f'<rect width="{W}" height="{H}" rx="10" fill="#fbfaf7"/>',
     f'<rect x="{cx("T+")-16}" y="{cy(1)-22}" width="{cx("B-")-cx("T+")+32}" height="{cy(ROWS)-cy(1)+36}" rx="8" fill="#f1efe9" stroke="#c9c4b8"/>']
for c, col in (("T+", "#d7263d"), ("T-", "#1b5e9e"), ("B+", "#d7263d"), ("B-", "#1b5e9e")):
    s.append(f'<line x1="{cx(c)}" y1="{cy(1)-12}" x2="{cx(c)}" y2="{cy(ROWS)+8}" stroke="{col}" stroke-width="1.5" opacity=".5"/>')
for c in COLS: s.append(f'<text x="{cx(c)}" y="{cy(1)-26}" text-anchor="middle" fill="#555">{c}</text>')
for r in range(1, ROWS + 1):
    s.append(f'<text x="{cx("T+")-24}" y="{cy(r)+4}" text-anchor="end" fill="#888" font-size="10">{r}</text>')
    for c in list(COLS) + ["T+", "T-", "B+", "B-"]:
        x, y = cx(c), cy(r)
        s.append(f'<rect x="{x-4}" y="{y-4}" width="8" height="8" rx="1.5" fill="#cfcac0"/>')
# already on the board from stage 1 (grey): regulator, AG1171 top
s.append(f'<rect x="{cx("c")-9}" y="{cy(25)-9}" width="{cx("e")-cx("c")+18}" height="{cy(29)-cy(25)+18}" rx="3" fill="#9aa0a6" opacity=".55"/>'
         f'<text x="{cx("d")}" y="{cy(27)+4}" text-anchor="middle" fill="#333" font-size="11">regulator</text>')
s.append(f'<rect x="{cx("h")-9}" y="{cy(29)-6}" width="{cx("B-")-cx("h")+18}" height="{cy(ROWS)-cy(29)+20}" rx="3" fill="#2e7d32" opacity=".35"/>'
         f'<text x="{cx("h")+10}" y="{cy(31)+4}" fill="#1b4d1e" font-size="11" font-weight="600">AG1171</text>')
for r, lab in ((32, "pin 3 F/R"), (33, "pin 4 RM"), (34, "pin 5 SHK")):
    s.append(f'<circle cx="{cx("j")}" cy="{cy(r)}" r="5" fill="#2e7d32"/>')
# the DevKitC: pins in b and i, rows 1-22, USB over the top edge
s.append(f'<rect x="{cx("b")-14}" y="{cy(1)-36}" width="{cx("i")-cx("b")+28}" height="{cy(22)-cy(1)+80}" rx="6" fill="#1f2a3c" opacity=".88"/>'
         f'<rect x="{cx("c")}" y="{cy(1)-50}" width="26" height="20" rx="3" fill="#9e9e9e"/><rect x="{cx("g")-6}" y="{cy(1)-50}" width="26" height="20" rx="3" fill="#9e9e9e"/>'
         f'<text x="{(cx("b")+cx("i"))/2}" y="{cy(9)}" text-anchor="middle" fill="#fff" font-weight="700" font-size="14">ESP32-S3-DevKitC-1</text>'
         f'<text x="{(cx("b")+cx("i"))/2}" y="{cy(10)+2}" text-anchor="middle" fill="#cfd6e4">USB ports at the top</text>'
         f'<text x="{(cx("b")+cx("i"))/2}" y="{cy(11)+4}" text-anchor="middle" fill="#cfd6e4">J1 pins in column i</text>')
J1 = {1: "GND", 2: "5V", 7: "IO10", 8: "IO9", 11: "IO8", 12: "IO18", 13: "IO17", 14: "IO16", 15: "IO15", 17: "IO6", 18: "IO5", 19: "IO4", 22: "3V3"}
for r in range(1, 23):
    for c in "bi":
        s.append(f'<circle cx="{cx(c)}" cy="{cy(r)}" r="4.5" fill="#e0b040"/>')
    if r in J1:
        s.append(f'<text x="{cx("i")-10}" y="{cy(r)+4}" text-anchor="end" fill="#ffd77a" font-size="10.5" font-weight="600">{J1[r]}</text>')
def wire(a, b, col, w=3.5, dash=""):
    (x1, y1), (x2, y2) = (at(a) if isinstance(a, str) else a), (at(b) if isinstance(b, str) else b)
    mx = max(x1, x2) + 18 if abs(y1 - y2) > P * 2 else (x1 + x2) / 2
    d = f'M{x1},{y1} C{mx},{y1} {mx},{y2} {x2},{y2}' if abs(y1 - y2) > P * 2 else f'M{x1},{y1} L{x2},{y2}'
    s.append(f'<path d="{d}" fill="none" stroke="{col}" stroke-width="{w}" stroke-linecap="round" {dash}/>')
    for x, y in ((x1, y1), (x2, y2)): s.append(f'<circle cx="{x}" cy="{y}" r="4" fill="{col}"/>')
# moved stage-1 wires (numbered 1-3), new wires
wire("j19", "g34", "#2e86ab"); wire("j18", "g33", "#7b2cbf"); wire("j17", "g32", "#0f9d58")
s.append(f'<path d="M{cx("g")},{cy(33)} C{cx("e")},{cy(33)+30} {cx("T-")+30},{cy(33)+30} {cx("T-")},{cy(35)}" fill="none" stroke="#795548" stroke-width="3" stroke-dasharray="2 4"/>'
         f'<text x="{cx("a")}" y="{cy(36)+4}" fill="#5d4037" font-size="11">10 kΩ, g33 → left − rail</text>')
wire("j1", "B-3", "#1b1b1b"); wire("j2", "h25", "#f46036", 4.5); wire("g25", "b26", "#d7263d")
s.append(f'<text x="{cx("e")+4}" y="{cy(25)+4}" text-anchor="end" fill="#b71c1c" font-size="11" font-weight="600">5 V row →</text>')
for c in "fghij": s.append(f'<rect x="{cx(c)-6}" y="{cy(25)-6}" width="12" height="12" rx="2" fill="none" stroke="#d7263d" stroke-width="1.5"/>')
# supply capacitors: 220 µF at the regulator input (a26 to left − rail), 100 nF at the 5 V row (j25 to right − rail)
x0, y0 = at("a26"); x1, _ = at("T-26")
s.append(f'<circle cx="{(x0+x1)/2}" cy="{y0+14}" r="11" fill="#33415c"/><text x="{(x0+x1)/2}" y="{y0+18}" text-anchor="middle" fill="#fff" font-size="9">220µ</text>'
         f'<line x1="{x0}" y1="{y0}" x2="{(x0+x1)/2+4}" y2="{y0+8}" stroke="#33415c" stroke-width="2"/><line x1="{x1}" y1="{y0}" x2="{(x0+x1)/2-4}" y2="{y0+8}" stroke="#33415c" stroke-width="2"/>')
x0, y0 = at("j25"); x1, _ = at("B-25")
s.append(f'<path d="M{x0},{y0} C{x0},{y0-16} {x1},{y0-16} {x1},{y0}" fill="none" stroke="#e2a400" stroke-width="3"/><text x="{(x0+x1)/2}" y="{y0-14}" text-anchor="middle" fill="#8a6500" font-size="9">100n</text>')
# off-board: audio module and USB-C
bx = cx("B-") + 90
mod = [("j7", "SCL", 18), ("j8", "SDA", 17), ("j11", "I²S in", 26), ("j12", "I²S out", 23), ("j13", "LRCK", 21),
       ("j14", "BCLK", 24), ("j15", "MCLK", 22), ("i25", "5V", 28), ("B+20", "3V3", 12), ("T-36", "GND (left − rail, by the plugs)", 1)]
top = cy(4)
s.append(f'<rect x="{bx}" y="{top-30}" width="270" height="{len(mod)*P+44}" rx="10" fill="#eceff1" stroke="#90a4ae"/>'
         f'<text x="{bx+14}" y="{top-10}" font-weight="700" fill="#263238">Audio module (M-Bus pin)</text>')
for i, (h, name, pin) in enumerate(mod):
    y = top + 10 + i * P
    x0, y0 = at(h)
    s.append(f'<path d="M{x0},{y0} C{x0+60},{y0} {bx-60},{y} {bx},{y}" fill="none" stroke="#546e7a" stroke-width="2.2"/>'
             f'<circle cx="{x0}" cy="{y0}" r="3.5" fill="#546e7a"/>'
             f'<text x="{bx+14}" y="{y+4}" fill="#263238">{name}</text><text x="{bx+210}" y="{y+4}" text-anchor="end" fill="#546e7a" font-weight="600" dx="40">{pin}</text>')
uy = cy(27)
s.append(f'<rect x="{bx}" y="{uy-16}" width="230" height="64" rx="10" fill="#fff3e0" stroke="#ef6c00"/>'
         f'<text x="{bx+14}" y="{uy+4}" font-weight="700" fill="#e65100">USB-C breakout ← 5 V charger</text>'
         f'<text x="{bx+14}" y="{uy+24}" fill="#6d4c41">VBUS → f25 · GND → right − rail</text>')
x0, y0 = at("f25"); s.append(f'<path d="M{x0},{y0} C{x0+40},{y0-30} {bx-80},{uy} {bx},{uy}" fill="none" stroke="#ef6c00" stroke-width="2.5"/>')
x0, y0 = at("B-26"); s.append(f'<path d="M{x0},{y0} C{x0+40},{y0} {bx-60},{uy+20} {bx},{uy+20}" fill="none" stroke="#1b1b1b" stroke-width="2.5"/>')
# legend
ly = cy(31)
for i, (col, txt) in enumerate((("#2e86ab", "SHK: j19 → g34 (moved from the T-Cobbler)"), ("#7b2cbf", "RM: j18 → g33 (moved)"),
                                ("#0f9d58", "F/R: j17 → g32 (moved)"), ("#d7263d", "5 V: g25 → b26, the regulator (moved)"),
                                ("#1b1b1b", "Ground: j1 → right − rail (new)"), ("#f46036", "Power link: j2 → h25. Pull it before plugging in the laptop"))):
    s.append(f'<line x1="{bx}" y1="{ly+i*20}" x2="{bx+22}" y2="{ly+i*20}" stroke="{col}" stroke-width="4"/>'
             f'<text x="{bx+30}" y="{ly+i*20+4}" fill="#263238" font-size="11.5">{txt}</text>')
s.append("</svg>")
open(sys.argv[1], "w").write("\n".join(s))
