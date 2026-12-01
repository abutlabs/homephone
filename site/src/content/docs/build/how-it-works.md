---
title: How it works
description: What a Homephone is made of, and how a Polkadot App call reaches a rotary phone's bell.
---

A Homephone is a classic rotary phone, a small board that acts as its telephone exchange, and a Raspberry Pi that answers calls from the Polkadot App.

```
 Polkadot App (anyone's phone)                         Homephone (classic phone + Pi)
 ┌──────────────────────────┐   normal App call       ┌──────────────────────────────┐
 │ contact: "landline.01"   │────────────────────────►│ Pi: answers as the house     │
 │ (your house's account)   │   signalling: Polkadot  │ FeTAp 611: real bell, dial,  │
 └──────────────────────────┘   voice: direct WebRTC  │ handset                      │
                                                      └──────────────────────────────┘
```

- **Your house has its own Polkadot account**, for example `landline.01`. People add it as a contact and press **Call** in the Polkadot App, like calling a person.
- **The Pi answers as the house.** It speaks the Polkadot App's own chat and call protocol, so the real bell rings and lifting the handset answers.
- **Only the house's contacts can call it.** The App only allows calls between accepted contacts.
- **Voice goes directly between the two ends** (WebRTC). Calls are set up over Polkadot; audio never goes through a blockchain.

## The hardware

The phone stays **completely original**. You build a tiny telephone exchange, a "line board", and the phone plugs into it with its normal cord:

```
 FeTAp 611 (untouched) ── phone cord ── [ line board ] ── [ Raspberry Pi ] ── Wi-Fi ── Polkadot
                                         powers the line,   the brain: calls,
                                         rings the bell,    contacts, Polkadot
                                         reads hook & dial
```

The line board is built around the **Silvertel AG1171**, a 14-pin module that does what the wall socket and the exchange used to do. It puts about 48 V on the phone line, makes the ~60 V AC that rings the mechanical bell, tells the Pi when the handset is lifted and which digit was dialled, and passes the voice both ways.

**No soldering.** Everything pushes into a breadboard. The Pi and line board fit in a box next to the phone (a cigar box works: at least 18 × 13 × 4.5 cm inside). One power cord goes to the wall; the phone plugs into a TAE socket on the side of the box.

## How you'll build it

Each step adds one part of the circuit and ends with a check, so if something fails you know which part it is.

1. [Get the parts](../parts/): the phone, a Pi, and one DigiKey order.
2. [Set up the Pi](../pi-setup/) so you can log in to it from your laptop.
3. Wire the line board: [power](../power/), [the AG1171](../ag1171/), [Pi control and the phone](../control-and-phone/), [audio](../audio/) and [protection](../protection/).
4. [Install the software](../software/) and make it ring.
5. [Put it in a box](../box/).

Why this design, and what we tried first: [hardware design notes](https://github.com/abutlabs/homephone/blob/main/docs/hardware.md).
