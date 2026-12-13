"""Perfboard layouts for the ESP32 homephone: geometry, collision check, SVG and wire lists.
Units: hole pitch (2.54 mm). Holes x=1..24 (columns), y=1..18 (rows A..R). 70x50 mm board."""
import json, math, sys
P = 2.54
COLS, ROWS = 24, 18
BX0, BX1 = 1 - (70/P - 23)/2, 24 + (70/P - 23)/2
BY0, BY1 = 1 - (50/P - 17)/2, 18 + (50/P - 17)/2
ROW = "ABCDEFGHIJKLMNOPQR"
def hole(x, y): return f"{ROW[y-1]}{x}"
def mm(v): return v / P

NETC = {"5V": "#d7263d", "5V_IN": "#f46036", "3V3": "#e2a400", "GND": "#1b1b1b", "SHK": "#2e86ab",
        "RM": "#7b2cbf", "FR": "#0f9d58", "TIP": "#8d6e63", "RING": "#5d4037", "VIN": "#00838f",
        "EAR": "#26a69a", "VOUT": "#c2185b", "TRIM": "#ad1457", "WIPER": "#ec407a", "MIC": "#f06292",
        "BR+": "#ff7043", "SDA": "#3949ab", "SCL": "#5c6bc0", "MCLK": "#6d4c41", "BCLK": "#8e24aa",
        "LRCK": "#00897b", "DOUT": "#43a047", "DIN": "#fb8c00"}

def part(name, label, body, pins, h=0, kind="rect", under_ok=False, note=""):
    return dict(name=name, label=label, body=body, pins=pins, h=h, kind=kind, under_ok=under_ok, note=note)

def line_board():
    ag_x = {1: 21, 2: 20, 3: 19, 4: 18, 5: 17, 6: 16, 7: 15, 8: 10, 9: 9, 10: 8, 11: 7, 12: 6, 13: 5, 14: 4}
    ag_net = {1: "RING", 2: "TIP", 3: "FR", 4: "RM", 5: "SHK", 9: "VIN", 10: "VOUT", 12: "GND", 13: "3V3"}
    ag_pins = [(ag_x[n], 13, ag_net.get(n, "nc"), f"pin {n}") for n in range(1, 15)]
    parts = [
        part("H1", "To ESP32 board / Pi (7-pin header)", (1.5, 1.5, 8.5, 2.5),
             [(2, 2, "5V", "5V"), (3, 2, "5V", "5V"), (4, 2, "GND", "GND"), (5, 2, "GND", "GND"),
              (6, 2, "SHK", "SHK"), (7, 2, "RM", "RM"), (8, 2, "FR", "F/R")], h=8.5),
        part("U1", "TSR 1-2433 (5 V to 3.3 V)", (3 - mm(11.6)/2, 5 - mm(7.5)/2, 3 + mm(11.6)/2, 5 + mm(7.5)/2),
             [(2, 5, "5V", "1 in"), (3, 5, "GND", "2 gnd"), (4, 5, "3V3", "3 out")], h=10.2),
        part("C1", "470 µF (stripe = −)", (2.5 - mm(4), 9 - mm(4), 2.5 + mm(4), 9 + mm(4)),
             [(2, 9, "3V3", "+"), (3, 9, "GND", "−")], h=11.5, kind="circle"),
        part("C2", "100 nF", (5.5 - mm(2.5), 11 - mm(1.5), 5.5 + mm(2.5), 11 + mm(1.5)),
             [(5, 11, "3V3", ""), (6, 11, "GND", "")], h=6),
        part("R1", "10 kΩ (bell stays off at boot)", (7 - mm(1.2), 5.5 - mm(3.15), 7 + mm(1.2), 5.5 + mm(3.15)),
             [(7, 4, "RM", ""), (7, 7, "GND", "")], h=2.5),
        part("J2", "EAR plug (headphone out)", (9.6, 3.6, 11.4, 4.4), [(10, 4, "EAR", "tip"), (11, 4, "GND", "sleeve")], h=0),
        part("C3", "10 nF", (10 - mm(1.5), 8 - mm(2.5), 10 + mm(1.5), 8 + mm(2.5)),
             [(10, 7, "EAR", ""), (10, 9, "VIN", "")], h=6),
        part("C4", "100 nF", (12 - mm(1.5), 10 - mm(2.5), 12 + mm(1.5), 10 + mm(2.5)),
             [(12, 11, "VOUT", ""), (12, 9, "TRIM", "")], h=6),
        part("RV1", "10 kΩ trimmer (your voice level)", (14 - mm(6.6)/2, 7 - mm(7)/2, 14 + mm(6.6)/2, 7 + mm(7)/2),
             [(13, 7, "TRIM", "end"), (14, 7, "WIPER", "wiper"), (15, 7, "GND", "end")], h=7),
        part("C5", "1 µF", (17 - mm(1.5), 10 - mm(2.5), 17 + mm(1.5), 10 + mm(2.5)),
             [(17, 9, "WIPER", ""), (17, 11, "MIC", "")], h=6),
        part("J3", "MIC plug (mic in)", (13.6, 10.6, 15.4, 11.4), [(14, 11, "MIC", "tip"), (15, 11, "GND", "sleeve")], h=0),
        part("D1", "DF04M bridge", (18.5 - mm(8.4)/2, 4 - mm(6.5)/2, 18.5 + mm(8.4)/2, 4 + mm(6.5)/2),
             [(17, 3, "TIP", "~"), (17, 5, "RING", "~"), (20, 3, "BR+", "+"), (20, 5, "GND", "−")], h=5),
        part("D2", "P6KE82A clamp (stands up, stripe down)", (22 - mm(1.8), 3 - mm(1.8), 22 + mm(1.8), 3 + mm(1.8)),
             [(22, 3, "BR+", "stripe"), (22, 5, "GND", "")], h=10, kind="circle"),
        part("J4", "Phone line (screw terminal to TAE socket)", (23 - mm(3.2), 7, 23 + mm(4.4), 11),
             [(23, 8, "TIP", "a"), (23, 10, "RING", "b")], h=10),
        part("U2", "AG1171 in two 7-pin sockets (label faces the board edge)", (0.5, 12.5, 24.5, 13.5), ag_pins, h=8.5),
        part("U2b", "AG1171 component side (12 mm, nothing tall under it)", (0.5, 13.5, 24.5, 13 + mm(12)), [], h=99,
             kind="ghost"),
    ]
    return dict(name="line", title="Line board", parts=parts)

