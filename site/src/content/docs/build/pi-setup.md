---
title: 2. Set up the Pi
description: Put Raspberry Pi OS on the SD card and log in to the Pi from your laptop over Wi-Fi.
---

You'll talk to the Pi from your laptop over the network (SSH). It never needs a screen or keyboard.

:::caution[A USB cable to your laptop won't work]
On a Pi 3, plugging one of its USB ports into your laptop gives no connection: both sides are USB *hosts*, and the Pi 3's micro-USB port only takes power. Unplug that cable; everything goes over Wi-Fi.
:::

## Put Raspberry Pi OS on the card

1. Install **Raspberry Pi Imager** on your laptop from [raspberrypi.com/software](https://www.raspberrypi.com/software/).
2. Put the microSD card in your laptop's card slot or a USB card reader. Even if your Pi came with a card, write it fresh: a second-hand card's system and password are unknown.
3. In Imager, choose:
   - **Device:** your Pi (Raspberry Pi 3 for the prototype, Raspberry Pi Zero 2 W for the final phone).
   - **Operating system:** *Raspberry Pi OS (other)* → **Raspberry Pi OS Lite (64-bit)**. Lite has no desktop, which saves memory.
   - **Storage:** your microSD card. Check it's the card: Imager erases whatever you pick.
4. When it asks about OS customisation, choose **Edit settings** and set:
   - **Hostname:** `homephone-1` (phone 2 becomes `homephone-2`).
   - **Username and password:** username `pi` and a password you'll remember.
   - **Wireless LAN:** your Wi-Fi name and password, and your country.
   - **Services** tab: **Enable SSH**, with password authentication.
5. Write the card. It takes a few minutes. If your Mac then says *"The disk you inserted was not readable"*, click **Ignore** and eject: that's normal.

:::note[2.4 GHz Wi-Fi only]
The Pi 3 Model B and the Pi Zero 2 W only see **2.4 GHz** networks. If your router has a separate "-5G" network, enter the other one.
:::

## First boot

1. Put the card in the Pi and plug in the power. The red light stays on; the green one flickers while it reads the card. Give it 2–3 minutes the first time.
2. On your laptop, open a terminal (on a Mac: the *Terminal* app) and run:

   ```sh
   ssh pi@homephone-1.local
   ```

   Type `yes` to the fingerprint question, then your password. You're now typing on the Pi.

3. Update it:

   ```sh
   sudo apt update && sudo apt full-upgrade -y
   ```

<div class="check">

**Check:** `hostname` prints `homephone-1`.

</div>

**`homephone-1.local` not found?** Look up the Pi's address in your router's list of devices and use `ssh pi@<that address>`. Still nothing: plug an Ethernet cable from the Pi into your router (Pi 3) and try again. If the green light never flickers, the Pi isn't reading the card: write it again.

## Get the Homephone code

```sh
sudo apt install -y git python3-gpiozero python3-lgpio alsa-utils
git clone https://github.com/abutlabs/homephone.git
```

The line board tests in the next steps use `homephone/scripts/linetest.py`. When the steps say **"Check, on the Pi"**, log in with `ssh` and run the commands from the `homephone` folder.

Before wiring anything, shut the Pi down properly: `sudo poweroff`, wait for the green light to stop, then unplug it.
