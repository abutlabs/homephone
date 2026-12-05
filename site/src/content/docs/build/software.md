---
title: 8. Software
description: The two programs that make the phone answer Polkadot App calls.
---

:::note[Work in progress]
This part is being built now. The calling software already answers real Polkadot App calls on a laptop; running it on the Pi with the line board is the next milestone. The [build log](/homephone/blog/) follows along, and this page will turn into step-by-step instructions.
:::

The Pi runs two programs that talk over a pipe:

- **`homephone-dot`** (`packages/linked-device`, Node 22+) is the Polkadot side. It pairs with the house account, receives App calls and sends answers.
- **The phone program** (`src/homephone/phone`, Python) is the hardware side: the bell, hook, dial and handset audio, plus WebRTC voice with aiortc.

How the pieces work today:

- [The App's call protocol](https://github.com/abutlabs/homephone/blob/main/docs/linked-device-spec.md): pairing, the house account and call signalling.
- [Polkadot design](https://github.com/abutlabs/homephone/blob/main/docs/polkadot.md): how Homephone maps onto Polkadot.
- [Roadmap](https://github.com/abutlabs/homephone/blob/main/ROADMAP.md): what's done and what's next.

## For developers

The code runs on a laptop too, with stand-ins for the phone hardware:

```sh
git clone https://github.com/abutlabs/homephone.git && cd homephone
python3 -m venv .venv && . .venv/bin/activate
pip install -e ".[dev]"
pytest                          # Python tests, incl. a call against headless Chrome if installed
npm install && npm test         # Node tests (Node 22.18+)
```

## The end of stage 1

When a 5-minute Polkadot App call through the breadboard sounds clear, with no echo, and the hook, ring and dial tests pass every time, the circuit is proven. Leave the breadboard built and go on to [stage 2: solder the final board](../solder/) onto a Pi Zero 2 W.
