// The line board, as data: every part and wire, which build step adds it, and which
// instruction number in that step it belongs to. BoardLayout.astro draws it; the step pages
// describe the same holes in words.
//
// Geometry from the AG1171 datasheet (V1.6, §9 Package): one row of pins at 2.54 mm,
// pins 1–7, a 12.7 mm gap, pins 8–14; body 61 mm long, up to 12 mm thick, pin 1 1.27 mm
// from one end. Placed with pin 1 at row 30, pins 1–7 land in rows 30–36 and pins
// 8–14 in rows 41–47, and the body covers columns h and i from about row 29 to 54. The rails
// beside it stay free (checked on the built board).
//
// The board is drawn portrait: numbered rows 1–63 run down, lettered columns a–j across.
// Rails: "T" is the left pair (+ outside, − inside), "B" the right pair (+ inside, − outside).
// As on a real 830-point board, the rails have 50 holes each, in ten groups of five: rows
// 3–7, 9–13, … 51–55, 57–61, with no hole at rows 8, 14, … 56 and none past 61.

/** Whether a rail has a hole at this row. */
export const railHole = (row: number) => row >= 3 && row <= 61 && row % 6 !== 2;

export type Hole = string; // "c26": column letter + row; rails: "T+27", "T-27", "B+55", "B-56"; off-board: "@name"
export type Net = 'v5' | 'v33' | 'gnd' | 'shk' | 'rm' | 'fr' | 'tip' | 'ring' | 'audio';

export type Item =
  | { kind: 'cobbler'; step: number; n: number; label: string; why?: string }
  | { kind: 'regulator'; step: number; n: number; label: string; why?: string; holes: [Hole, Hole, Hole] }
  | { kind: 'ag1171'; step: number; n: number; label: string; why?: string }
  | { kind: 'wire'; step: number; n: number; label: string; why?: string; from: Hole; to: Hole; net: Net }
  | { kind: 'cap'; step: number; n: number; label: string; why?: string; from: Hole; to: Hole; value: string; polar?: boolean }
  | { kind: 'trimmer'; step: number; n: number; label: string; why?: string; holes: [Hole, Hole, Hole] }
  | { kind: 'bridge'; step: number; n: number; label: string; why?: string; pins: Record<'~1' | '~2' | '+' | '-', Hole> }
  | { kind: 'tvs'; step: number; n: number; label: string; why?: string; stripe: Hole; plain: Hole }
  | { kind: 'socket'; step: number; n: number; label: string; why?: string }
  | { kind: 'plug'; step: number; n: number; label: string; why?: string; at: Hole; name: string; colour: string };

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

/** The TSR 1-2433 to scale, from Traco's outline drawing: body 11.7 × 7.5 mm, legs 2.54 mm
 * apart and 3.3 mm in from each end, the printed face 5.5 mm in front of the legs and the back
 * 2.0 mm behind them. Legs in column e with the print facing left, the body covers columns
 * c–e of rows 25–29 (one row past each end leg); a and b stay free for wires. */
export const REG_BODY_MM = { along: 3.3, front: 5.5, back: 2.0 } as const;
export const REG_COVERS = { rows: [25, 29], cols: ['c', 'd', 'e'] } as const;

/** The 3362P trimmer, from Bourns' drawing: body 6.6 × 7.0 mm with the three legs in a line
 * down its middle, 2.54 mm apart. In d48–d50 it covers c and e of rows 48–50 too. */
export const TRIM_COVERS = { rows: [48, 50], cols: ['c', 'e'] } as const;

