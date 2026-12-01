---
title: "Parts day: a green FeTAp 611, a Pi 3, and two wrong guesses"
date: 2026-12-01
authors: abutlabs
tags: [hardware, build]
excerpt: The phone, the DigiKey box and the prototype Pi have arrived. Before wiring anything, two small mysteries, a USB cable that does nothing and a plug that wasn't what we thought.
cover:
  alt: A green FeTAp 611 rotary phone with its coiled handset cord and a long line cord ending in a TAE-F plug
  image: ../../../assets/photos/fetap-611-green.jpg
---

Everything is here: a green Deutsche Bundespost **FeTAp 611**, the DigiKey box with the AG1171 and the other parts for the line board, and a second-hand **Raspberry Pi 3 Model B** for the prototype. Nothing is wired yet. That starts in the next post.

Before then, two small puzzles came up that are worth writing down, because anyone building one of these will hit them too.

## Puzzle 1: the Pi doesn't show up over USB

The Pi powered on fine. Plugging it into the laptop with a USB-A to USB-C cable, though, gave nothing: no new network, no drive, no serial port.

That's expected. **The Pi 3's four USB-A ports are host ports**, the same kind your laptop has. Two hosts connected together don't talk. Some Pis can pretend to be a USB *device* (the Zero 2 W and the Pi 4 and 5 can), but the Pi 3's micro-USB port is for power only.

So the Pi gets set up the normal headless way: write Raspberry Pi OS onto the microSD card with Wi-Fi and SSH turned on, then log in over the network with `ssh pi@homephone-1.local`. The laptop has no card slot, so that needs a ten-euro USB-C card reader first.

Two things we learned along the way and added to the [Pi setup page](/homephone/build/pi-setup/):

- **The Pi 3 Model B and the Zero 2 W only do 2.4 GHz Wi-Fi.** Point them at a "-5G" network and they'll never appear.
- **Write a fresh card, even if the Pi came with one.** A second-hand card's system and password are a mystery.

## Puzzle 2: RJ11 or TAE?

The phone looked very new, and restored FeTAp 611s from Telefonmanufaktur come with a modern **RJ11** cord, the small clear clip used on routers. So the plan was to order a TAE-to-RJ11 adapter.

The first adapter we found online had a TAE *socket* and an RJ11 *plug*: the right two connectors, but the wrong way round. That's the kind you use to plug an old TAE phone into a router. For an RJ11 phone you'd want the opposite, a TAE-F *plug* with an RJ11 *socket*. In German shop listings, *Stecker* is the plug and *Buchse* the socket.

Then the photo above settled it: the plug on the end of this phone's cord is a flat black **TAE-F** plug. No adapter needed at all. It goes straight into the TAE socket that will sit on the side of the box.

## The socket

The line board connects to the phone through an ordinary German surface-mount TAE wall socket with screw terminals. Two jumper wires go from its terminals **1 and 2** to the breadboard. We ordered a BIGtec "TAE NFF AP 3x6" box. The **3x6** matters: it means three 6-pin sockets on **one** line. The "2x6/6" versions are two separate lines, and nobody documents which terminals the second line uses.

When it arrives, three quick multimeter checks will show which of its two F sockets is live. They're on the [troubleshooting page](/homephone/troubleshooting/).

## A rabbit hole for later: more than one line

While researching sockets, a fun question came up: could one box run **two phones**?

- **Two phones on one line** is easy and a bit dull. The AG1171's datasheet allows two phones with mechanical bells. Both ring, either answers, and the Pi can't tell which one was lifted.
- **Two independent lines** is the interesting one: a second AG1171, regulator and sound card, for about €30–35 in parts plus a second phone. That unlocks an **intercom**: lift the phone in the kitchen, dial 2, and the one in the hallway rings, with no network involved. As far as we can find, nobody has built a Pi with more than one AG1171 yet.

That's for later. First, the bell on this one has to ring.

**Next:** power, the AG1171, and the first `linetest.py ring`.
