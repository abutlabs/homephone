// The line board, as data: every part and wire, which build step adds it, and which
// instruction number in that step it belongs to. BoardLayout.astro draws it; the step pages
// describe the same holes in words.
//
// Geometry from the AG1171 datasheet (V1.6, §9 Package): one row of pins at 2.54 mm,
// pins 1–7, a 12.7 mm gap, pins 8–14; body 61 mm long, up to 12 mm thick, pin 1 1.27 mm
// from one end. Placed with pin 1 at row 30, pins 1–7 land in rows 30–36 and pins
// 8–14 in rows 41–47, and the body covers columns h and i from about row 29 to 54.
//
// The board is drawn portrait: numbered rows 1–63 run down, lettered columns a–j across.
// Rails: "T" is the left pair (+ outside, − inside), "B" the right pair (+ inside, − outside).

export type Hole = string; // "c26": column letter + row; rails: "T+27", "T-27", "B+55", "B-56"; off-board: "@name"
export type Net = 'v5' | 'v33' | 'gnd' | 'shk' | 'rm' | 'fr' | 'tip' | 'ring' | 'audio';

export type Item =
  | { kind: 'cobbler'; step: number; n: number; label: string }
  | { kind: 'regulator'; step: number; n: number; label: string; holes: [Hole, Hole, Hole] }
  | { kind: 'ag1171'; step: number; n: number; label: string }
  | { kind: 'wire'; step: number; n: number; label: string; from: Hole; to: Hole; net: Net }
  | { kind: 'cap'; step: number; n: number; label: string; from: Hole; to: Hole; value: string; polar?: boolean }
  | { kind: 'trimmer'; step: number; n: number; label: string; holes: [Hole, Hole, Hole] }
  | { kind: 'bridge'; step: number; n: number; label: string; pins: Record<'~1' | '~2' | '+' | '-', Hole> }
  | { kind: 'tvs'; step: number; n: number; label: string; stripe: Hole; plain: Hole }
  | { kind: 'socket'; step: number; n: number; label: string }
  | { kind: 'plug'; step: number; n: number; label: string; at: Hole; name: string; colour: string };

/** AG1171 pin → breadboard row. */
export const agColumn = (pin: number) => (pin <= 7 ? 29 + pin : 33 + pin);

/** T-Cobbler Plus pin → row (odd pins left of the channel, even right). Drawn with pins 1
 * and 2 at row 3; follow the labels printed on yours.
 *
 * From Adafruit's board file (Adafruit-Pi-Cobber-PCBs, "Adafruit T-Cobbler Plus.brd"): its two
 * rows of pins are 15.24 mm (0.6", six holes) apart, pin 1 (3V3) nearest the connector. So
 * it can't sit in e and f: its pins go in columns d and h, and its board (20 mm wide) covers
 * c to i. Wires to it go in a or b on the left and j on the right. */
export const cobblerColumn = (pin: number) => 3 + Math.floor((pin - 1) / 2);
export const COBBLER_ROWS = [3, 22] as const;
export const COBBLER_PINS = { odd: 'd', even: 'h' } as const;
export const COBBLER_COVERS = ['c', 'd', 'e', 'f', 'g', 'h', 'i'];