export const ITEMS: Item[] = [
  // Step 1: power (site/src/content/docs/build/power.mdx)
  { kind: 'cobbler', step: 1, n: 0, label: 'T-Cobbler Plus: pins in columns d and h, rows 3–22, connector at the top; ribbon to the Pi', why: 'It brings every Pi pin out to a labelled breadboard row, so wires plug in beside it instead of onto the Pi itself.' },
  { kind: 'regulator', step: 1, n: 1, label: 'Regulator legs in e26, e27, e28 (input, ground, 3.3 V out), printed side facing left', why: 'The regulator turns the Pi\'s 5 V into the steady 3.3 V the AG1171 runs on, without loading the Pi\'s own small 3.3 V supply.', holes: ['e26', 'e27', 'e28'] },
  { kind: 'wire', step: 1, n: 2, label: 'a27 → left − rail (regulator ground)', why: 'The regulator measures its output against ground, so its middle pin must join the ground rail.', from: 'a27', to: 'T-27', net: 'gnd' },
  { kind: 'wire', step: 1, n: 2, label: 'a28 → left + rail (3.3 V out)', why: 'This puts the regulator\'s 3.3 V on the left + rail, where the rest of the circuit takes its power.', from: 'a28', to: 'T+28', net: 'v33' },
  { kind: 'wire', step: 1, n: 3, label: 'Left + rail → right + rail', why: 'The AG1171 sits on the right side, so the right rails need the same 3.3 V and ground as the left.', from: 'T+61', to: 'B+61', net: 'v33' },
  { kind: 'wire', step: 1, n: 3, label: 'Left − rail → right − rail', why: 'The AG1171 sits on the right side, so the right rails need the same 3.3 V and ground as the left.', from: 'T-60', to: 'B-60', net: 'gnd' },
  { kind: 'wire', step: 1, n: 4, label: '5V row (j3) → b26, the regulator input', why: 'This feeds the Pi\'s 5 V into the regulator\'s input pin.', from: 'j3', to: 'b26', net: 'v5' },
  { kind: 'wire', step: 1, n: 4, label: 'GND row (a7) → left − rail', why: 'The Pi and the board must share one ground, or the Pi can\'t read or drive the AG1171\'s signals.', from: 'a7', to: 'T-7', net: 'gnd' },

  // Step 2: the AG1171 (ag1171.mdx)
  { kind: 'ag1171', step: 2, n: 1, label: 'AG1171 in column j: pins 1–7 in rows 30–36, gap, pins 8–14 in rows 41–47', why: 'The AG1171 plays the telephone exchange: it powers the line, rings the bell and reports the hook and dial to the Pi.' },
  { kind: 'wire', step: 2, n: 2, label: 'Pin 13 (+V) row, f46 → right + rail at row 55', why: 'This is the AG1171\'s power input: 3.3 V from the right + rail.', from: 'f46', to: 'B+55', net: 'v33' },
  { kind: 'wire', step: 2, n: 2, label: 'Pin 12 (GND) row, g45 → right − rail at row 54', why: 'This is the AG1171\'s ground, joined to the same ground as the Pi.', from: 'g45', to: 'B-54', net: 'gnd' },
  { kind: 'cap', step: 2, n: 3, label: '470 µF across the right rails at row 57: long leg in +, striped leg in −', why: 'A small reservoir: ringing draws bursts of current, and this keeps the 3.3 V from sagging while the bell rings.', from: 'B+57', to: 'B-57', value: '470µ', polar: true },
  { kind: 'cap', step: 2, n: 4, label: '100 nF across the right rails at row 59', why: 'It soaks up fast electrical noise on the supply, which keeps the AG1171 stable and the line quiet.', from: 'B+59', to: 'B-59', value: '100n' },

  // Step 3: Pi control and the phone (control-and-phone.mdx)
  { kind: 'wire', step: 3, n: 1, label: 'GPIO17, printed #17 (b8) → pin 5, SHK (f34)', why: 'SHK goes high when the handset is lifted and flickers as the dial turns, so the Pi reads hook and dialling here.', from: 'b8', to: 'f34', net: 'shk' },
  { kind: 'wire', step: 3, n: 1, label: 'GPIO27, printed #27 (a9) → pin 4, RM (f33)', why: 'The Pi sets RM high to put the AG1171 into ringing mode.', from: 'a9', to: 'f33', net: 'rm' },
  { kind: 'wire', step: 3, n: 1, label: 'GPIO22, printed #22 (b10) → pin 3, F/R (f32)', why: 'While ringing, the Pi flips F/R back and forth 25 times a second (25 Hz, the German ring); that makes the AC voltage that rings the bell.', from: 'b10', to: 'f32', net: 'fr' },
  { kind: 'socket', step: 3, n: 2, label: 'TAE socket on the side of the box: line on terminals 1 and 2', why: 'The FeTAp\'s plug goes in here, so the phone connects to the board the same way it once did to a wall socket.' },
  { kind: 'wire', step: 3, n: 2, label: 'Pin 2, TIP (f31) → socket terminal 1', why: 'TIP is one of the two wires of the phone line; it goes to the phone\'s line terminal a.', from: 'f31', to: '@tae1', net: 'tip' },
  { kind: 'wire', step: 3, n: 2, label: 'Pin 1, RING (f30) → socket terminal 2', why: 'RING is the other wire of the phone line; it goes to the phone\'s line terminal b.', from: 'f30', to: '@tae2', net: 'ring' },

  // Step 4: audio (audio.mdx)
  { kind: 'plug', step: 4, n: 2, label: 'Plug 1 into the sound card\'s green headphone jack', why: 'The sound card\'s headphone output carries the caller\'s voice to the phone\'s earpiece.', at: '@plug1', name: 'headphone', colour: '#3c9a4b' },
  { kind: 'wire', step: 4, n: 2, label: 'Plug 1 tip → a40', why: 'The plug\'s tip is the audio signal, starting the path from the Pi to the AG1171.', from: '@plug1tip', to: 'a40', net: 'audio' },
  { kind: 'cap', step: 4, n: 2, label: '10 nF between b40 and b42', why: 'The capacitor passes the voice but blocks any DC from the sound card, so the AG1171\'s input stays at its own level.', from: 'b40', to: 'b42', value: '10n' },
  { kind: 'wire', step: 4, n: 2, label: 'c42 → pin 9, VIN (f42)', why: 'VIN is where the AG1171 takes audio to send down the line to the earpiece.', from: 'c42', to: 'f42', net: 'audio' },
  { kind: 'wire', step: 4, n: 2, label: 'Plug 1 sleeve → left − rail', why: 'The plug\'s sleeve is the audio ground; it has to join the board\'s ground for the signal to make sense.', from: '@plug1sl', to: 'T-37', net: 'gnd' },
  { kind: 'plug', step: 4, n: 3, label: 'Plug 2 into the sound card\'s pink mic jack', why: 'The sound card\'s mic input records what you say into the handset, for the Pi to send to the caller.', at: '@plug2', name: 'mic', colour: '#d0679d' },
  { kind: 'wire', step: 4, n: 3, label: 'Pin 10, VOUT (g43) → e46', why: 'VOUT is the AG1171\'s audio out: your voice from the handset\'s microphone.', from: 'g43', to: 'e46', net: 'audio' },
  { kind: 'cap', step: 4, n: 3, label: '100 nF between b46 and b48', why: 'It passes your voice on to the level knob but blocks the AG1171\'s DC level.', from: 'b46', to: 'b48', value: '100n' },
  { kind: 'trimmer', step: 4, n: 3, label: 'Trimmer in d48, d49, d50: middle leg in 49', why: 'The line\'s voice is much louder than a mic input expects; the trimmer turns it down so it doesn\'t distort.', holes: ['d48', 'd49', 'd50'] },
  { kind: 'wire', step: 4, n: 3, label: 'a50 → left − rail', why: 'This grounds one end of the trimmer, so turning the knob sets how much of the voice gets through.', from: 'a50', to: 'T-49', net: 'gnd' },
  { kind: 'cap', step: 4, n: 3, label: '1 µF between b49 and b53', why: 'Mic inputs put a small DC bias on their tip; this capacitor keeps that bias off the trimmer while passing your voice.', from: 'b49', to: 'b53', value: '1µ' },
  { kind: 'wire', step: 4, n: 3, label: 'Plug 2 tip → a53', why: 'The plug\'s tip carries your voice into the sound card\'s mic input.', from: '@plug2tip', to: 'a53', net: 'audio' },
  { kind: 'wire', step: 4, n: 3, label: 'Plug 2 sleeve → left − rail', why: 'The plug\'s sleeve is the audio ground; it has to join the board\'s ground for the signal to make sense.', from: '@plug2sl', to: 'T-55', net: 'gnd' },

  // Step 5: protection (protection.mdx)
  { kind: 'bridge', step: 5, n: 1, label: 'DF04M across the channel at rows 56 and 58. Example markings: check the print on yours', why: 'The bridge turns the line\'s voltage, whichever way round it swings, into one polarity, so one protection diode covers both directions.', pins: { '~1': 'e56', '~2': 'e58', '+': 'f56', '-': 'f58' } },
  { kind: 'wire', step: 5, n: 2, label: 'One ~ row (d56) → pin 2, TIP (g31)', why: 'This connects the bridge to one wire of the phone line.', from: 'd56', to: 'g31', net: 'tip' },
  { kind: 'wire', step: 5, n: 2, label: 'The other ~ row (d58) → pin 1, RING (g30)', why: 'This connects the bridge to the other wire of the phone line.', from: 'd58', to: 'g30', net: 'ring' },
  { kind: 'wire', step: 5, n: 3, label: '− row (g58) → right − rail', why: 'This ties the bridge\'s − output to ground, so the protection diode has something to clamp against.', from: 'g58', to: 'B-58', net: 'gnd' },
  { kind: 'tvs', step: 5, n: 4, label: 'P6KE82A: striped end in the + row (g56), plain end in the right − rail', why: 'If a spike pushes the line above about 82 V, well over the ringing voltage, this diode shorts it to ground before it can reach the AG1171.', stripe: 'g56', plain: 'B-55' },
];
