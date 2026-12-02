---
title: Glossary
description: Every new word in the build guide, in plain English, with the step that introduces it.
---

Every word the build guide introduces, in plain English. Each one links to the step where it first comes up.

**ALSA card number.** How Linux numbers sound cards. *Example:* `plughw:1` is card 1, the USB sound card. *([6. Audio](../build/audio/))*

**Bridge rectifier.** Four diodes in one part that steer current of either polarity one way. *Example:* the DF04M. *([7. Protection](../build/protection/))*

**Clamp diode (TVS).** A diode that does nothing until a voltage passes its limit, then soaks up the excess. *Example:* the P6KE82A clamps above 82 V. *([7. Protection](../build/protection/))*

**Coupling capacitor.** A capacitor that passes voice but blocks steady voltage. *Example:* the 10 nF into VIN. *([6. Audio](../build/audio/))*

**Decoupling.** A capacitor right at a chip's power pin that smooths its supply. *Example:* the 100 nF beside pin 13. *([4. The AG1171](../build/ag1171/))*

**Electrolytic capacitor.** A large capacitor with a + and a − leg; the stripe marks −. *Example:* the 470 µF. *([4. The AG1171](../build/ag1171/))*

**Grommet.** A rubber ring that lines a hole so a cable can't chafe on the edge. *Example:* the power cord's hole. *([9. Into the box](../build/box/))*

**Headless.** A computer with no screen or keyboard of its own. *Example:* the Pi, once set up. *([2. Set up the Pi](../build/pi-setup/))*

**Hostname.** The name a computer gives itself on your network. *Example:* `homephone-1`, found as `homephone-1.local`. *([2. Set up the Pi](../build/pi-setup/))*

**Pulse dialling.** The rotary dial opens the line briefly once per count. *Example:* dialling 4 opens it 4 times; 0 opens it 10 times. *([5. Pi control and the phone](../build/control-and-phone/))*

**Ring trip.** Lifting the handset while it rings: the Pi sees SHK go high and stops ringing. *([5. Pi control and the phone](../build/control-and-phone/))*

**RM (ring mode) and F/R (forward/reverse).** RM turns the ringer on; flipping F/R 25 times a second makes the AC that rings the bell. *([5. Pi control and the phone](../build/control-and-phone/))*

**SHK (switch hook).** The AG1171 pin that tells the Pi the line is closed. *Example:* handset lifted, SHK high. *([5. Pi control and the phone](../build/control-and-phone/))*

**SLIC.** Subscriber line interface circuit: the part of a telephone exchange that powers and rings one phone. *Example:* the AG1171. *([4. The AG1171](../build/ag1171/))*

**SSH.** Typing commands on the Pi from your laptop, over the network. *Example:* `ssh pi@homephone-1.local`. *([2. Set up the Pi](../build/pi-setup/))*

**Standoff.** A small spacer post that holds a circuit board above whatever it's screwed to. *Example:* the Pi sits on four 10 mm nylon standoffs. *([9. Into the box](../build/box/))*

**Surface-mount socket (Aufputz).** A socket made to screw onto a flat surface, not into a hole. *Example:* the BIGtec TAE socket on the back of the stand. *([9. Into the box](../build/box/))*

**Surge.** A short burst of high voltage. *Example:* static from your finger on the phone cord. *([7. Protection](../build/protection/))*

**Tip and sleeve.** The end and the long base of a 3.5 mm plug: the tip carries the sound, the sleeve is ground. *([6. Audio](../build/audio/))*

**Trimmer.** A small knob you set once with a screwdriver. *Example:* how loud you sound to the caller. *([6. Audio](../build/audio/))*

**USB host.** The side of a USB cable that is in charge. *Example:* your laptop and the Pi 3's USB-A ports are both hosts, so they can't talk to each other. *([2. Set up the Pi](../build/pi-setup/))*
