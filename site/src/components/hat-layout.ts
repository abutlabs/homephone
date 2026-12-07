// The soldered line board, as data: every part and wire on the Perma-Proto HAT, which build step
// adds it, and which instruction number in that step it belongs to. HatLayout.astro draws it and
// checks it at build time; solder.mdx describes the same holes in words.
//
// Same circuit as the breadboard (board-layout.ts). The geometry is in hat-geometry.ts.
//
// Where things go, and why:
// - The AG1171 stands in row J along the bottom edge, pin 1 in J23 and its label facing the
//   bottom edge (datasheet §9: pin 1 is right-most when you face the label). Its body is 61 mm
//   long and up to 12 mm thick, so it covers rows H–I and the bottom rails along the whole
//   board; we keep every hole within 6.5 mm of the pin row free. Each pin's strip is reachable
//   at F and G, on the header side, so nothing has to pass under the module except two short
//   rail links soldered before it goes in.
// - Power: +5 V exists only on the bottom rail, so a 2.54 mm link brings it into column 4. The
//   regulator stands in F2–F4 with its body over the gap. 3.3 V runs along row G to pin 13.
// - The capacitors, the trimmer and the Pi wires live in the upper block; short links carry
//   each signal across the gap from F to E.
// - The DF04M straddles the gap at columns 13–15, like a chip across a breadboard's channel,
//   its + and − toward the header.
// - Only the phone line has a screw terminal: the line comes from the TAE socket on the box.
//   The audio wires are the jumper wires already screwed into the two 3.5 mm plugs (step 6);
//   the plugs pull out of the sound card, so their board ends solder straight in.
// - Never anything in the +3V rail (row "T+"): that's the Pi's own 3.3 V, not the regulator's.

import { type Hole, colX, exists, pos, strip, ROW_Y, RAIL_Y, NOTCH } from './hat-geometry.ts';

export type Net = 'v5' | 'v33' | 'gnd' | 'shk' | 'rm' | 'fr' | 'tip' | 'ring' | 'audio' | 'bp';
type Base = { step: number; n: number; label: string; why: string; id: string };
export type Item = Base & (
  | { kind: 'ag1171' }
  | { kind: 'socket'; cols: [number, number] }
  /** Legs left to right: 3.3 V out, ground, input. Printed side toward the header. */
  | { kind: 'regulator'; holes: [Hole, Hole, Hole] }
  /** A link of solid wire. `via` bends it (mm). `under`: passes under the AG1171's overhang. */
  | { kind: 'wire'; from: Hole; to: Hole; net: Net; via?: [number, number][]; under?: boolean }
  /** `from` is + on a polar cap. `body` is where the body sits (mm), when not between the legs. */
  | { kind: 'cap'; from: Hole; to: Hole; value: string; polar?: boolean; body?: [number, number] }
  /** Legs left to right; the middle one is the wiper. */
  | { kind: 'trimmer'; holes: [Hole, Hole, Hole] }
  | { kind: 'bridge'; pins: Record<'~1' | '~2' | '+' | '-', Hole> }
  /** Stands on its plain end; the striped end's lead loops over to `stripe`. */
  | { kind: 'tvs'; stripe: Hole; plain: Hole }
  | { kind: 'terminal'; pins: [Hole, Hole]; names: [string, string] }
  /** An audio cable soldered straight in: tip and sleeve. */
  | { kind: 'cable'; tip: Hole; sleeve: Hole; name: string; colour: string }
);

/** AG1171 pin → column, in row J. */
export const agColumn = (pin: number) => (pin <= 7 ? 24 - pin : 20 - pin);
export const AG_ROW = 'J';
/** How far the AG1171's body reaches either side of its pins (mm), as a worst case. */
export const AG_REACH = 6.5;

/** Body sizes, mm. */
export const SIZE = {
  reg: { along: 3.3, front: 5.5, back: 2.0 },      // Traco TSR 1: 11.7 × 7.5
  elec: 4.0,                                       // 470 µF: 8 mm across
  cer: { w: 4.3, t: 2.5 },                         // radial ceramic
  trim: { w: 6.6, h: 7.0 },                        // Bourns 3362P
  bridge: { w: 8.5, h: 6.5 },                      // DF04M
  tvs: 1.8,                                        // P6KE82A standing: 3.6 mm across
  terminal: { w: 10.16, h: 8.0 },                  // Phoenix 1729128
} as const;

