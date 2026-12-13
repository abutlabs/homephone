# Homephone

A homephone for the internet age: a Raspberry Pi that turns a classic telephone into a Polkadot housephone.

The old family landline, but only people you're connected to in the Polkadot App, and have approved, can make it ring. There is no monthly bill: Polkadot carries identity and contacts.

**Status:** testnet only and early. A real Polkadot App call has been answered by the house phone program with two-way audio (on a laptop standing in for the Pi). The phone hardware is being built now. See [ROADMAP.md](ROADMAP.md).

## How it works

```
 Polkadot App (anyone's phone)                         Homephone (classic phone + Pi)
 ┌──────────────────────────┐   normal App call       ┌──────────────────────────────┐
 │ contact: "landline.01"   │────────────────────────►│ Pi: answers as the house     │
 │ (your house's account)   │   signalling: Polkadot  │ FeTAp 611: real bell, dial,  │
 └──────────────────────────┘   voice: direct WebRTC  │ handset                      │
                                                      └──────────────────────────────┘
```

* **Your house has its own Polkadot account**, for example `landline.01`. People add it as a contact and press **Call** in the Polkadot App, like calling a person.
* **The Pi answers as the house.** It speaks the Polkadot App's own chat and call protocol, so the real bell rings and lifting the handset answers.
* **Only the house's contacts can call it.** The App only allows calls between accepted contacts.
* **Voice goes directly between the two ends** (WebRTC). Calls are set up over Polkadot; audio never goes through a blockchain.

Details: [docs/polkadot.md](docs/polkadot.md) (the design), [docs/linked-device-spec.md](docs/linked-device-spec.md) (the App's call protocol), [docs/restore-spec.md](docs/restore-spec.md) (house account keys).

## Build a phone

**Step-by-step guide and build log: [abutlabs.github.io/homephone](https://abutlabs.github.io/homephone/).**

The phone stays **completely original**. You build a tiny telephone exchange, a "line board", and the phone plugs into it with its normal cord:

```
 FeTAp 611 (untouched) ── phone cord ── [ line board ] ── [ Raspberry Pi ] ── Wi-Fi ── Polkadot
                                         powers the line,   the brain: calls,
                                         rings the bell,    contacts, Polkadot
                                         reads hook & dial
```

**Three stages.** 1. Prove everything on a breadboard with a Pi 3: no soldering, a check after every step, ending with a real App call. 2. Swap the Pi for an ESP32-S3 (a €17 Wi-Fi chip running the C version of the phone program) on the same breadboard. 3. Solder the breadboard hole for hole onto a Perma-Proto board. The finished board fits in a low stand under the phone (at least 18 × 13 × 4.5 cm inside). A USB-C charger goes to the wall; the phone plugs into a TAE socket on the back. See [the finished phone](https://abutlabs.github.io/homephone/build/final/).

## What you need, and how to build it

The [build guide](https://abutlabs.github.io/homephone/build/how-it-works/) has the full parts list (one DigiKey order, about €55 before VAT, plus the phone and a Pi), the step-by-step breadboard wiring with a check after every step, and [troubleshooting](https://abutlabs.github.io/homephone/troubleshooting/). In short:

* **The phone:** a FeTAp 611, restored or second-hand, and a surface-mount TAE socket with screw terminals.
* **The brain:** a Raspberry Pi 3 Model B on the bench, an ESP32-S3-DevKitC-1-N32R16V in the finished phone.
* **The line board:** a Silvertel AG1171 and about a dozen small parts, first on a breadboard (tools: a multimeter and a small screwdriver), then soldered onto an Adafruit Perma-Proto full-size board (add a soldering iron).

### Hardware build, priced (December 2026, before VAT)

| Build | What's in it | About |
|---|---|---|
| Stage 1: Pi breadboard | Line parts, breadboard, T-Cobbler, USB sound card, Pi power supply (DigiKey) + a second-hand Pi 3 | €55 + €25 |
| Stage 2: ESP32 breadboard (adds) | ESP32-S3-DevKitC-1-N32R16V, M5Stack Audio Module, USB-C breakout, M-F jumpers | €45 |
| Stage 3: ESP32 soldered (adds) | Perma-Proto full-size board, sockets, header pins, solder and tools | €10 + €40 tools |
| Each extra phone, ESP32 | Line parts, ESP32, audio module, Perma-Proto, sockets, USB-C breakout (no Pi, no tools) | about €75 |

Rounded; check the live prices in the cart. The phone itself (FeTAp 611, €20–60 second-hand), a TAE socket (€13) and a 2 A USB-C charger come on top.

The guide's source is in [`site/`](site/). Fix a step there, not here.

## Software

**On the ESP32:** the C phone (`phone-c/`) calls through the household ringing server, peer to peer with WebRTC. Build it with Docker (`scripts/esp32-build.sh`) and flash it with `scripts/esp32-flash.sh` or Espressif's web flasher. Polkadot App calls aren't on the ESP32 yet; they go through the Pi.

**On the Pi,** the same C phone can run instead of the Python one, on the same SD card: `scripts/build-c.sh` once, then `sudo scripts/homephone-use c` or `python`.

The Pi runs two programs that talk over a pipe:

* **`homephone-dot`** (`packages/linked-device`, Node 22+) is the Polkadot side. It pairs with the house account, receives App calls and sends answers.
* **The phone program** (`src/homephone/phone`, Python) is the hardware side: the bell, hook, dial and handset audio, plus WebRTC voice with aiortc.

Pairing, the house account and running it are in [docs/linked-device-spec.md](docs/linked-device-spec.md) and `packages/linked-device/bin/`. The older milestone-1 test setup (a temporary server and LiveKit, for testing hardware without Polkadot) is described in [docs/architecture.md](docs/architecture.md).

## Development

```sh
python -m venv .venv && . .venv/bin/activate
pip install -e ".[dev]"
pytest                          # Python tests, incl. a call against headless Chrome if installed
cmake -S phone-c -B build-c && cmake --build build-c && build-c/test_core   # the C phone (needs libasound2-dev)
docker build --target c-build .   # the same, in Docker
npm install && npm test         # Node tests (Node 22.18+)
```

## Repository

```
packages/linked-device/   The Pi's Polkadot side: pairing, chat, call setup (TypeScript)
packages/protocol/        Our own call protocol (fallback route)
packages/product/         The homephone.dot page
src/homephone/phone/      The phone program: hook, ringer, audio, WebRTC
phone-c/                  The phone program in C, for the Pi (linux/) and the ESP32-S3 (esp32/)
scripts/linetest.py       Line-board tests (hook, ring, dial)
docs/                     Design, hardware, Polkadot notes
site/                     The build guide and build log (GitHub Pages)
operator/                 The operator side quest (submodule, private: abutlabs/homephone-operator)
```

### Preview the site locally

Edit the guide and see it at once, without waiting for GitHub Pages. Needs Node 24 (`site/.nvmrc`):

```sh
cd site
nvm use            # or any Node 24
npm install        # first time only
npm run dev        # http://localhost:4321/homephone/ — reloads as you save
```

`npm run build` does what GitHub does: it also fails if two parts share a breadboard hole, or a wire lands under the AG1171 or the T-Cobbler. Pushing to `main` publishes the site.

## Keys and secrets

Everything secret lives in `.secrets/`, which git ignores: the house account's recovery phrase, the Pi's pairing keys and the `homephone.dot` owner key. Back them up offline; never commit them.

## License

MIT, see [LICENSE](LICENSE).
