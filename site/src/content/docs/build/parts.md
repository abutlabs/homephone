---
title: 1. Parts
description: The phone, the Pi, and one DigiKey order for the line board.
---

Prices include VAT unless noted, checked 23 Nov 2026.

This page is everything for **stage 1**, the breadboard. Stage 2 adds a Pi Zero 2 W, a soldering kit and a board to solder onto; that list is on [step 9](../solder/#what-to-get), and you don't need any of it until the breadboard passes every check.

## The phone: FeTAp 611

The German Bundespost rotary phone of the 1970s. Every Homephone uses this model, so they're all the same inside ([why](https://github.com/abutlabs/homephone/blob/main/docs/hardware.md#the-phone-fetap-611)).

- **Restored and tested:** [Telefonmanufaktur](https://telefonmanufaktur.de/de/startseite/83-fetap-611-restauriert-designklassiker-in-verschiedenen-farbvarianten.html), €98 + €16.25 shipping. Skip their pulse-to-tone converter: the line board reads the rotary dial directly.
- **Second-hand:** [Vinted](https://www.vinted.nl/catalog?search_text=fetap%20611) or [Marktplaats](https://www.marktplaats.nl/q/fetap+611/), €20–60. Ask the seller whether **the bell rings** and **both handset capsules** are present. Originals have "Deutsche Bundespost" underneath.

### The socket

The phone plugs into a **surface-mount TAE socket with screw terminals**, screwed to the outside of the box. Two jumper wires run from its terminals **1 and 2** through a small hole to the breadboard.

- **Our pick:** [Hama TAE-NFN Aufputz](https://www.bol.com/nl/nl/p/hama-tae-nfn-telefondose-aufputz-telefoonaansluitdoos-telefoon-opbouw-wit/9300000095326471/) (bol, ~€13).
- **Any one-line TAE socket with screw terminals works**, for example a Rutenbeck "TAE 3x6 NFN Ap" (a few euros in German shops) or a "TAE NFF AP 3x6" box. Avoid sockets with **LSA** terminals (they need a punch-down tool) and two-line boxes sold as **"2x6/6"**.

**Which plug does your phone have?** Most FeTAp 611s have a flat black **TAE-F** plug, which fits the socket directly. If yours has a small clear **RJ11** clip instead (Telefonmanufaktur fits these), add a [TAE-F plug to RJ11 socket adapter](https://www.bol.com/nl/nl/p/goobay-tae-telefoon-adapter-stekker/9200000024144263/). Check the direction when you buy: you want a TAE-F *plug* (Stecker, stekker) and an RJ11 *socket* (Buchse, bus). Avoid phones with the old wide pre-TAE plug.

## The Pi

- **Prototype: Raspberry Pi 3 Model B**, second-hand (~€25 on Marktplaats, often with SD card and case).
- **Final: Raspberry Pi Zero 2 W with header.** Sold out across the EU until about Feb–Mar 2027. Then add a USB OTG cable ([DigiKey 1528-1585-ND](https://www.digikey.nl/en/products/detail/adafruit-industries-llc/1099/5875794)).
- **A 32–64 GB microSD card** from a regular shop (not DigiKey: their SD cards cost €50).
- **A microSD card reader** for your laptop, if it has no card slot: a USB-C one is about €10. You need it once, to put Raspberry Pi OS on the card.

## Everything else: one DigiKey order, ~€55 before VAT

Order at **[DigiKey NL](https://www.digikey.nl)** and choose **UPS or FedEx** at checkout so duties are prepaid. Delivery is free from €75 before VAT. You can add the final Pi to the same order (`1, 2648-SC0721-ND`, €15.98, backordered to about March 2027); at checkout, ship in-stock items now and the Pi follows. Paste this into the cart's **Bulk Add** box. Each part arrives in its own bag, labelled with DigiKey's description rather than the part's name: the table below gives both.

**The AG1171 can be backordered.** If it is, DigiKey ships everything else first and sends the AG1171 later in a second package with its own "has shipped" email. To check, look at the order acknowledgement PDF DigiKey emails you: an AG1171 line with **Available 0, Backordered 1** means it isn't in the first box. Steps 1–3 (board, Pi, power) don't need it, so you can build and check those while you wait.

```
1, 5061-AG1171-ND
1, 1951-2742-ND
1, P14394-ND
2, 399-4264-ND
1, 399-9772-ND
1, 399-C322C105K5R5TA7301CT-ND
1, DF04MDI-ND
1, P6KE82ALFCT-ND
1, 3362P-103LF-ND
1, 1528-239-ND
1, 1528-1154-ND
1, 1528-1424-ND
1, 2648-SC0624-ND
1, 1528-1475-ND
2, 1528-2866-ND
```

| Qty | Part | On the DigiKey bag | What it does |
|---|---|---|---|
| 1 | **Silvertel AG1171** | `LOW COST RINGING SLIC WITH DC-DC` | **The exchange on a chip.** Powers the phone line, makes the ~60 V that rings the bell, and tells the Pi when the handset is lifted or the dial turns |
| 1 | Traco TSR 1-2433 regulator | `DC DC CONVERTER 3.3V 3.3W` | Turns the Pi's 5 V into the clean 3.3 V the AG1171 needs |
| 1 | 470 µF capacitor | `CAP ALUM 470UF 20% 16V RADIAL TH` | A small power reservoir for the bursts the AG1171 draws while ringing |
| 2 | 100 nF capacitor | `CAP CER 0.1UF 50V X7R RADIAL` | One smooths the power; one passes the caller's voice from the AG1171 to the mic level knob |
| 1 | 10 nF capacitor | `CAP CER 10000PF 50V X7R RADIAL` | Passes your voice from the Pi into the AG1171 |
| 1 | 1 µF capacitor | `CAP CER … RADIAL`, part 399-C322C105K5R5TA7301CT-ND | Keeps the sound card's mic voltage away from the level knob |
| 1 | DF04M bridge rectifier | `BRIDGE RECT 1PHASE 400V 1A DFM` | Protection: four diodes in one chip that steer any surge on the phone wires into the clamp below |
| 1 | P6KE82A protection diode | `TVS DIODE 70.1VWM 113VC DO15` | The clamp: absorbs anything on the phone wires above 82 V |
| 1 | 10 kΩ trimmer | `TRIMMER 10K OHM 0.5W PC PIN TOP` | **The mic level knob**: how loud you sound to the other person. Set once with a screwdriver |
| 1 | Breadboard | `BREADBRD TERM STRIP …` | Everything pushes into it: no soldering |
| 1 | **Pi T-Cobbler Plus** (assembled) | `BREAKOUT T-COBBLER RPI 40PIN` | A ribbon cable that brings all 40 Pi pins onto the breadboard, **labelled** (5V, GND, GPIO17…) |
| 1 | Jumper wires, male-male | `JUMPER M/M 5.91" 28AWG …` | Every link on the breadboard, plus the wires to the socket and audio plugs |
| 1 | Official Pi power supply (micro-USB) | `AC/DC WALL MNT ADAPTER 5.1V 13W` | Powers the Pi and the line board |
| 1 | USB sound card | `USB AUDIO ADAPTER - WORKS WITH R…` | Gives the Pi an earpiece output and a microphone input |
| 2 | 3.5 mm plug with screw terminals | `ADAPT 1/8" PLG TO TERM BLK 3POS` | Plugs into the sound card; a jumper wire screws into each terminal |

## Tools

**Stage 1:** a **multimeter** and a **small screwdriver**. Nothing needs stripping or soldering. The multimeter is not optional: every step ends with a measurement.

**Stage 2:** a soldering iron and a few small tools, listed on [step 9](../solder/#what-to-get).