const gap = (ROW_Y.E + ROW_Y.F) / 2;

export const ITEMS: Item[] = [
  // ---- Step 1: power
  { id: 'tap5', kind: 'wire', step: 1, n: 1, from: 'B+4', to: 'J4', net: 'v5', under: true,
    label: '+5V rail (column 4) → J4: a 2.54 mm link',
    why: 'The Pi\'s 5 V reaches this board only on the bottom +5V rail. This link brings it into column 4\'s lower strip, where the regulator\'s input leg goes. The AG1171 will hang over it later, so it goes in first.' },
  { id: 'tapG', kind: 'wire', step: 1, n: 1, from: 'B-3', to: 'J3', net: 'gnd', under: true,
    label: 'Bottom GND rail (column 3) → J3: insulated, it crosses the +5V rail',
    why: 'Ground for the regulator, from the bottom GND rail. On its way it passes over the +5V rail\'s hole in column 3, so the insulation must stay on there: a bare wire would short 5 V to ground.' },
  { id: 'reg', kind: 'regulator', step: 1, n: 2, holes: ['F2', 'F3', 'F4'],
    label: 'Regulator legs in F2, F3, F4 (3.3 V out, ground, input), printed side toward the header',
    why: 'The regulator turns the Pi\'s 5 V into the steady 3.3 V the AG1171 runs on, without loading the Pi\'s own small 3.3 V supply. Its body leans over the gap between the blocks.' },
  { id: 'w33', kind: 'wire', step: 1, n: 3, from: 'G2', to: 'G7', net: 'v33',
    label: 'G2 → G7: the regulator\'s 3.3 V along row G',
    why: 'Column 7\'s lower strip is where AG1171 pin 13, its power input, will sit. This wire brings it the regulator\'s 3.3 V.' },
  { id: 'up33', kind: 'wire', step: 1, n: 3, from: 'F7', to: 'E7', net: 'v33',
    label: 'F7 → E7: 3.3 V across the gap',
    why: 'The capacitors don\'t fit beside the AG1171, so this link carries the 3.3 V up into column 7\'s upper strip, where they do.' },
  { id: 'upG', kind: 'wire', step: 1, n: 4, from: 'F8', to: 'E8', net: 'gnd',
    label: 'F8 → E8: the AG1171\'s ground across the gap',
    why: 'Column 8\'s lower strip will hold AG1171 pin 12, its ground. This link and the next join it to the Pi\'s ground.' },
  { id: 'gnd8', kind: 'wire', step: 1, n: 4, from: 'A8', to: 'T-8', net: 'gnd',
    label: 'A8 → GND rail (column 8)',
    why: 'The GND rail along the top is the Pi\'s ground. Joining column 8 to it gives the AG1171 the same ground as the Pi, so the Pi can read its signals.' },
  { id: 'c470', kind: 'cap', step: 1, n: 5, from: 'C5', to: 'C4', value: '470µ', polar: true,
    label: '470 µF: long leg in C5, striped leg in C4. Squeeze the legs together a little to fit',
    why: 'A small reservoir: ringing draws bursts of current, and this keeps the 3.3 V from sagging while the bell rings.' },
  { id: 'l33', kind: 'wire', step: 1, n: 5, from: 'A5', to: 'B7', net: 'v33',
    label: 'A5 → B7: 3.3 V to the 470 µF\'s long leg',
    why: 'This joins the 470 µF\'s + strip (column 5) to the 3.3 V in column 7.' },
  { id: 'lg4', kind: 'wire', step: 1, n: 5, from: 'A4', to: 'T-4', net: 'gnd',
    label: 'A4 → GND rail (column 4)',
    why: 'This grounds the 470 µF\'s striped leg.' },
  { id: 'c100p', kind: 'cap', step: 1, n: 6, from: 'A7', to: 'T-7', value: '100n',
    label: '100 nF from A7 to the GND rail (column 7)',
    why: 'It soaks up fast electrical noise on the 3.3 V, which keeps the AG1171 stable and the line quiet.' },

  // ---- Step 2: the AG1171 socket and the Pi wires
  { id: 'sockR', kind: 'socket', step: 2, n: 1, cols: [17, 23],
    label: 'A 7-pin socket piece in J17–J23',
    why: 'The AG1171\'s pins come in two groups of seven with a gap, so its socket is two pieces. It plugs in and is never soldered: no heat on the most expensive part, and it lifts out.' },
  { id: 'sockL', kind: 'socket', step: 2, n: 1, cols: [6, 12],
    label: 'A 7-pin socket piece in J6–J12',
    why: 'The second group of seven. Columns 13–16 stay empty: that\'s the gap between pins 7 and 8, over the camera slot.' },
  { id: 'upShk', kind: 'wire', step: 2, n: 2, from: 'F19', to: 'E17', net: 'shk',
    label: 'F19 → E17: SHK (pin 5) across the gap',
    why: 'SHK goes high when the handset is lifted and flickers as the dial turns. The link moves it two columns left, out of the way of the phone-line terminal in the corner.' },
  { id: 'upRm', kind: 'wire', step: 2, n: 2, from: 'F20', to: 'E18', net: 'rm',
    label: 'F20 → E18: RM (pin 4) across the gap',
    why: 'The Pi sets RM high to put the AG1171 into ringing mode.' },
  { id: 'upFr', kind: 'wire', step: 2, n: 2, from: 'F21', to: 'E19', net: 'fr',
    label: 'F21 → E19: F/R (pin 3) across the gap',
    why: 'While ringing, the Pi flips F/R 25 times a second; that makes the AC voltage that rings the bell.' },
  { id: 'g17', kind: 'wire', step: 2, n: 3, from: 'A17', to: '#17', net: 'shk', via: [[colX(17), 43.3], [14.986, 43.3]],
    label: 'A17 → the breakout hole printed #17 (GPIO17)',
    why: 'The Pi reads SHK on GPIO17. The breakout hole is joined to that header pin by the board itself.' },
  { id: 'g27', kind: 'wire', step: 2, n: 3, from: 'A18', to: '#27', net: 'rm', via: [[colX(18), 44.5], [20.066, 44.5]],
    label: 'A18 → the breakout hole printed #27 (GPIO27)',
    why: 'The Pi drives RM from GPIO27.' },
  { id: 'g22', kind: 'wire', step: 2, n: 3, from: 'A19', to: '#22', net: 'fr', via: [[colX(19), 45.7], [22.606, 45.7]],
    label: 'A19 → the breakout hole printed #22 (GPIO22)',
    why: 'The Pi drives F/R from GPIO22.' },
  { id: 'ag', kind: 'ag1171', step: 2, n: 4,
    label: 'Push the AG1171 in: pin 1 in J23, label facing the bottom edge',
    why: 'The AG1171 plays the telephone exchange: it powers the line, rings the bell and reports the hook and dial to the Pi. Backwards still fits, so check the printed 1 is over J23.' },

  // ---- Step 3: the phone line and protection
  { id: 'upTip', kind: 'wire', step: 3, n: 1, from: 'F22', to: 'E21', net: 'tip',
    label: 'F22 → E21: TIP (pin 2) across the gap',
    why: 'TIP is one of the two wires of the phone line. The link puts it in column 21, two columns from RING, the spacing of the screw terminal\'s legs.' },
  { id: 'upRing', kind: 'wire', step: 3, n: 1, from: 'F23', to: 'E23', net: 'ring',
    label: 'F23 → E23: RING (pin 1) across the gap',
    why: 'RING is the other wire of the phone line.' },
  { id: 'tline', kind: 'terminal', step: 3, n: 2, pins: ['A21', 'A23'], names: ['TIP', 'RING'],
    label: 'Screw terminal: legs in A21 (TIP) and A23 (RING), wire openings toward the header',
    why: 'The two wires from the TAE socket on the box screw in here, so the board lifts out without cutting anything. TIP goes to the socket\'s terminal 1, RING to terminal 2.' },
  { id: 'df', kind: 'bridge', step: 3, n: 3, pins: { '-': 'E13', '+': 'E15', '~1': 'F13', '~2': 'F15' },
    label: 'DF04M across the gap: − in E13, + in E15, the two ~ legs in F13 and F15',
    why: 'The bridge turns the line\'s voltage, whichever way round it swings, into one polarity, so one protection diode covers both directions. Its + and − legs face the header; the + is marked on the body.' },
  { id: 'gnd13', kind: 'wire', step: 3, n: 4, from: 'A13', to: 'T-13', net: 'gnd',
    label: 'A13 → GND rail (column 13)',
    why: 'This ties the bridge\'s − to ground, so the protection diode has something to clamp against.' },
  { id: 'tvs', kind: 'tvs', step: 3, n: 4, stripe: 'C15', plain: 'C13',
    label: 'P6KE82A standing in C13 (plain end down), striped end bent over into C15',
    why: 'If a spike pushes the line above about 82 V, well over the ringing voltage, this diode shorts it to ground before it can reach the AG1171. The stripe goes to the bridge\'s +, in column 15.' },
  { id: 'wTip', kind: 'wire', step: 3, n: 5, from: 'G22', to: 'G15', net: 'tip',
    label: 'G22 → G15: TIP to one ~ leg, along row G',
    why: 'This connects the bridge to one wire of the phone line. It lies over the empty holes of row G.' },
  { id: 'wRing', kind: 'wire', step: 3, n: 5, from: 'D23', to: 'G13', net: 'ring',
    via: [[colX(12), ROW_Y.D], [colX(12), 17.9]],
    label: 'D23 → G13: RING to the other ~ leg, along row D and down past the bridge',
    why: 'This connects the bridge to the other wire of the phone line. It goes round the bridge\'s left side, over holes that stay empty.' },

  // ---- Step 4: audio
  { id: 'c100a', kind: 'cap', step: 4, n: 1, from: 'F10', to: 'E10', value: '100n', body: [colX(10), 21.2],
    label: '100 nF across the gap: F10 (pin 10, VOUT) to E10',
    why: 'VOUT is your voice from the handset. The capacitor passes it on to the level knob but blocks the AG1171\'s DC level.' },
  { id: 'trim', kind: 'trimmer', step: 4, n: 2, holes: ['C8', 'C9', 'C10'],
    label: 'Trimmer in C8, C9, C10: middle leg in C9',
    why: 'The line\'s voice is much louder than a mic input expects; the trimmer turns it down so it doesn\'t distort. Its C8 leg is ground.' },
  { id: 'c1u', kind: 'cap', step: 4, n: 3, from: 'A9', to: 'A12', value: '1µ',
    label: '1 µF from A9 to A12',
    why: 'Mic inputs put a small DC bias on their tip; this capacitor keeps that bias off the trimmer while passing your voice.' },
  { id: 'mic', kind: 'cable', step: 4, n: 4, tip: 'B12', sleeve: 'T-12', name: 'mic', colour: '#d0679d',
    label: 'Mic plug (plug 2): tip wire in B12, sleeve wire in the GND rail (column 12)',
    why: 'The two jumper wires from the plug in the sound card\'s pink mic jack; it records what you say into the handset.' },
  { id: 'c10n', kind: 'cap', step: 4, n: 5, from: 'F11', to: 'E11', value: '10n', body: [colX(11), 24.5],
    label: '10 nF across the gap: F11 (pin 9, VIN) to E11',
    why: 'VIN is where the AG1171 takes audio for the earpiece. The capacitor passes the voice but blocks any DC from the sound card.' },
  { id: 'hp', kind: 'cable', step: 4, n: 6, tip: 'B11', sleeve: 'T-11', name: 'headphone', colour: '#3c9a4b',
    label: 'Headphone plug (plug 1): tip wire in B11, sleeve wire in the GND rail (column 11)',
    why: 'The two jumper wires from the plug in the sound card\'s green headphone jack; they carry the caller\'s voice to the earpiece.' },
];

