# SideLink

A Sidekick-style Meshtastic interface for the **M5Stack Cardputer ADV + Cap LoRa-1262**: pink headers, cyan accents, rounded message bubbles and green draft text.

**The first custom firmware build succeeded.** Compilation, host tests, flash/RAM limits and packaging checks passed. The downloaded archive and firmware checksums were also verified. Physical Cardputer and radio testing remain to be done.

## Download your firmware

1. Open [the successful build](https://github.com/ewakroplewski-debug/SideLink/actions/runs/46340713232).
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
10. Look for the **SIDELINK** splash and inbox.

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

## Controls

| Action | Control |
|---|---|
| Switch chats / known nodes | Tab |
| Find a known node | Start typing its name from Chats |
| Move in lists | Arrow-marked keys: `;` up, `.` down, `,` left, `/` right |
| Arrow functions while typing | Hold Fn with the arrow-marked key |
| Open conversation / send typed message | Enter |
| Return | Top-left Esc/backtick key |
| Settings | Hold top-left Esc/backtick key |

Follow each screen's footer hints. Controls remain those of Meshtastic ADV, rather than the old standalone SideLink sketch. No voice notes or internet radio are included.

## First hardware checks

1. Check the keyboard, settings and typing area.
2. Exchange a public-channel message and reply with a second compatible node.
3. After keys are exchanged, exchange an encrypted DM and check its encryption status in the official app.
4. Reboot and check configuration/history persistence.

An empty inbox with no compatible traffic in range is possible. A public-channel relay acknowledgement means a neighbour repeated the packet; it does not mean everyone received or read it.

## Build details

- Custom version: **v0.1.0-sidelink**.
- Base UI: Meshtastic ADV **1.1.2**, commit `18f720adf18ce355b9dc2260b7364b63b8339e5f`.
- Engine: Meshtastic **2.7.26**, commit `54e0d8d0ab2ff56b3a9ce967e53f79e49af560fb`.
- The packet send/receive, reactions and keyboard-handler functions match upstream exactly. The old SideLink AES/key code is not used.
- The existing 8-bit framebuffer remains in place to preserve memory for the radio and encryption.
- Passed budgets: application **2,210,192 / 3,000,000 bytes**; static DRAM **179,588 / 188,416 bytes**; IRAM **93,818 / 105,000 bytes**. These are configured regression budgets, not total chip capacities.
- Merged image SHA-256: `60fb44e3c994f04dc4a5c63e74e4b69d4754b45f930b380c1f87c7e64fd24e7a`.
- Firmware source commit: `6087ddfc8c18b9d4cd644aa763f905ce7a31d175`.

Source/build-file changes on main start a new build. You can also use **Actions → Build SideLink for Cardputer ADV → Run workflow**. The build compiles production firmware, checks memory limits and uploads an artifact; it does not flash a device or publish a release.

## Source and license

Based on [Meshtastic ADV](https://github.com/anton-vinogradov/meshtastic-adv) and its pinned [Meshtastic engine](https://github.com/meshtastic/firmware). GPL-3.0; see LICENSE. This is an unofficial customization, not an official Meshtastic or M5Stack release.
