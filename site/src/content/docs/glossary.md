---
title: Glossary
description: Every new word in the build guide, in plain English, with the step that introduces it.
---

Every word the build guide introduces, in plain English. Each one links to the step where it first comes up.

**ALSA card number.** How Linux numbers sound cards. *Example:* `plughw:1` is card 1, the USB sound card. *([6. Audio](../build/audio/))*

**Bridge rectifier.** Four diodes in one part that steer current of either polarity one way. *Example:* the DF04M. *([7. Protection](../build/protection/))*

**Clamp diode (TVS).** A diode that does nothing until a voltage passes its limit, then soaks up the excess. *Example:* the P6KE82A clamps above 82 V. *([7. Protection](../build/protection/))*

**Codec.** A chip that turns digital sound into an analog voice and back: the job the USB sound card did for the Pi. *Example:* the ES8388 on the audio module. *([9. Move the breadboard to the ESP32](../build/esp32-breadboard/))*

**Coupling capacitor.** A capacitor that passes voice but blocks steady voltage. *Example:* the 10 nF into VIN. *([6. Audio](../build/audio/))*

**Decoupling.** A capacitor right at a chip's power pin that smooths its supply. *Example:* the 100 nF beside pin 13. *([4. The AG1171](../build/ag1171/))*

**Electrolytic capacitor.** A large capacitor with a + and a − leg; the stripe marks −. *Example:* the 470 µF. *([4. The AG1171](../build/ag1171/))*

**ESP32.** A cheap computer on one chip with Wi-Fi built in, made for gadgets. It runs one program and starts in a second. *Example:* the ESP32-S3-DevKitC-1, the phone's brain in the finished build. *([The finished phone](../build/final/))*

**Firmware.** The one program a small chip like the ESP32 runs, copied onto it from a laptop. *Example:* the Homephone C program, built for the ESP32. *([The finished phone](../build/final/))*

**Flashing.** Copying firmware onto a chip over a USB cable. *Example:* `scripts/esp32-flash.sh` flashes the Homephone firmware onto the ESP32. *([9. Move the breadboard to the ESP32](../build/esp32-breadboard/))*

**Flux.** A cleaner that helps solder flow onto the metal. *Example:* most solder wire has flux inside; a flux pen adds more when a joint won't take. *([Pi Zero board (older plan)](../build/solder/))*

**Grommet.** A rubber ring that lines a hole so a cable can't chafe on the edge. *Example:* the power cord's hole. *([11. Into the box](../build/box/))*

**Header pin.** A short metal pin soldered into a hole so a jumper wire can push onto it. *Example:* the ten pins the audio module's wires plug onto. *([10. Solder the ESP32 board](../build/esp32-solder/))*

**Headless.** A computer with no screen or keyboard of its own. *Example:* the Pi, once set up. *([2. Set up the Pi](../build/pi-setup/))*

**Hostname.** The name a computer gives itself on your network. *Example:* `homephone-1`, found as `homephone-1.local`. *([2. Set up the Pi](../build/pi-setup/))*

**I²S.** A wiring standard for digital sound: a clock, a "left or right" signal and the sound bits, each on its own wire. *Example:* the five wires from the ESP32 to the audio module. *([9. Move the breadboard to the ESP32](../build/esp32-breadboard/))*

**Pad.** The copper ring around a hole on a circuit board, where the solder sticks. *Example:* heat the pad and the leg together, then feed in the solder. *([Pi Zero board (older plan)](../build/solder/))*

**Perma-Proto board.** A circuit board with its holes joined exactly like a breadboard's, so a breadboard circuit can be soldered into the same holes. *Example:* the final board. *([The finished phone](../build/final/))*

**Perma-Proto HAT.** A board with holes joined in strips like a breadboard, made to plug onto a Pi's 40-pin header. *Example:* the final line board is built on one. *([Pi Zero board (older plan)](../build/solder/))*

**Pin socket.** A strip of small sockets soldered to the board, so a part plugs in instead of being soldered. *Example:* the AG1171 sits in a 14-pin socket. *([Pi Zero board (older plan)](../build/solder/))*

**Power link.** One jumper wire that joins the charger's 5 V to the ESP32. You pull it whenever the laptop's USB cable is plugged into the ESP32, so the two supplies never meet. *Example:* j2 → h25. *([9. Move the breadboard to the ESP32](../build/esp32-breadboard/))*

**Pulse dialling.** The rotary dial opens the line briefly once per count. *Example:* dialling 4 opens it 4 times; 0 opens it 10 times. *([5. Pi control and the phone](../build/control-and-phone/))*

**Ring trip.** Lifting the handset while it rings: the Pi sees SHK go high and stops ringing. *([5. Pi control and the phone](../build/control-and-phone/))*

**RM (ring mode) and F/R (forward/reverse).** RM turns the ringer on; flipping F/R 25 times a second makes the AC that rings the bell. *([5. Pi control and the phone](../build/control-and-phone/))*

**SHK (switch hook).** The AG1171 pin that tells the Pi the line is closed. *Example:* handset lifted, SHK high. *([5. Pi control and the phone](../build/control-and-phone/))*

**SLIC.** Subscriber line interface circuit: the part of a telephone exchange that powers and rings one phone. *Example:* the AG1171. *([4. The AG1171](../build/ag1171/))*

**Socket.** A strip of holes you solder to the board so a part can plug in and out. *Example:* the ESP32 and the AG1171 sit in sockets and are never soldered. *([10. Solder the ESP32 board](../build/esp32-solder/))*

**Solder bridge.** Solder that runs between two pads that shouldn't touch, making a short. *Example:* the multimeter beeps between two neighbouring pins. *([Pi Zero board (older plan)](../build/solder/))*

**Solder joint.** A blob of melted metal that holds a part's leg to the board and connects it. *Example:* a good joint is shiny and shaped like a small volcano around the leg. *([Pi Zero board (older plan)](../build/solder/))*

**SSH.** Typing commands on the Pi from your laptop, over the network. *Example:* `ssh pi@homephone-1.local`. *([2. Set up the Pi](../build/pi-setup/))*

**Standoff.** A small threaded spacer post that holds one circuit board a fixed distance from another. *Example:* four nylon standoffs bolt the soldered board on top of the Pi, so the two lift out as one piece. *([11. Into the box](../build/box/))*

**Surface-mount socket (Aufputz).** A socket made to screw onto a flat surface, not into a hole. *Example:* the BIGtec TAE socket on the back of the stand. *([11. Into the box](../build/box/))*

**Surge.** A short burst of high voltage. *Example:* static from your finger on the phone cord. *([7. Protection](../build/protection/))*

**Tip and sleeve.** The end and the long base of a 3.5 mm plug: the tip carries the sound, the sleeve is ground. *([6. Audio](../build/audio/))*

**Trimmer.** A small knob you set once with a screwdriver. *Example:* how loud you sound to the caller. *([6. Audio](../build/audio/))*

**USB host.** The side of a USB cable that is in charge. *Example:* your laptop and the Pi 3's USB-A ports are both hosts, so they can't talk to each other. *([2. Set up the Pi](../build/pi-setup/))*