export const STEP_NAMES = ['', 'power', 'the AG1171 socket and the Pi wires', 'the phone line and protection', 'audio', 'inspect'];

// ---------------------------------------------------------------------------------------------
// Geometry of each item, shared by the drawing, the build-time checks and the netlist check.

export type Body = { kind: 'rect'; x0: number; y0: number; x1: number; y1: number; h: number; id: string }
  | { kind: 'circ'; cx: number; cy: number; r: number; h: number; id: string };


/** Every hole a lead goes into, with what it is. */
export function legsOf(it: Item): { hole: Hole; pin: string }[] {
  switch (it.kind) {
    case 'ag1171': return Array.from({ length: 14 }, (_, k) => ({ hole: `${AG_ROW}${agColumn(k + 1)}`, pin: String(k + 1) }));
    case 'socket': return [];
    case 'regulator': return [{ hole: it.holes[0], pin: 'out' }, { hole: it.holes[1], pin: 'gnd' }, { hole: it.holes[2], pin: 'in' }];
    case 'wire': return [{ hole: it.from, pin: 'a' }, { hole: it.to, pin: 'b' }];
    case 'cap': return [{ hole: it.from, pin: it.polar ? '+' : 'a' }, { hole: it.to, pin: it.polar ? '-' : 'b' }];
    case 'trimmer': return [{ hole: it.holes[0], pin: 'end1' }, { hole: it.holes[1], pin: 'wiper' }, { hole: it.holes[2], pin: 'end2' }];
    case 'bridge': return Object.entries(it.pins).map(([pin, hole]) => ({ hole, pin }));
    case 'tvs': return [{ hole: it.stripe, pin: 'stripe' }, { hole: it.plain, pin: 'plain' }];
    case 'terminal': return [{ hole: it.pins[0], pin: it.names[0] }, { hole: it.pins[1], pin: it.names[1] }];
    case 'cable': return [{ hole: it.tip, pin: 'tip' }, { hole: it.sleeve, pin: 'sleeve' }];
  }
}

