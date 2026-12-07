// Checks the soldered-board layout (src/components/hat-layout.ts) without building the site:
// the geometry rules, then the copper traced strip by strip against the circuit.
// Run from site/: node scripts/check-hat.ts   (Node 24 runs TypeScript directly)
import { ITEMS, NETLIST, checkNetlist, trace, validate, legsOf } from '../src/components/hat-layout.ts';
import { holeName } from '../src/components/hat-geometry.ts';

validate();
console.log(`geometry: ${ITEMS.length} items, ${ITEMS.flatMap(legsOf).length} leads, no clashes`);
const names = new Map(Object.entries(NETLIST).map(([k, v]) => [[...v].sort().join(' '), k]));
for (const g of trace()) console.log(`  ${(names.get(g.join(' ')) ?? '??').padEnd(18)} ${g.join(', ')}`);
checkNetlist();
console.log('netlist: matches the breadboard circuit');
for (const it of ITEMS) for (const { hole, pin } of legsOf(it)) if (hole.startsWith('T+')) console.log('!!', it.id, pin, holeName(hole));