def brain_board():
    j1 = {1: ("3V3", "3V3"), 2: ("3V3", "3V3"), 3: ("nc", "RST"), 4: ("SHK", "4"), 5: ("RM", "5"), 6: ("FR", "6"),
          7: ("nc", "7"), 8: ("MCLK", "15"), 9: ("BCLK", "16"), 10: ("LRCK", "17"), 11: ("DOUT", "18"),
          12: ("DIN", "8"), 13: ("nc", "3"), 14: ("nc", "46"), 15: ("SDA", "9"), 16: ("SCL", "10"),
          17: ("nc", "11"), 18: ("nc", "12"), 19: ("nc", "13"), 20: ("nc", "14"), 21: ("5V", "5V"), 22: ("GND", "G")}
    j3 = ["G", "TX", "RX", "1", "2", "42", "41", "40", "39", "38", "37", "36", "35", "0", "45", "48", "47", "21",
          "20", "19", "G", "G"]
    parts = [
        part("DK", "ESP32-S3-DevKitC-1 (USB ports overhang the left edge)", (12.5 - mm(62.74)/2, 1.5, 12.5 + mm(62.74)/2, 11.5),
             [], h=99, kind="ghost"),
        part("X1", "22-pin socket for J1", (1.5, 1.5, 23.5, 2.5),
             [(24 - p, 2, j1[p][0], j1[p][1]) for p in range(1, 23)], h=8.5),
        part("X2", "22-pin socket for J3 (holds the board, no wires)", (1.5, 10.5, 23.5, 11.5),
             [(24 - p, 11, "nc", j3[p-1]) for p in range(1, 23)], h=8.5),
        part("J1", "5 V in (screw terminal)", (2 - mm(7.6), 12, 2 + mm(1.4), 16),
             [(2, 13, "5V_IN", "+5V"), (2, 15, "GND", "GND")], h=10),
        part("JP1", "Power link: out = USB only", (3.5, 12.5, 5.5, 13.5), [(4, 13, "5V_IN", ""), (5, 13, "5V", "")], h=8.5),
        part("H2", "To audio module (5-pin)", (4.5, 15.5, 9.5, 16.5),
             [(5, 16, "GND", "GND"), (6, 16, "5V", "5V"), (7, 16, "3V3", "3V3"), (8, 16, "SCL", "SCL"), (9, 16, "SDA", "SDA")], h=8.5),
        part("H3", "To audio module (5-pin)", (11.5, 15.5, 16.5, 16.5),
             [(12, 16, "DIN", "DIN"), (13, 16, "DOUT", "DOUT"), (14, 16, "LRCK", "LRCK"), (15, 16, "BCLK", "BCLK"), (16, 16, "MCLK", "MCLK")], h=8.5),
        part("H4", "To line board (7-pin)", (17.5, 15.5, 24.5, 16.5),
             [(18, 16, "FR", "F/R"), (19, 16, "RM", "RM"), (20, 16, "SHK", "SHK"), (21, 16, "GND", "GND"),
              (22, 16, "GND", "GND"), (23, 16, "5V", "5V"), (24, 16, "5V", "5V")], h=8.5),
    ]
    return dict(name="brain", title="ESP32 board", parts=parts)