const rect = (id: string, cx: number, cy: number, w: number, h: number, ht: number): Body =>
  ({ kind: 'rect', x0: cx - w / 2, y0: cy - h / 2, x1: cx + w / 2, y1: cy + h / 2, h: ht, id });

/** What sits on the board: footprints in mm, with a height. */
export function bodiesOf(it: Item): Body[] {
  switch (it.kind) {
    case 'ag1171': { const y = ROW_Y[AG_ROW], x1 = colX(agColumn(1)) + 1.27; return [{ kind: 'rect', x0: x1 - 61, y0: y - AG_REACH, x1, y1: y + AG_REACH, h: 99, id: it.id }]; }
    case 'socket': return [{ kind: 'rect', x0: colX(it.cols[0]) - 1.27, y0: ROW_Y[AG_ROW] - 1.27, x1: colX(it.cols[1]) + 1.27, y1: ROW_Y[AG_ROW] + 1.27, h: 8.5, id: it.id }];
    case 'regulator': {
      const [a, , c] = it.holes.map(pos);
      return [{ kind: 'rect', x0: a[0] - SIZE.reg.along, x1: c[0] + SIZE.reg.along, y0: a[1] - SIZE.reg.back, y1: a[1] + SIZE.reg.front, h: 10.5, id: it.id }];
    }
    case 'cap': {
      const a = pos(it.from), b = pos(it.to);
      const [mx, my] = it.body ?? [(a[0] + b[0]) / 2, (a[1] + b[1]) / 2];
      if (it.polar) return [{ kind: 'circ', cx: mx, cy: my, r: SIZE.elec, h: 12, id: it.id }];
      return Math.abs(a[1] - b[1]) < 0.1 ? [rect(it.id, mx, my, SIZE.cer.w, SIZE.cer.t, 6)] : [rect(it.id, mx, my, SIZE.cer.t, SIZE.cer.w, 6)];
    }
    case 'trimmer': { const m = pos(it.holes[1]); return [rect(it.id, m[0], m[1], SIZE.trim.w, SIZE.trim.h, 5)]; }
    case 'bridge': {
      const ps = Object.values(it.pins).map(pos);
      const cx = ps.reduce((s, p) => s + p[0], 0) / 4, cy = ps.reduce((s, p) => s + p[1], 0) / 4;
      return [rect(it.id, cx, cy, SIZE.bridge.w, SIZE.bridge.h, 4)];
    }
    case 'tvs': { const p = pos(it.plain); return [{ kind: 'circ', cx: p[0], cy: p[1], r: SIZE.tvs, h: 9, id: it.id }]; }
    case 'terminal': {
      const a = pos(it.pins[0]), b = pos(it.pins[1]);
      return [rect(it.id, (a[0] + b[0]) / 2, (a[1] + b[1]) / 2, SIZE.terminal.w, SIZE.terminal.h, 10)];
    }
    default: return [];
  }
}

