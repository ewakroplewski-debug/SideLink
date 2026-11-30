# SideLink

A retro pocket-computer interface for the **M5Stack Cardputer ADV + Cap LoRa-1262**: an icon desktop, pink/cyan/green colors, message bubbles, GPS, connection controls and experimental Wi-Fi radio.

![Two-page home layout preview; sample status, not a device capture](docs/home-layout.svg)

**The v0.2 custom firmware build succeeded.** Compilation, host tests, flash/RAM limits and packaging checks passed. The downloaded archive and firmware checksums were also verified. Physical Cardputer and radio testing remain to be done.

## Download your firmware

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

## Retro desktop and controls

The device now boots to an icon desktop. **Tab switches between its two pages**; **1–6 opens the corresponding app** on the current page. The arrow-marked keys move selection; Enter opens it. Esc returns to the desktop from Chats, Nodes and the device pages. Hold Esc for Settings.

| Number | Home page 1 | Home page 2 |
|---|---|---|
| 1 | Chats | MQTT |
| 2 | Channels | Bluetooth |
| 3 | Nodes | Web Radio |
| 4 | GPS | Stopwatch |
| 5 | Battery / Radio Status | Settings |
| 6 | Wi-Fi | Help |

**Chats** is message history and can be empty. **Channels** opens configured public/group channels even before messages arrive. **Nodes** lists known devices and lets you choose a DM recipient. Their existing search, favourites, history, emoji and reply features remain available.

In a conversation, type and Enter sends; Esc returns. In lists the arrow-marked `; . , /` keys navigate directly. While typing, use Fn for their arrow functions. Use the footer hints for that view.

### Wi-Fi, MQTT and Bluetooth

Wi-Fi and MQTT open the existing configuration pages directly; Wi-Fi includes connection/IP/signal status. MQTT retains the existing broker, credential, encryption, TLS and channel opt-in controls.

The Bluetooth page is for **Meshtastic phone pairing or a Meshtastic companion radio**, not Bluetooth audio/headphones. When Wi-Fi pauses phone Bluetooth, the page says so. Enter can switch back to phone Bluetooth by turning Wi-Fi off, saving and rebooting. The page explains this before the action. Pair with the official Meshtastic app; the PIN appears on the Cardputer.

Advanced Meshtastic configuration, maps, telemetry, traceroute and administration remain available through the official app. These pages do not reproduce the entire phone application on the 240×135 screen.

### GPS

The GPS page shows receiver/fix state, satellites in the receiver's fix data, coordinates, altitude, fix age and speed when available. It shows placeholders instead of invented coordinates before a fix; fixed-position mode is labelled separately. Enter opens the existing GPS on/off setting.

The cap needs a clear outdoor sky view for its first fix. Enabling GPS does not guarantee immediate reception. Viewing this page does not change the engine's existing position-sharing configuration; manage broadcasting/privacy in Meshtastic settings. Speed is labelled according to this pinned driver's actual stored km/h units.

### Wi-Fi radio — experimental, audio test needed

1. Open **Wi-Fi** on home page 1; configure a 2.4 GHz network and let the device reconnect/reboot.
2. Return home, press **Tab** for page 2 and **3** for Web Radio.
3. Left/right selects a preset. Enter starts/stops playback.
4. **= / +** raises volume; **- / _** lowers it. **W** opens Wi-Fi settings.
5. Esc leaves the radio and releases its buffers and I2S output. Notification audio is restored.

The three MP3 presets are Groove Salad, Drone Zone and Radio Paradise. Stream availability can change. Playback uses the built-in speaker or wired audio output; it does not use LoRa bandwidth. It shares the already-included ESP8266Audio library and lends the existing audio output exclusively to the MP3 decoder. No ESP32-audioI2S/PSRAM requirement was added.

The radio only allocates its source, buffer and decoder when requested. It refuses to start with insufficient heap and reports stream/codec/network failures. Mesh processing remains scheduled while playback runs, but real-world playback and simultaneous radio behaviour have not been tested here. No extra local-FM module is required or used.

### Stopwatch

Enter starts/pauses; R resets. It keeps counting while you visit other pages. It is a local tool and sends nothing over the mesh.

## First hardware checks

1. Check the desktop, keyboard, settings and typing area.
2. Exchange a public-channel message and reply with a second compatible node.
3. After keys are exchanged, exchange an encrypted DM and check its encryption status in the official app.
4. Take the GPS outside and verify its fix/age display.
5. Test the Wi-Fi station playback, volume, stop/exit and Bluetooth switch.
6. Reboot and check configuration/history persistence.

An empty inbox with no compatible traffic in range is possible. A public-channel relay acknowledgement means a neighbour repeated the packet; it does not mean everyone received or read it.

## Build details

- Custom version: **v0.2.0-sidelink**.
- Base UI: Meshtastic ADV **1.1.2**, commit `18f720adf18ce355b9dc2260b7364b63b8339e5f`.
- Engine: Meshtastic **2.7.26**, commit `54e0d8d0ab2ff56b3a9ce967e53f79e49af560fb`.
- The packet send/receive and reaction functions match upstream exactly. The keyboard handler is extended for the new desktop and device pages. The old SideLink AES/key code is not used.
- The existing 8-bit framebuffer remains in place to preserve memory for the radio and encryption.
- Passed budgets: application **2,344,560 / 3,000,000 bytes**; static DRAM **179,676 / 188,416 bytes**; IRAM **93,818 / 105,000 bytes**. These are configured regression budgets, not total chip capacities.
- Merged image SHA-256: `7d2e681d714aa80b060a9c40d4524ee80a8a2cc6259c95ec43f0fe185843695b`.
- Firmware source commit: `33191717ab77282bc986b36c1ac22083bdabeba7`.

Source/build-file changes on main start a new build. You can also use **Actions → Build SideLink for Cardputer ADV → Run workflow**. The build compiles production firmware, checks memory limits and uploads an artifact; it does not flash a device or publish a release.

## Source and license

Based on [Meshtastic ADV](https://github.com/anton-vinogradov/meshtastic-adv) and its pinned [Meshtastic engine](https://github.com/meshtastic/firmware). GPL-3.0; see LICENSE. This is an unofficial customization, not an official Meshtastic or M5Stack release.