def overlap(a, b):
    return a[0] < b[2] - 1e-6 and b[0] < a[2] - 1e-6 and a[1] < b[3] - 1e-6 and b[1] < a[3] - 1e-6

def check(board):
    errs = []
    ps = board["parts"]
    used = {}
    for p in ps:
        for (x, y, net, _) in p["pins"]:
            if not (1 <= x <= COLS and 1 <= y <= ROWS): errs.append(f"{p['name']} pin off grid {x},{y}")
            if (x, y) in used: errs.append(f"hole {hole(x,y)} used by {used[(x,y)]} and {p['name']}")
            used[(x, y)] = p["name"]
    for i, a in enumerate(ps):
        for b in ps[i+1:]:
            if not overlap(a["body"], b["body"]): continue
            ghost = [q for q in (a, b) if q["kind"] == "ghost"]
            if ghost:
                other = b if ghost[0] is a else a
                if ghost[0]["name"] == "DK" and other["h"] <= 8.5: continue      # under the DevKit: low parts only
                if ghost[0]["name"] == "U2b" and other["name"] == "U2": continue
                if ghost[0]["name"] == "DK" and other["name"].startswith("X"): continue
            errs.append(f"{a['name']} overlaps {b['name']}")
    return errs

def nets(board):
    n = {}
    for p in board["parts"]:
        for (x, y, net, lab) in p["pins"]:
            if net == "nc": continue
            n.setdefault(net, []).append((x, y, p["name"], lab))
    return n

def mst(points):
    if len(points) < 2: return []
    inside, edges = [points[0]], []
    rest = points[1:]
    while rest:
        best = min(((a, b) for a in inside for b in rest),
                   key=lambda e: abs(e[0][0]-e[1][0]) + abs(e[0][1]-e[1][1]))
        edges.append(best); inside.append(best[1]); rest.remove(best[1])
    return edges

def wires(board):
    out = []
    for net, pts in nets(board).items():
        if len(pts) < 2: continue
        for a, b in mst(pts):
            if (a[0], a[1]) == (b[0], b[1]): continue
            out.append(dict(net=net, a=a, b=b))
    return out

