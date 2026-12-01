---
title: 6. Audio
description: Connect the USB sound card so you can hear the caller and they can hear you.
---

1. **Find the terminals:** each 3.5 mm plug has three screw terminals. With the multimeter's beep mode, find which terminal connects to the plug's **tip** (the very end of the plug) and which to its **sleeve** (the long part nearest the body). The third (ring) stays empty.
2. **Your voice to the phone (headphone):** screw a male-male jumper into plug 1's **tip** terminal and push its other end into **column 40, top half**. Put the **10 nF** between **column 40** and **column 42**. Jumper **column 42 → the pin 9 (VIN) column**. Jumper plug 1's **sleeve** terminal to the **top − rail**. Plug it into the sound card's **headphone** jack (green).
3. **The caller's voice to the Pi (mic):** jumper the **pin 10 (VOUT) column → column 46, top half**. Put the **100 nF** between **column 46** and **column 48**. Push the **trimmer** into **columns 48, 49, 50**, middle leg in 49. Jumper **column 50 → top − rail**. Put the **1 µF** between **column 49** and **column 53**. Jumper plug 2's **tip** terminal to **column 53** and its **sleeve** terminal to the **top − rail**. Plug it into the sound card's **mic** jack (pink).
4. Plug the sound card into one of the Pi's USB ports (on a Pi Zero 2 W, through the OTG cable).

<div class="check">

**Check, on the Pi:**

```sh
aplay -l                                            # note the USB sound card's number, e.g. card 1
speaker-test -D plughw:1 -c 1 -t sine -f 440 -l 1   # lift the handset: you hear a tone
arecord -D plughw:1 -f S16_LE -r 48000 -d 5 test.wav && aplay -D plughw:1 test.wav
                                                    # speak into the handset, then hear it played back
```

</div>

If your voice is too quiet or distorted, turn the **trimmer** a little with the screwdriver and try again. `alsamixer` (press **F6** to pick the USB card) also sets the sound card's levels; save them with `sudo alsactl store`.
