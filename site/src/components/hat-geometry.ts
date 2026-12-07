// The Adafruit Perma-Proto HAT (product 2310) to scale, from Adafruit's own Eagle board file.
// Millimetres, origin at the bottom-left corner of the component side, the Pi's 40-pin header
// along the top edge. HatLayout.astro draws from this; hat-layout.ts places parts on it.
//
// What the board file says (and the silkscreen doesn't):
// - 23 columns of holes, 2.54 mm apart, column 1 at x = 6.731.
// - Upper block: rows A–E (A nearest the header). Each column's five holes A–E are joined: a
//   "strip", like one row of a breadboard.
// - Lower block: rows F–J, joined the same way, column by column. Column 16 has no lower
//   holes: that's the slot for a camera cable.
// - The 7.62 mm gap between E and F is joined to nothing, like a breadboard's middle channel.
// - Top rails, full width: +3V (the Pi's own 3.3 V) nearest the header, GND below it.
// - Bottom rails, columns 3–15 only: +5V, and GND along the bottom edge. Both GND rails are the
//   same ground.
// - The breakout row under the header: one hole per Pi signal, joined to its header pin.
// The column numbers and the row letters are ours; the board prints only the rail and GPIO names.

export type Hole = string;

export const BOARD = { w: 65.0, h: 56.5 } as const;
export const MOUNT = [[3.5, 3.5], [61.5, 3.5], [3.5, 52.5], [61.5, 52.5]] as const;
export const NOTCH = { x0: 0, x1: 4.318, y0: 19.558, y1: 36.449 } as const; // the display-cable notch
export const SLOT = { x0: 44.069, x1: 45.974, y0: 3.175, y1: 19.939 } as const; // the camera slot
export const HEADER_Y = { odd: 51.23, even: 53.77 } as const;
export const headerX = (pin: number) => 8.37 + 2.54 * Math.floor((pin - 1) / 2);

export const colX = (c: number) => 6.731 + 2.54 * (c - 1);
export const ROW_Y: Record<string, number> = {
  A: 36.83, B: 34.29, C: 31.75, D: 29.21, E: 26.67, F: 19.05, G: 16.51, H: 13.97, I: 11.43, J: 8.89,
};
export const RAIL_Y = { 'T+': 41.91, 'T-': 39.37, 'B+': 6.35, 'B-': 3.81 } as const;
export const RAIL_NAME = { 'T+': '+3V rail', 'T-': 'GND rail', 'B+': '+5V rail', 'B-': 'bottom GND rail' } as const;

/** The breakout row as printed, left to right, at y = 47.244. */
export const BREAKOUT = ['SDA', 'SCL', 'TXD', 'RXD', '#4', '#17', '#18', '#27', '#22', '#23', '#24', '#25',
  'MOSI', 'MISO', 'CLK', 'CE0', 'CE1', '#5', '#6', '#12', '#13', '#16', '#19', '#20', '#21'] as const;
export const BREAKOUT_Y = 47.244;
export const breakoutX = (k: number) => 2.286 + 2.54 * k;

/** Does this hole exist on the board? */
export function exists(h: Hole): boolean {
  if (h.startsWith('#')) return (BREAKOUT as readonly string[]).includes(h);
  const rail = /^([TB][+-])(\d+)$/.exec(h);
  if (rail) { const c = Number(rail[2]); return rail[1][0] === 'T' ? c >= 1 && c <= 23 : c >= 3 && c <= 15; }
  const m = /^([A-J])(\d+)$/.exec(h);
  if (!m) return false;
  const c = Number(m[2]);
  return c >= 1 && c <= 23 && !('FGHIJ'.includes(m[1]) && c === 16);
}

/** A hole's position in mm. Off-board points start with '@' and are given by the layout. */
export function pos(h: Hole): [number, number] {
  if (h.startsWith('#')) {
    const k = (BREAKOUT as readonly string[]).indexOf(h);
    if (k < 0) throw new Error(`hat: no breakout hole ${h}`);
    return [breakoutX(k), BREAKOUT_Y];
  }
  const rail = /^([TB][+-])(\d+)$/.exec(h);
  if (rail) return [colX(Number(rail[2])), RAIL_Y[rail[1] as keyof typeof RAIL_Y]];
  const m = /^([A-J])(\d+)$/.exec(h);
  if (!m || !exists(h)) throw new Error(`hat: no hole ${h}`);
  return [colX(Number(m[2])), ROW_Y[m[1]]];
}

/** Which copper a hole is joined to: a strip ("U7" upper column 7, "L7" lower), a rail, or a
 * breakout signal. Holes with the same answer are connected by the board itself. */
export function strip(h: Hole): string {
  if (h.startsWith('#')) return h;
  const rail = /^([TB][+-])\d+$/.exec(h);
  if (rail) return rail[1] === 'T-' || rail[1] === 'B-' ? 'GND' : rail[1] === 'B+' ? '+5V' : '+3V';
  return ('ABCDE'.includes(h[0]) ? 'U' : 'L') + h.slice(1);
}

/** How a hole is named on the page. */
export function holeName(h: Hole): string {
  const rail = /^([TB][+-])(\d+)$/.exec(h);
  if (rail) return `${RAIL_NAME[rail[1] as keyof typeof RAIL_NAME]}, column ${rail[2]}`;
  if (h.startsWith('#')) return `breakout ${h}`;
  return h;
}