/** The path a wire takes, in mm. */
export function wirePoints(it: Item & { kind: 'wire' }): [number, number][] {
  return [pos(it.from), ...(it.via ?? []), pos(it.to)];
}

export const RAIL_ROWS = RAIL_Y;
export const GAP_Y = gap;

// ---------------------------------------------------------------------------------------------
// Checks. HatLayout.astro runs `validate()` at build time, and scripts/check-hat.ts runs it
// and prints the traced netlist.

const inBody = (b: Body, x: number, y: number, m = 0.25) => b.kind === 'rect'
  ? x > b.x0 - m && x < b.x1 + m && y > b.y0 - m && y < b.y1 + m
  : Math.hypot(x - b.cx, y - b.cy) < b.r + m;
const box = (b: Body) => b.kind === 'rect' ? [b.x0, b.y0, b.x1, b.y1] : [b.cx - b.r, b.cy - b.r, b.cx + b.r, b.cy + b.r];
const bodiesOverlap = (a: Body, b: Body) => {
  const [a0, a1, a2, a3] = box(a), [b0, b1, b2, b3] = box(b);
  if (a.kind === 'circ' && b.kind === 'circ') return Math.hypot(a.cx - b.cx, a.cy - b.cy) < a.r + b.r;
  return a0 < b2 && b0 < a2 && a1 < b3 && b1 < a3;
};

