---
title: 3. Power
description: Breadboard basics, the whole circuit, and the 3.3 V supply for the AG1171.
---

Unplug the Pi's power whenever you add or move parts. Do one step at a time, and do the check before going on.

## The breadboard

The long numbered **columns** (1–63) each connect the 5 holes in their half (rows a–e, or f–j). The **rails** along the top and bottom edges connect along their whole length: we use **+ for 3.3 V** and **− for ground**.

If a rail's red or blue line has a **gap in the middle** of the board, the two halves aren't connected: bridge each gap with a short jumper.

**The Pi connects through the T-Cobbler.** Push the T-Cobbler into the **left end** of the breadboard, straddling the middle channel (it takes about columns 1–22). Connect its ribbon cable to the Pi's 40-pin header with the cable's **coloured stripe at pin 1**, the corner of the header nearest the SD card. Every Pi pin now has a **labelled column** on the breadboard: **5V, GND, GPIO17, GPIO27, GPIO22**. The steps say "the 5V column" and so on.

## The whole circuit

This is where the next five steps end up. You don't need to understand it all now.

```
 Pi 5V ──► [TSR 1-2433] ──► 3.3 V rail ─────────────┬─────────┬──► AG1171 pin 13 (+V)
           (pin 2 = GND)                             470µF+   100nF
                                                     │         │
 Pi GND ─────────────────── ground rail ─────────────┴─────────┴──► AG1171 pin 12 (GND)

 Pi GPIO17 ◄── AG1171 pin 5 (SHK)     Pi GPIO27 ──► pin 4 (RM)     Pi GPIO22 ──► pin 3 (F/R)

 sound card HEADPHONE (tip) ──[10nF]──► AG1171 pin 9 (VIN)          plug sleeves ──► ground
 sound card MIC (tip) ◄──[1µF]── trimmer middle  ┤ trimmer ├ one end ◄──[100nF]── AG1171 pin 10 (VOUT)
                                                           other end ──► ground

 phone socket a ◄── AG1171 pin 2 (TIP)     phone socket b ◄── AG1171 pin 1 (RING)
 AG1171 pins 6, 7, 8, 11 and 14: leave empty.
```

## Wire the power

1. **Regulator:** push the TSR 1-2433 into **c26, c27, c28**, printed side facing you (pin 1 = input on the left, pin 2 = ground, pin 3 = 3.3 V out).
2. **Jumpers:** **a27 → top − rail**; **a28 → top + rail**.
3. **Link the rails:** top + to bottom +, and top − to bottom −, at the right end.
4. **From the T-Cobbler:** the **5V column → b26**; a **GND column → top − rail**.

<div class="check">

**Check:** power the Pi. The multimeter (DC volts) between **top + and top −** reads **3.2–3.4 V**. Unplug again.

</div>

The AG1171 needs its own regulator because it draws up to 500 mA while ringing: more than the Pi's own 3.3 V pin should supply.