def svg(board, scale=26):
    W = (BX1 - BX0 + 2.2) * scale; H = (BY1 - BY0 + 3.0) * scale
    ox, oy = (1.4 - BX0) * scale, (2.0 - BY0) * scale
    X = lambda v: ox + (v - 0) * scale - scale  # hole 1 -> ox
    Y = lambda v: oy + (v - 0) * scale - scale
    s = [f'<svg viewBox="0 0 {W:.0f} {H:.0f}" xmlns="http://www.w3.org/2000/svg" role="img" '
         f'aria-label="{board["title"]} layout, top view" font-family="Inter,system-ui,sans-serif">']
    s.append(f'<rect x="{X(BX0):.1f}" y="{Y(BY0):.1f}" width="{(BX1-BX0)*scale:.1f}" height="{(BY1-BY0)*scale:.1f}" rx="6" fill="#d9c79a" stroke="#a8915a"/>')
    for x in range(1, COLS+1):
        s.append(f'<text x="{X(x):.1f}" y="{Y(BY0)-5:.1f}" font-size="10" text-anchor="middle" fill="currentColor">{x}</text>')
    for y in range(1, ROWS+1):
        s.append(f'<text x="{X(BX0)-6:.1f}" y="{Y(y)+3.5:.1f}" font-size="10" text-anchor="end" fill="currentColor">{ROW[y-1]}</text>')
        for x in range(1, COLS+1):
            s.append(f'<circle cx="{X(x):.1f}" cy="{Y(y):.1f}" r="{scale*0.22:.1f}" fill="#c98b4a" stroke="#8a5a2b" stroke-width="0.8"/>'
                     f'<circle cx="{X(x):.1f}" cy="{Y(y):.1f}" r="{scale*0.09:.1f}" fill="#4a3b22"/>')
    for w in wires(board):
        a, b = w["a"], w["b"]
        s.append(f'<line x1="{X(a[0]):.1f}" y1="{Y(a[1]):.1f}" x2="{X(b[0]):.1f}" y2="{Y(b[1]):.1f}" stroke="{NETC[w["net"]]}" '
                 f'stroke-width="3" stroke-linecap="round" stroke-dasharray="7 4" opacity="0.8"/>')
    for p in board["parts"]:
        x0, y0, x1, y1 = p["body"]
        if p["kind"] == "ghost":
            s.append(f'<rect x="{X(x0):.1f}" y="{Y(y0):.1f}" width="{(x1-x0)*scale:.1f}" height="{(y1-y0)*scale:.1f}" rx="4" '
                     f'fill="#2b5d8a" fill-opacity="0.10" stroke="#2b5d8a" stroke-dasharray="4 3"/>')
            s.append(f'<text x="{X((x0+x1)/2):.1f}" y="{Y(y0)+(14 if p["name"]=="U2b" else -4):.1f}" font-size="11" text-anchor="middle" fill="#1f4a70">{p["label"]}</text>')
            continue
        if p["kind"] == "circle":
            s.append(f'<circle cx="{X((x0+x1)/2):.1f}" cy="{Y((y0+y1)/2):.1f}" r="{(x1-x0)/2*scale:.1f}" fill="#33415c" fill-opacity="0.55" stroke="#1c2536"/>')
        else:
            s.append(f'<rect x="{X(x0):.1f}" y="{Y(y0):.1f}" width="{(x1-x0)*scale:.1f}" height="{(y1-y0)*scale:.1f}" rx="3" '
                     f'fill="#33415c" fill-opacity="{0.18 if p["h"]==0 else 0.55}" stroke="#1c2536"/>')
        for (x, y, net, lab) in p["pins"]:
            c = NETC.get(net, "#9e9e9e")
            s.append(f'<circle cx="{X(x):.1f}" cy="{Y(y):.1f}" r="{scale*0.26:.1f}" fill="{c}" stroke="#fff" stroke-width="1.2"/>')
    # pin labels for headers
    return "\n".join(s)

def label_layer(board, scale=26):
    ox, oy = (1.4 - BX0) * scale, (2.0 - BY0) * scale
    X = lambda v: ox + v * scale - scale
    Y = lambda v: oy + v * scale - scale
    s = []
    for p in board["parts"]:
        if p["kind"] == "ghost": continue
        x0, y0, x1, y1 = p["body"]
        s.append(f'<text x="{X((x0+x1)/2):.1f}" y="{Y((y0+y1)/2)+4:.1f}" font-size="11" font-weight="700" text-anchor="middle" '
                 f'fill="#fff" stroke="#1c2536" stroke-width="3" paint-order="stroke">{p["name"]}</text>')
    return "\n".join(s) + "\n</svg>"

if __name__ == "__main__":
    res = {}
    for b in (line_board(), brain_board()):
        e = check(b)
        print(b["name"], "collisions:", e or "none", file=sys.stderr)
        res[b["name"]] = dict(svg=svg(b) + label_layer(b),
            parts=[dict(name=p["name"], label=p["label"]) for p in b["parts"] if p["kind"] != "ghost"],
            wires=[dict(net=w["net"], a=hole(w["a"][0], w["a"][1]), an=f'{w["a"][2]} {w["a"][3]}'.strip(),
                        b=hole(w["b"][0], w["b"][1]), bn=f'{w["b"][2]} {w["b"][3]}'.strip(),
                        mm=round((abs(w["a"][0]-w["b"][0]) + abs(w["a"][1]-w["b"][1])) * P)) for w in wires(b)],
            netc=NETC)
    json.dump(res, open(sys.argv[1] if len(sys.argv) > 1 else "boards.json", "w"))
