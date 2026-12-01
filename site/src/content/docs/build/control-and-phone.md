---
title: 5. Pi control and the phone
description: Three GPIO wires, the phone socket, and the first time the bell rings.
---

## Check the phone first (optional)

Before you connect anything, you can check the phone's hook switch and dial on their own with the multimeter in resistance (Ω) mode, on the two line contacts of the phone's plug (or, once it's wired, terminals 1 and 2 of the socket with the phone plugged in):

- **Handset down:** open circuit, no reading.
- **Handset lifted:** a few hundred ohms.
- **Lifted, then dial a number:** the reading flickers once per pulse as the dial returns. Dialling 0 gives 10 pulses.

## Wire it

1. **Jumpers from the T-Cobbler:** the **GPIO17 column → pin 5 (SHK) column**; **GPIO27 → pin 4 (RM) column**; **GPIO22 → pin 3 (F/R) column**.
2. **Phone line:** a jumper from the **pin 2 column (TIP)** and one from the **pin 1 column (RING)** to the two line terminals of the phone socket: on a TAE socket, terminals **1 and 2**. Leave terminals 3–6 empty.
3. Plug the phone into the socket's **F** opening. Keep the other openings empty: on a TAE socket, a plug in a socket further up the chain cuts the phone off.

:::tip[If the jumper won't stay under the screw]
TAE terminals are made to clamp bare wire. A male jumper's pin is short, so tighten it well and give it a gentle tug. If it slips out, use a pre-cut solid-core breadboard wire instead: they come already stripped.
:::

<div class="check">

**Check, on the Pi:**

```sh
python3 scripts/linetest.py hook    # lift → "lifted", replace → "on hook"
python3 scripts/linetest.py ring    # the real bell rings 3 times; lift the handset to stop it
python3 scripts/linetest.py dial    # lift, dial 4 → "digit 4"
```

</div>

:::caution[Ringing voltage]
While ringing, the phone wires carry about 60 V AC: low current, but it stings. Don't touch the pin 1 and 2 columns or the socket while it rings, and **never connect the line board to a real phone line**.
:::

Nothing happens? See [Troubleshooting](../../troubleshooting/).