/** Throws on: a hole that doesn't exist, two leads in one hole, anything in the +3V rail, a lead
 * under another part's body, two bodies on top of each other, a part in the display notch. */
export function validate(items: Item[] = ITEMS): void {
  const used = new Map<Hole, string>();
  const bodies = items.flatMap((it) => bodiesOf(it).map((b) => ({ b, it })));
  for (const it of items) {
    for (const { hole } of legsOf(it)) {
      if (!exists(hole)) throw new Error(`hat: ${hole} ("${it.label}") is not a hole on the board`);
      if (hole.startsWith('T+')) throw new Error(`hat: ${hole} ("${it.label}") is the Pi's +3V rail`);
      if (used.has(hole) && !(it.kind === 'ag1171')) throw new Error(`hat: ${hole} used by "${used.get(hole)}" and "${it.label}"`);
      used.set(hole, it.label);
      const [x, y] = pos(hole);
      for (const { b, it: o } of bodies) {
        if (o === it || (o.kind === 'socket' && it.kind === 'ag1171')) continue;
        if (o.kind === 'socket' && it.kind !== 'ag1171' && !inBody(b, x, y, -0.5)) continue;
        if (o.kind === 'ag1171' && (it.kind === 'socket' || (it.kind === 'wire' && it.under))) continue;
        if (inBody(b, x, y)) throw new Error(`hat: ${hole} ("${it.label}") is under "${o.label}"`);
      }
    }
  }
  for (let i = 0; i < bodies.length; i++) for (let j = i + 1; j < bodies.length; j++) {
    const a = bodies[i], b = bodies[j];
    const pair = [a.it.kind, b.it.kind].sort().join('+');
    if (pair === 'ag1171+socket') continue;
    if (bodiesOverlap(a.b, b.b)) throw new Error(`hat: "${a.it.label}" and "${b.it.label}" overlap`);
  }
  for (const { b, it } of bodies) {
    const [x0, y0, x1, y1] = box(b);
    if (x0 < NOTCH.x1 && y1 > NOTCH.y0 && y0 < NOTCH.y1) throw new Error(`hat: "${it.label}" is over the display notch`);
  }
  // Wires: every bend point on the board, and no wire through a part's body (except the two
  // links soldered under the AG1171 before it goes in).
  for (const it of items) {
    if (it.kind !== 'wire') continue;
    const pts = wirePoints(it);
    for (let k = 0; k + 1 < pts.length; k++) {
      for (let t = 0.05; t < 1; t += 0.05) {
        const x = pts[k][0] + (pts[k + 1][0] - pts[k][0]) * t, y = pts[k][1] + (pts[k + 1][1] - pts[k][1]) * t;
        for (const { b, it: o } of bodies) {
          if (it.under && (o.kind === 'ag1171')) continue;
          if (inBody(b, x, y, 0)) throw new Error(`hat: wire "${it.label}" runs under "${o.label}"`);
        }
      }
    }
  }
}

