---
title: Troubleshooting
description: Problems we've hit while building, and how to diagnose them.
---

Every problem here came up during a real build. The [build log](/homephone/blog/) has the stories behind them.

## The Pi

| Problem | Why, and what to do |
|---|---|
| Pi plugged into the laptop by USB: no new device appears | Expected on a Pi 3. Its USB-A ports are host ports, like the laptop's, and its micro-USB port only takes power. Unplug the cable and [connect over Wi-Fi with SSH](../build/pi-setup/). |
| `ssh: Could not resolve hostname homephone-1.local` | Wait 2–3 minutes after the first power-on. Check the Wi-Fi is **2.4 GHz**. Find the Pi's address in your router's device list and use `ssh pi@<address>`, or plug in Ethernet (Pi 3). |
| The green light never flickers | The Pi isn't reading the card. Write it again with Raspberry Pi Imager. |
| My laptop has no SD card slot | Use a USB-C microSD card reader (about €10), or a USB-C hub with a card slot. |

## The phone and socket

| Problem | Why, and what to do |
|---|---|
| Not sure which plug the phone has | A flat black plug with a notched end is **TAE-F**: it fits the socket directly. A small clear plastic clip is **RJ11**: you need a TAE-F plug to RJ11 socket adapter. |
| Bought an adapter and it doesn't fit | Adapters come in both directions. You want a TAE-F **plug** (Stecker) with an RJ11 **socket** (Buchse). |
| Not sure the socket is wired the way you expect | With nothing plugged in, beep-test the terminals: **1 ↔ 6** and **2 ↔ 5** should connect, and plugging the phone into an F socket breaks both. Then, with the phone plugged in and the handset lifted, **1 and 2** read a few hundred ohms. If not, try the other F socket. |
| The phone works in one F socket of an NFF box but not the other | Normal: TAE sockets are a chain, and a plug in one socket can cut off the next. Use the socket that passes the check above and keep the others empty. |
| A jumper pin slips out of the socket's screw terminal | Use pre-cut solid-core breadboard wire (already stripped) instead of a male jumper. |

## The line board

| Problem | Why, and what to do |
|---|---|
| The rails read 0 V | Check the T-Cobbler's ribbon: the coloured stripe goes to pin 1, nearest the SD card. Check the regulator's orientation (printed side facing you). |
| `linetest.py hook` never says "lifted" | Measure terminals 1 and 2 with the phone plugged in and the handset lifted (a few hundred ohms). If the phone is fine, check the GPIO17 → pin 5 jumper and the AG1171's power (pins 12 and 13). |
| The bell doesn't ring | Check the GPIO27 → pin 4 and GPIO22 → pin 3 jumpers. Second-hand phones sometimes need their bell adjusted. |
| You hear nothing in the earpiece | `alsamixer`, F6, pick the USB card, raise *Speaker*; check the plug is in the headphone (green) jack. |
| The other side can't hear you | Raise *Mic* in `alsamixer`; turn the trimmer; check the plug is in the mic (pink) jack. |

Hit something that isn't here? [Open an issue](https://github.com/abutlabs/homephone/issues).
