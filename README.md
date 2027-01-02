<div align="center">

# DS345

**DualSense and DualShock 4 on the PS3, with a touchpad and lightbar you set up yourself.**

[![Platform](https://img.shields.io/badge/Platform-PS3_CFW_(Cobra)-orange.svg)](#installation)
[![Firmware](https://img.shields.io/badge/Firmware-4.84--4.93_CEX-informational.svg)](#installation)
[![License: GPL v2](https://img.shields.io/badge/License-GPL_v2-blue.svg)](LICENSE)

[What works](#what-works) · [Installation](#installation) · [PS2 games](#step-6-optional-ps2-games) · [How it works](#how-it-works)

</div>

---

DS345 lets the **DualSense**, **DualSense Edge** and **DualShock 4** work on the
PS3 like a DualShock 3, and adds touchpad buttons, taps, swipes and lightbar
patterns. You choose them in a small offline app, which makes the plugin files.

It is a modified version of [DualBridge](https://github.com/MrPrinceYL/DualBridge)
by MrPrinceYL (GPL-2.0, commit `708177d`). The controller support itself, with
PS button, motion, rumble, battery level, pairing and PS2 games, is their work.
DS345 is not an official DualBridge release: report DS345 problems here, not
there.

> [!CAUTION]
> This plugin patches the PS3 kernel in memory while it runs. Upstream was
> tested on **4.84 Rebug REX** (Cobra 8.1) and **Evilnat 4.93** (Cobra 8.5),
> both CEX. DS345 itself was tested on **one CFW
> console** only, not on qCFW. On another kernel (such as DEX) it does nothing.
> Use it at your own risk and keep a
> [recovery USB stick](#if-the-ps3-no-longer-starts-recovery) ready.

## The DS345 app

Download [`app/DS345-Mapper.html`](app/DS345-Mapper.html) and open it in a
browser (it works offline). On the **Setup** page, for the DualSense and the
DualShock 4 separately, pick a PS3 button for:

- a click on the left, center or right zone of the touchpad
- a tap on the left, center or right zone
- a swipe up, right, down or left

The lightbar of each controller can show the player color (as in DualBridge),
stay off, show one color, breathe, blink, fade or switch between two colors,
run a rainbow, or show the battery level. Color, brightness and speed can be
set, and the page shows a preview.

More settings per controller:

- **Touch zones:** drag the two dividers to make the zones wider or narrower.
- **Sticks:** a dead zone, and how much of the travel gives 100%. A PS3
  controller reaches further into the corners than a DualSense; the default of
  90% makes up for that. 100% changes nothing.
- **L2 and R2:** a dead zone, and how much of the travel gives 100%.

**Save profile** keeps the settings in a file. **Load a profile** takes that
file, a plugin ZIP or a `ds5g.bin` from the PS3 (the plugin's settings are in
`ds5g.bin`, not in the SPRX). Profiles hold no pairing keys.

The **Test** page shows a controller connected to the computer by USB, in Chrome
or Edge: a PS3 controller with your mapping applied, sticks (also 10x center and
circularity), L2/R2, touchpad with your zones, vibration, lightbar, battery,
motion and a USB connector test. **Match DS3 corners** measures your sticks and
sets their 100% point. The page calculates what the plugin should do; it does
not read anything from the PS3. The DS3's corner value (88%) is an estimate.

**Create plugin ZIP** on the Setup page then makes the complete plugin folder with your mapping,
your merged `boot_plugins.txt`, a recovery file and the install steps.

- A finger that has moved more than 80 units (4% of the pad width) never counts
  as a tap, even if it returns. A click never also counts as a tap or swipe.
- The PS button stays the PS button. The mute button is passed on unchanged.
- Tested by its owner on one PS3 with CFW: touchpad, lightbar and rumble work.
  qCFW and other consoles are not tested. The compiled code is also tested
  against a simulated kernel (`tests/run_payload.sh`).
- None of these settings work in PS2 games.
- Touch zones, dead zones and the stick range are new and not yet tried on a
  PS3.
- A lightbar pattern needs changed builds of `ds5k.bin` and `ds4k.bin`
  (`make -C src/kernel light`). With "Player color" on both controllers the ZIP
  holds DualBridge's original files.

The main plugin (`plugin/`) is built with the open PSL1GHT SDK.

### Building

No Sony SDK is needed. The touch payload and the tests need only Ubuntu packages:

```bash
sudo apt install make python3 gcc-powerpc64-linux-gnu qemu-user
make -C src/kernel touch light PREFIX=powerpc64-linux-gnu- EXTRA_CFLAGS="-mabi=elfv1 -fno-pic -no-pie"
tests/run_payload.sh
tests/run_gestures.sh
```

Use GCC 13 (the default of Ubuntu 24.04). GCC 15 makes `ds5kl.bin` too big, and
the build stops.

`python tests/test_app.py` runs the built app in headless Chrome or Edge with a
fake controller, and checks that it calculates the same as the C code.

The plugin needs [ps3dev](https://github.com/ps3dev/ps3dev) with PSL1GHT from
after 12 December 2026 (PRX support). `PS3DEV` and `PSL1GHT` must be set:

```bash
make -C plugin
python3 app/build_app.py
```

---

## What works

| Feature | |
|---|---|
| The console sees a normal controller and gives it the next free port | Yes |
| PS button: XMB, in-game menu, wake the console from standby | Yes |
| Pair by plugging in the USB cable, no Bluetooth search | Yes |
| Plug the cable in while playing: the controller keeps its port and switches to USB | Yes |
| Cable in while the console is off: charging only, the PS button switches it on | Yes, the lightbar pulses orange while charging |
| PS menu: battery level, Turn Off the Controller, Controller Settings | Yes, over Bluetooth and USB |
| Rumble, Sixaxis motion, pressure-sensitive buttons | Yes |
| Touchpad click, tap and swipes (DualSense, DualShock 4) | Yes, tested on one CFW console |
| Player number on the controller | Player LEDs and a lightbar colour per player (player 1 = blue) |
| Up to 7 controllers at once | Yes, any mix of DualShock 3, DualShock 4, DualSense and DualSense Edge |
| PS2 games | Base controller support only; DS345 gesture mappings are not included |

| Controller | XMB, PS3 games | PS2 games | Pair by cable |
|---|---|---|---|
| DualSense | Yes | Yes | Yes |
| DualSense Edge | Yes | Yes | Yes |
| DualShock 4 (both models) | Yes | Yes | Yes |
| DualShock 3 | Yes (unchanged) | Yes (unchanged) | Yes (unchanged) |

The DualSense Edge works exactly like the DualSense; its back buttons and Fn
buttons have no DualShock 3 counterpart and are not used. The DualShock 4 has
no player LEDs: its lightbar shows the player colour. A controller paired in
the XMB also works in PS2 games, and the other way round.

---

## Installation

DS345 is a Cobra-loaded `.sprx`, not a webMAN plugin and not a firmware image;
it does not require installing a new firmware. webMAN MOD is used for FTP
file transfer, while Cobra loads the plugin from `boot_plugins.txt`.

The ZIP from the mapper app also has these steps in its `README.txt`.

You need:

- A PS3 with a **CEX** firmware from 4.84 to 4.93 (tested: 4.84 Rebug REX and
  Evilnat 4.93), **Cobra** and **webMAN MOD**
  installed. webMAN MOD runs an FTP server, which is used to copy the files.
- A Windows PC in the same network as the PS3 (cable or Wi-Fi).
- The ZIP you make with [`app/DS345-Mapper.html`](app/DS345-Mapper.html).
- A USB cable for the controller (DualSense: USB-C, DualShock 4: Micro-USB).

The plugin's folder on the PS3 is called `ds45pad` (the name of the project
DualBridge started from); keep that name.

### Step 1: find the PS3's IP address

On the PS3: **Settings > Network Settings > Settings and Connection Status
List**. Note the **IP Address**, for example `192.168.178.121`.

### Step 2: connect to the PS3 from the PC

Leave the PS3 on, in the XMB (the main menu). On the PC, open File Explorer,
click into the address bar at the top, type `ftp://` followed by the IP
address (for example `ftp://192.168.178.121`) and press Enter. You now see
the PS3's folders. (Instead of File Explorer you can use any FTP program,
such as FileZilla; user name and password are not needed.)

### Step 3: copy the plugin

1. On the PS3 side, open `dev_hdd0`, then `plugins`. If there is no
   `plugins` folder, create it (right-click > New > Folder).
2. Unpack the ZIP on the PC and copy its folder `dev_hdd0/plugins/ds45pad`
   into `plugins` on the PS3.

If FileZilla reports an "invalid character sequence", set the charset of the
site to `ISO-8859-1` in the Site Manager.

**Safer first test:** before step 4, load the plugin once with webMAN MOD
(`http://<PS3 IP>/vshplugin.ps3mapi`). If it crashes, a restart clears it.
Restart before you load it again.

### Step 4: load the plugin at boot

The PS3 loads the plugins listed in `/dev_hdd0/boot_plugins.txt`.

1. Copy `dev_hdd0/boot_plugins.txt` from the PS3 to your desktop. Keep a
   second copy as a backup.
2. Open it with Notepad and add this line at the **end** (other plugins,
   such as webMAN MOD, stay in the file above it):
   ```text
   /dev_hdd0/plugins/ds45pad/ds45pad_vsh.sprx
   ```
3. Save it and copy it back to `dev_hdd0` on the PS3, replacing the old one.

If the PS3 has no `boot_plugins.txt` at all, copy `ps3_ready/boot_plugins.txt`
from the download to `dev_hdd0`. Do **not** do this if the file exists: it
would replace your other plugins.

### Step 5: restart and pair

1. Restart the PS3.
2. Connect the controller to the PS3 with the USB cable and press the PS
   button. It is now paired and works as controller 1.
3. Unplug the cable and press the PS button: it connects over Bluetooth. From
   now on you only need the cable to charge.

### Step 6 (optional): PS2 games

PS2 games run in the PS3's built-in PS2 emulator, where the plugin is not
active. A small installer adds DualBridge to the emulator on your PS3;
afterwards the controllers behave there exactly as in the XMB (Bluetooth, PS
button, pairing and charging over the cable, rumble, LEDs, battery level,
motion). Two separate projects add more to the PS2 emulator and work together
with this patch: [PS3-PS2NetEMU-MCSlots](https://github.com/MrPrinceYL/PS3-PS2NetEMU-MCSlots)
(**Assign Slots** in the PS menu: swap memory cards during the game) and
[HeadsetRGB](https://github.com/MrPrinceYL/HeadsetRGB) (game sound in a USB
headset). See "Together with the other PS2 emulator patches" below.

1. Install [Python 3](https://www.python.org/downloads/) on the PC (free).
   In the first installer window, tick **"Add python.exe to PATH"**, then
   click Install Now.
2. PS3 on, in the XMB.
3. In the unpacked download, open the folder `ps2_netemu` and double-click
   `install_ps2_netemu.bat`. If Windows shows "Windows protected your PC",
   click **More info > Run anyway**.
4. Enter the PS3's IP address (step 1) and press Enter.
5. Wait until it says `done: patched emulator installed and verified on the
   PS3`. This takes about a minute.
6. Start a PS2 game and press the PS button on the controller. No restart
   needed.

The installer first saves a copy of the original emulator on the PS3. To take
the DualBridge patch out again, double-click `restore_ps2_netemu.bat` (the
other PS2 emulator patches stay). More details and troubleshooting:
[`ps2_netemu/README.txt`](ps2_netemu/README.txt).

**Together with the other PS2 emulator patches:** the three PS2 emulator
patches, [DualBridge](https://github.com/MrPrinceYL/DualBridge)
(controllers), [PS3-PS2NetEMU-MCSlots](https://github.com/MrPrinceYL/PS3-PS2NetEMU-MCSlots)
("Assign Slots") and [HeadsetRGB](https://github.com/MrPrinceYL/HeadsetRGB)
(headset), work in any combination and in any order. Each installer keeps
the other patches, and each patch can be updated or removed on its own. The
PS menu always shows "Headset Volume", "Assign Slots", "Controller Settings".
Use the latest release of each patch. If an installer refuses, or another
patch is gone after installing, update all of them to their latest release
and run their installers again.

> [!NOTE]
> scetool and the PS3 keys may not be redistributed, so they are not in the
> download. The installer fetches them once from aldostools' public
> repositories ([webMAN-MOD](https://github.com/aldostools/webMAN-MOD):
> `scetool.exe`, `zlib1.dll`, keys; [Mamba](https://github.com/aldostools/Mamba):
> other key files) and checks each file against a fixed hash. Sony's emulator itself
> is never downloaded or shipped: the one on your PS3 is patched.

### Updating

Repeat step 3 (replace **all** files in `/dev_hdd0/plugins/ds45pad/`: the
plugin and the `.bin` payloads belong together), restart the PS3, and for PS2
games run `install_ps2_netemu.bat` from the new download again. Your
pairings are kept.

### If the PS3 no longer starts (recovery)

1. Format a USB stick as FAT32 and put an empty text file named
   `boot_plugins.txt` on it.
2. Plug it into the USB port closest to the right edge of the PS3 and
   switch the PS3 on: it starts without plugins.
3. Connect over FTP (step 2) and put your backup of `boot_plugins.txt` back
   on `dev_hdd0`. More in [`recovery/`](recovery/).

The plugin keeps the controllers paired over the cable in
`/dev_hdd0/plugins/ds45pad/ds5_paired.bin` and their Bluetooth link keys in
`ds5_keys.bin` (DualShock 4: `ds4_paired.bin`, `ds4_keys.bin`; shared with
PS2 games through `/dev_hdd0/tmp/ds5pads.bin`).
It puts them back into the PS3 on every boot, early enough for a controller
that switched the console on with its PS button.

---

## How it works

The PS3 kernel (LV2) already has a generic HID gamepad driver
(`HidGamepadMgr`) that takes the DualSense and the DualShock 4, but only with
their 10-byte basic report: no PS button routing, no motion, no rumble, no
pairing. The plugin loads four small position-independent payloads into the
kernel through Cobra:

- **`ds5k`**: hooks the driver's report, both read (game and system) and
  ioctl entries. Switches the
  DualSense to its full report, translates it to DS3 data (buttons, sticks,
  pressure, Sixaxis), sends rumble, player LEDs and lightbar colour, answers
  the battery query and enables the full PS menu.
- **`ds5p`**: USB pairing through the kernel's own pairing manager (like a
  DS3), the Bluetooth link key, device record and wake flag (put back as soon
  as Bluetooth starts, before a controller that woke the console connects),
  the attach hook, the
  BT-to-USB handover (the USB pad takes the BT pad's registration handle, as
  the kernel's DS3 driver does, so the port stays), and charge-only mode with
  wake on the PS button.
- **`ds4k`**: the same as `ds5k` for the DualShock 4, on top
  of `ds5k`'s hooks: full report `0x11` over Bluetooth, report `0x01` over
  USB, output `0x11` / `0x05` for rumble and lightbar, charge-only mode and
  "Turn Off the Controller" on the cable.
- **`ds4p`**: USB pairing of the DualShock 4 through the same
  pairing manager (features `0x12` / `0x13`), with the DS4's own Bluetooth
  HID record (from its SDP record as documented on psdevwiki), and the
  BT-to-USB handover as `ds5p` does it for the DualSense.

**PS2 games** run in a separate emulator (`ps2_netemu`) with its own copy of
the HID and Bluetooth stack, where neither the plugin nor the payloads run.
The installer in `ps2_netemu/` patches the emulator file on your PS3 and adds
**`nex`**, a port of `ds5k` and `ds5p` for the emulator: same report
translation, rumble, LEDs, battery answer, pairing, cable handover and
charge-only mode, the same for the DualSense Edge and the DualShock 4.
It also adds the DualSense, the Edge and the DS4 to the
emulator's pad table as a DS3, so its PS menu asks for the battery level
(the table's port order and DS3 LED data are kept intact behind it). The pairing is shared: a
controller paired in the XMB works in PS2 games and the other way round.

Details and kernel offsets: [`docs/ROADMAP.md`](docs/ROADMAP.md) (German) and
the comments in [`src/kernel/`](src/kernel/).

---

## Building

- DS345 plugin and touch payload: see [above](#ds345-touchpad-mappings).
- Original plugin with all legacy modes: Sony Cell SDK (not included, proprietary), `src/build.ps1 -Variant vsh -PrxOnly`,
  then sign the PRX (for example with PSL1GHT's `make_sprx`).
- Kernel payloads: PSL1GHT `ppu-gcc`, `make` in `src/kernel/`. The build
  refuses payloads that grow into their data area or touch the TOC.
  `make nex.bin check` builds the PS2 emulator part; the installer
  (`ps2_netemu/make_ps2_netemu.py`) patches it into the emulator.

---

## Credits

DS345 exists because of these projects. Thank you!

- [MrPrinceYL](https://github.com/MrPrinceYL): [DualBridge](https://github.com/MrPrinceYL/DualBridge), the project DS345 is built on.
- [PS3DEV](https://github.com/ps3dev): [PSL1GHT](https://github.com/ps3dev/PSL1GHT) and the [ps3toolchain](https://github.com/ps3dev/ps3toolchain), the open SDK and compiler that build the DS345 plugin.

The projects DualBridge was built on, from its own credits:

- [domyno6773](https://github.com/domyno6773): [DualSense-PS3](https://github.com/domyno6773/DualSense-PS3) (DS45Pad), the project DualBridge started from.
- [Dobridp](https://github.com/Dobridp): the original [DS45Pad](https://github.com/Dobridp/DS45Pad).
- [OsirisX](https://github.com/OsirisX): [PS3xPAD](https://github.com/OsirisX/PS3xPAD).
- [aldostools](https://github.com/aldostools): webMAN MOD; Cobra and PS3 homebrew documentation.
- DualSense protocol notes from the Linux `hid-playstation` driver and the community.

## License

GPL-2.0, see [LICENSE](LICENSE). Parts of PSL1GHT are used under the MIT
license, see [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).
