# SideLink

A retro pocket-computer interface for the **M5Stack Cardputer ADV + Cap LoRa-1262**: an icon desktop, neon cyan/purple/yellow/pink/green colors, message bubbles, GPS, connection controls Voice Memos, Notes, Calculator, Calendar and Space Shooter.

![Approved startup artwork](docs/startup-approved.png)

**v0.3 review build passed:** production compilation, host/app tests, memory
limits and packaging succeeded in [this build](https://github.com/ewakroplewski-debug/SideLink/actions/runs/46450349316).
The update is in [PR #1](https://github.com/ewakroplewski-debug/SideLink/pull/1),
with the approved artwork encoded directly in flash for the 240×135 screen.
Hardware testing is still needed. Nothing has been merged or flashed.

## Previous v0.2 firmware download

1. Open [the successful build](https://github.com/ewakroplewski-debug/SideLink/actions/runs/46346018588).
2. Sign in to GitHub if prompted.
3. Scroll to **Artifacts**, then click **SideLink-Cardputer-ADV-Firmware**.
4. Extract the downloaded ZIP.
5. Find **SideLink-Cardputer-ADV-merged.bin** and **READ_BEFORE_FLASHING.txt**.

The merged `.bin` is the file to flash. It contains the custom application, boot files and Unicode font. The source ZIP and C++ files are not flashable firmware. GitHub retains this first build's artifact until December 29, 2026, Chicago time; a later build can regenerate it.

## Install on your Cardputer ADV

**Flashing replaces the existing firmware/launcher. Back up any existing configuration, keys or history you want to keep.**

1. Unplug the Cardputer and switch it **OFF**.
2. Seat the Cap LoRa-1262 and attach its matching antenna. Keep the antenna attached when transmitting.
3. Hold the physical **G0** button while connecting a **USB-C data cable** to the computer, then release G0. A blank screen in download mode is normal.
4. In desktop **Chrome or Edge**, open [Espressif's browser flasher](https://espressif.github.io/esptool-js/).
5. Connect to the Cardputer's USB serial port. If no port appears, try another data cable and repeat step 3.
6. Select **SideLink-Cardputer-ADV-merged.bin** and set **Flash Address** to **`0x0`**.
7. Keep flash mode/frequency/size from the image where **Keep/Auto** is offered. This is an **ESP32-S3 with 8 MB flash**.
8. Start programming and wait for successful completion. Leave the USB cable connected while writing.
9. Press reset. If necessary, unplug, switch ON, and reconnect **without holding G0**.
10. Look for the **SIDELINK** splash and icon desktop (not the old empty-history home screen).

Use this as **full firmware at address `0x0`**, not an M5Launcher app/OTA-slot installation. A full erase deletes existing data; preserve what you need before choosing it.

## Set up the mesh

1. Hold the **top-left Esc/backtick key** for about a second to open Settings.
2. Choose **Onboard / Cap LoRa** mode if needed.
3. Set the region to **US** for use in the United States.
4. Choose the same modem preset and channel settings as the people you want to reach. **LongFast** is a common public-mesh preset.
5. Keep frequency/channel selection automatic for the first test. Do not copy the old SideLink sketch's fixed 915.0 MHz setting.
6. Set your owner name and clock settings. Radio-setting changes can reboot the device.

## Public and private conversations

- **Public/default channel:** other users with compatible radio/channel settings can read it. Its default shared key is public.
- **Direct message:** select a known node to open a conversation. The embedded Meshtastic engine handles public-key exchange and encrypted DMs. Wait for the recipient's public key; seeing a node does not prove it is currently reachable.
- The UI does not add decorative security locks that assume encryption. Use the official Meshtastic app to check a private conversation's encryption status during the first hardware test.

Both conversations run on Meshtastic. Other radios use normal compatible Meshtastic firmware and do not need this theme. Generic raw-LoRa devices do not automatically share this protocol.

## Retro desktop and controls (v0.3)

The device now boots to an icon desktop. **Tab cycles through its three pages**; **1–6 opens the corresponding app** on the current page. The arrow-marked keys move selection; Enter opens it. Esc returns to the desktop from Chats, Nodes and the device pages. Hold Esc for Settings.

| Number | Home page 1 | Home page 2 | Home page 3 |
|---|---|---|---|
| 1 | Chats | MQTT | Notes |
| 2 | Channels | Bluetooth | Calculator |
| 3 | Nodes | Voice Memos | Calendar |
| 4 | GPS | Stopwatch | Space Shooter |
| 5 | Battery / Radio Status | Settings | — |
| 6 | Wi-Fi | Help | — |

**Chats** is message history and can be empty. **Channels** opens configured public/group channels even before messages arrive. **Nodes** lists known devices and lets you choose a DM recipient. Their existing search, favourites, history, emoji and reply features remain available.

In a conversation, type and Enter sends; Esc returns. In lists the arrow-marked `; . , /` keys navigate directly. While typing, use Fn for their arrow functions. Use the footer hints for that view.

### Wi-Fi, MQTT and Bluetooth

Wi-Fi and MQTT open the existing configuration pages directly; Wi-Fi includes connection/IP/signal status. MQTT retains the existing broker, credential, encryption, TLS and channel opt-in controls.

The Bluetooth page is for **Meshtastic phone pairing or a Meshtastic companion radio**, not Bluetooth audio/headphones. When Wi-Fi pauses phone Bluetooth, the page says so. Enter can switch back to phone Bluetooth by turning Wi-Fi off, saving and rebooting. The page explains this before the action. Pair with the official Meshtastic app; the PIN appears on the Cardputer.

Advanced Meshtastic configuration, maps, telemetry, traceroute and administration remain available through the official app. These pages do not reproduce the entire phone application on the 240×135 screen.

### GPS

The GPS page shows receiver/fix state, satellites in the receiver's fix data, coordinates, altitude, fix age and speed when available. It shows placeholders instead of invented coordinates before a fix; fixed-position mode is labelled separately. Enter opens the existing GPS on/off setting.

The cap needs a clear outdoor sky view for its first fix. Enabling GPS does not guarantee immediate reception. Viewing this page does not change the engine's existing position-sharing configuration; manage broadcasting/privacy in Meshtastic settings. Speed is labelled according to this pinned driver's actual stored km/h units.

### Voice Memos — no microSD needed

Wi-Fi Radio and its MP3/network stream buffers have been removed. Voice Memos
uses the ADV's ES8311 microphone and speaker, with three local slots in internal
flash. These recordings are local and are never sent over LoRa, MQTT or Bluetooth.

- **1–3:** select a slot. **Enter:** record or stop; recording stops at 10 seconds.
- **P:** play the selected memo. **Enter/Esc:** stop; Esc also returns home.
- **D**, then **Y:** delete the selected memo. Recording never overwrites a full slot.
- Format: 16 kHz unsigned 8-bit mono PCM, at most 160,000 bytes per slot.
- New recordings use a temporary file and are renamed only after their header
  is finalized. Incomplete temporary files are never offered for playback.
- The app reserves 256 KiB of free filesystem space before recording and checks
  both free heap and the largest free block before allocating I2S DMA buffers.
- The pinned legacy I2S driver owns audio exclusively during a memo; alert audio
  is restored on exit. Microphone levels and simultaneous mesh reception need
  physical hardware testing. Flash latency can cause audio gaps under heavy load.

### Notes, Calculator and Calendar

**Notes:** one editable local note of up to 512 ASCII characters. Enter inserts a
newline; Backspace edits; Tab saves. Esc saves and returns home. Failed saves
keep edits in RAM and leave the note open so Tab can retry. Notes use the existing
atomic SafeFile transaction and reserve space for message persistence.

**Calculator:** type arithmetic with `+ - * /`, decimals and parentheses. Enter
calculates; C clears; Backspace edits. Division by zero, invalid input and
non-finite results show an error. Operator precedence and unary signs work.

**Calendar:** browse months with left/right; T returns to the current month.
It uses the device clock and configured UTC offset, highlighting today. An unset
clock is labelled. This is a month viewer; it does not schedule events or alarms.

### Space Shooter (the only game)

On home page 3, press 4. Use A/D or left/right to move and Space to shoot.
Shoot the falling aliens before they reach the bottom. Enter restarts after game
over; Esc returns home. Game state is under 128 bytes, and updates are scheduled
at 20 Hz without a blocking game loop. No Snake, Falling Blocks or Pong is added.

### Artwork, pixel fonts and sounds

The supplied approved image is preserved as the source PNG. Its device-size
version is encoded into RGB332 runs in flash: **8,342 bytes**, no decoder, image
heap allocation or extra framebuffer. `scripts/encode_startup.py` regenerates it
(Pillow required only for regeneration). The artwork contains illustrative
“LoRa READY / Wi-Fi SEARCHING” text; live connectivity is shown on the desktop
and status pages after startup.

Menus use the built-in Font0 pixel bitmap font. Messages retain the embedded
9×15 bitmap font, extended Latin glyphs, Unicode fallback and emoji support.
Cyan, purple, yellow, pink and green are quantized for the 8-bit canvas; its
contrast checks protect panels and message bubbles from disappearing.

A short ascending RTTTL startup melody and three-note notification chime reuse
the existing audio engine. Notifications keep the existing favourites-only
policy. The microphone never records automatically.

### Stopwatch

Enter starts/pauses; R resets. It keeps counting while you visit other pages. It is a local tool and sends nothing over the mesh.

## First hardware checks

1. Check the desktop, keyboard, settings and typing area.
2. Exchange a public-channel message and reply with a second compatible node.
3. After keys are exchanged, exchange an encrypted DM and check its encryption status in the official app.
4. Take the GPS outside and verify its fix/age display.
5. Test all memo slots: record, playback, delete, reboot persistence, and notification audio after exit.
6. Test Notes save/reopen, calculator errors, calendar clock/offset, Space Shooter and Bluetooth switching.
7. Reboot and check configuration/history persistence.

An empty inbox with no compatible traffic in range is possible. A public-channel relay acknowledgement means a neighbour repeated the packet; it does not mean everyone received or read it.

## Build details

- Custom version: **v0.3.0-sidelink**.
- Base UI: Meshtastic ADV **1.1.2**, commit `18f720adf18ce355b9dc2260b7364b63b8339e5f`.
- Engine: Meshtastic **2.7.26**, commit `54e0d8d0ab2ff56b3a9ce967e53f79e49af560fb`.
- The packet send/receive and reaction functions match upstream exactly. The keyboard handler is extended for the new desktop and device pages. The old SideLink AES/key code is not used.
- The existing 8-bit framebuffer remains in place to preserve memory for the radio and encryption.
- Regression limits stay at application **3,000,000 bytes**, static DRAM
  **188,416 bytes**, IRAM **105,000 bytes**. See VALIDATION.txt for this branch's results.
- On-demand legacy I2S DMA replaces the MP3 decoder and HTTP buffering. Notes,
  calculator and game state are fixed-size; the shared 8-bit framebuffer remains.
- Pull requests run the production build, packet-handler preservation checks,
  upstream host tests, new tool/startup tests, packaging tests and memory limits.

Pull requests and source/build-file changes on main start a new build. You can also use **Actions → Build SideLink for Cardputer ADV → Run workflow**. The build compiles production firmware, checks memory limits and uploads an artifact; it does not flash a device or publish a release.

## Source and license

Based on [Meshtastic ADV](https://github.com/anton-vinogradov/meshtastic-adv) and its pinned [Meshtastic engine](https://github.com/meshtastic/firmware). GPL-3.0; see LICENSE. This is an unofficial customization, not an official Meshtastic or M5Stack release.