export const ITEMS: Item[] = [
  // Step 1: power (site/src/content/docs/build/power.mdx)
  { kind: 'cobbler', step: 1, n: 0, label: 'T-Cobbler Plus: pins in columns d and h, rows 3–22, connector at the top; ribbon to the Pi' },
  { kind: 'regulator', step: 1, n: 1, label: 'TSR 1-2433 in c26, c27, c28 (input, ground, 3.3 V out)', holes: ['c26', 'c27', 'c28'] },
  { kind: 'wire', step: 1, n: 2, label: 'a27 → left − rail (regulator ground)', from: 'a27', to: 'T-27', net: 'gnd' },
  { kind: 'wire', step: 1, n: 2, label: 'a28 → left + rail (3.3 V out)', from: 'a28', to: 'T+28', net: 'v33' },
  { kind: 'wire', step: 1, n: 3, label: 'Left + rail → right + rail', from: 'T+63', to: 'B+63', net: 'v33' },
  { kind: 'wire', step: 1, n: 3, label: 'Left − rail → right − rail', from: 'T-62', to: 'B-62', net: 'gnd' },
  { kind: 'wire', step: 1, n: 4, label: '5V row (j3) → b26, the regulator input', from: 'j3', to: 'b26', net: 'v5' },
  { kind: 'wire', step: 1, n: 4, label: 'GND row (a7) → left − rail', from: 'a7', to: 'T-7', net: 'gnd' },

  // Step 2: the AG1171 (ag1171.mdx)
  { kind: 'ag1171', step: 2, n: 1, label: 'AG1171 in column j: pins 1–7 in rows 30–36, gap, pins 8–14 in rows 41–47' },
  { kind: 'wire', step: 2, n: 2, label: 'Pin 13 (+V) row, f46 → right + rail at row 56', from: 'f46', to: 'B+56', net: 'v33' },
  { kind: 'wire', step: 2, n: 2, label: 'Pin 12 (GND) row, g45 → right − rail at row 55', from: 'g45', to: 'B-55', net: 'gnd' },
  { kind: 'cap', step: 2, n: 3, label: '470 µF across the right rails at row 59: long leg in +, striped leg in −', from: 'B+59', to: 'B-59', value: '470µ', polar: true },
  { kind: 'cap', step: 2, n: 4, label: '100 nF across the right rails at row 61', from: 'B+61', to: 'B-61', value: '100n' },

  // Step 3: Pi control and the phone (control-and-phone.mdx)
  { kind: 'wire', step: 3, n: 1, label: 'GPIO17, printed #17 (b8) → pin 5, SHK (f34)', from: 'b8', to: 'f34', net: 'shk' },
  { kind: 'wire', step: 3, n: 1, label: 'GPIO27, printed #27 (a9) → pin 4, RM (f33)', from: 'a9', to: 'f33', net: 'rm' },
  { kind: 'wire', step: 3, n: 1, label: 'GPIO22, printed #22 (b10) → pin 3, F/R (f32)', from: 'b10', to: 'f32', net: 'fr' },
  { kind: 'socket', step: 3, n: 2, label: 'TAE socket on the side of the box: line on terminals 1 and 2' },
  { kind: 'wire', step: 3, n: 2, label: 'Pin 2, TIP (f31) → socket terminal 1', from: 'f31', to: '@tae1', net: 'tip' },
  { kind: 'wire', step: 3, n: 2, label: 'Pin 1, RING (f30) → socket terminal 2', from: 'f30', to: '@tae2', net: 'ring' },

  // Step 4: audio (audio.mdx)
  { kind: 'plug', step: 4, n: 2, label: 'Plug 1 into the sound card\'s green headphone jack', at: '@plug1', name: 'headphone', colour: '#3c9a4b' },
  { kind: 'wire', step: 4, n: 2, label: 'Plug 1 tip → a40', from: '@plug1tip', to: 'a40', net: 'audio' },
  { kind: 'cap', step: 4, n: 2, label: '10 nF between b40 and b42', from: 'b40', to: 'b42', value: '10n' },
  { kind: 'wire', step: 4, n: 2, label: 'c42 → pin 9, VIN (f42)', from: 'c42', to: 'f42', net: 'audio' },
  { kind: 'wire', step: 4, n: 2, label: 'Plug 1 sleeve → left − rail', from: '@plug1sl', to: 'T-38', net: 'gnd' },
  { kind: 'plug', step: 4, n: 3, label: 'Plug 2 into the sound card\'s pink mic jack', at: '@plug2', name: 'mic', colour: '#d0679d' },
  { kind: 'wire', step: 4, n: 3, label: 'Pin 10, VOUT (g43) → e46', from: 'g43', to: 'e46', net: 'audio' },
  { kind: 'cap', step: 4, n: 3, label: '100 nF between c46 and c48', from: 'c46', to: 'c48', value: '100n' },
  { kind: 'trimmer', step: 4, n: 3, label: 'Trimmer in d48, d49, d50: middle leg in 49', holes: ['d48', 'd49', 'd50'] },
  { kind: 'wire', step: 4, n: 3, label: 'a50 → left − rail', from: 'a50', to: 'T-50', net: 'gnd' },
  { kind: 'cap', step: 4, n: 3, label: '1 µF between b49 and b53', from: 'b49', to: 'b53', value: '1µ' },
  { kind: 'wire', step: 4, n: 3, label: 'Plug 2 tip → a53', from: '@plug2tip', to: 'a53', net: 'audio' },
  { kind: 'wire', step: 4, n: 3, label: 'Plug 2 sleeve → left − rail', from: '@plug2sl', to: 'T-55', net: 'gnd' },

  // Step 5: protection (protection.mdx)
  { kind: 'bridge', step: 5, n: 1, label: 'DF04M across the channel at rows 56 and 58. Example markings: check the print on yours', pins: { '~1': 'e56', '~2': 'e58', '+': 'f56', '-': 'f58' } },
  { kind: 'wire', step: 5, n: 2, label: 'One ~ row (d56) → pin 2, TIP (g31)', from: 'd56', to: 'g31', net: 'tip' },
  { kind: 'wire', step: 5, n: 2, label: 'The other ~ row (d58) → pin 1, RING (g30)', from: 'd58', to: 'g30', net: 'ring' },
  { kind: 'wire', step: 5, n: 3, label: '− row (g58) → right − rail', from: 'g58', to: 'B-58', net: 'gnd' },
  { kind: 'tvs', step: 5, n: 4, label: 'P6KE82A: striped end in the + row (g56), plain end in the right − rail', stripe: 'g56', plain: 'B-57' },
];