/** Follow the copper: strips and rails from the board, plus every wire. Returns each connected
 * group as a sorted list of part pins ("reg.out", "ag.13"), named by `netName` where known. */
export function trace(items: Item[] = ITEMS): string[][] {
  const parent = new Map<string, string>();
  const find = (a: string): string => { while (parent.has(a) && parent.get(a) !== a) a = parent.get(a)!; return a; };
  const join = (a: string, b: string) => { const ra = find(a), rb = find(b); if (ra !== rb) parent.set(ra, rb); };
  const pins = new Map<string, string[]>();
  for (const it of items) {
    if (it.kind === 'wire') { join(strip(it.from), strip(it.to)); continue; }
    for (const { hole, pin } of legsOf(it)) {
      const s = strip(hole);
      pins.set(s, [...(pins.get(s) ?? []), `${it.id}.${pin}`]);
    }
  }
  // The Pi's own connections, through the header: these strips carry these signals already.
  for (const s of ['+5V', 'GND', '+3V', '#17', '#27', '#22']) pins.set(s, [...(pins.get(s) ?? []), `pi.${s}`]);
  const groups = new Map<string, string[]>();
  for (const [s, ps] of pins) { const r = find(s); groups.set(r, [...(groups.get(r) ?? []), ...ps]); }
  return [...groups.values()].map((g) => g.sort()).sort((a, b) => a[0].localeCompare(b[0]));
}

/** The circuit, from the breadboard (board-layout.ts), as part pins that must be joined, and
 * nothing else. Every pin of every part appears exactly once. */
export const NETLIST: Record<string, string[]> = {
  '+5V': ['pi.+5V', 'reg.in'],
  '3V3A': ['ag.13', 'c100p.a', 'c470.+', 'reg.out'],
  'GND': ['ag.12', 'c100p.b', 'c470.-', 'df.-', 'hp.sleeve', 'mic.sleeve', 'pi.GND', 'reg.gnd', 'trim.end1', 'tvs.plain'],
  'Pi +3V (nothing)': ['pi.+3V'],
  'SHK': ['ag.5', 'pi.#17'], 'RM': ['ag.4', 'pi.#27'], 'F/R': ['ag.3', 'pi.#22'],
  'RING': ['ag.1', 'df.~1', 'tline.RING'], 'TIP': ['ag.2', 'df.~2', 'tline.TIP'],
  'bridge +': ['df.+', 'tvs.stripe'],
  'VIN': ['ag.9', 'c10n.a'], 'headphone': ['c10n.b', 'hp.tip'],
  'VOUT': ['ag.10', 'c100a.a'], 'level in': ['c100a.b', 'trim.end2'],
  'wiper': ['c1u.a', 'trim.wiper'], 'mic': ['c1u.b', 'mic.tip'],
  'PD (unconnected)': ['ag.14'], 'NC 6': ['ag.6'], 'NC 7': ['ag.7'], 'NC 8': ['ag.8'], 'NC 11': ['ag.11'],
};

/** Throws unless `trace()` gives exactly NETLIST, and no wire ends in a strip with nothing else in it. */
export function checkNetlist(items: Item[] = ITEMS): void {
  const ends = new Map<string, number>();
  for (const it of items) for (const { hole } of legsOf(it)) ends.set(strip(hole), (ends.get(strip(hole)) ?? 0) + 1);
  for (const it of items) if (it.kind === 'wire') for (const h of [it.from, it.to])
    if (!h.startsWith('#') && !['GND', '+5V'].includes(strip(h)) && ends.get(strip(h)) === 1)
      throw new Error(`hat: wire "${it.label}" ends in ${h}, a strip with nothing else in it`);
  const want = new Map(Object.entries(NETLIST).map(([k, v]) => [[...v].sort().join(' '), k]));
  const got = trace(items).map((g) => g.join(' '));
  const missing = [...want.keys()].filter((k) => !got.includes(k)).map((k) => `${want.get(k)}: ${k}`);
  const extra = got.filter((g) => !want.has(g));
  if (missing.length || extra.length)
    throw new Error(`hat: wiring differs from the circuit.\n  expected but not found: ${missing.join('; ')}\n  found instead: ${extra.join('; ')}`);
}
