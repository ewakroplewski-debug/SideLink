# SideLink

A Sidekick-style Meshtastic build for the Cardputer ADV.

Custom Cardputer ADV / Cap LoRa-1262 interface based on the uploaded Meshtastic ADV source at commit `18f720adf18ce355b9dc2260b7364b63b8339e5f` (UI 1.1.2, pinned Meshtastic 2.7.26 engine).

**This download contains customized source and an online build workflow. It does not contain compiled firmware. Do not flash the HTML preview or either C++ file.**

Builds and downloads: https://github.com/ewakroplewski-debug/SideLink/actions

Open **START_HERE.html** for the step-by-step build and installation guide.

## What changes

- SideLink splash and inbox title.
- Original SideLink pink/cyan/green RGB565 palette with slightly brighter panel and border colors that remain distinct on the existing 8-bit framebuffer.
- Rounded incoming/outgoing message frames, aligned to the left/right.
- Pink selection rail and unread envelopes.
- Green draft text and a contrasting composer area.
- Consistent palette across settings, node lists, Unicode and emoji views.

## What provides the messaging

The Meshtastic ADV engine and its existing packet, key-exchange, DM, channel, routing, BLE and storage logic remain the base. This is a source customization of that project, not the uploaded sideLink.ino with an added library. No original SideLink AES code or shared test key is used.

The send, receive, reactions and keyboard-handler functions are compared byte for byte with upstream by the included verification script. This checks the scope of this customization; it is not a cryptographic audit of Meshtastic. The original memory-saving RGB332 canvas remains in place. A source-index field groups bubble lines independently of possibly missing/reused packet IDs.

Default/public channel traffic is readable by others using that channel. Wait for the recipient's public key before sending an encrypted DM. Node discovery does not imply a current route. Other devices use normal compatible Meshtastic firmware and do not need this visual theme.

Existing upstream controls are retained: Tab toggles chats/nodes, Enter opens/sends, Esc returns and long-press Esc opens settings. Arrow functions use the Cardputer's Fn layer. No Fn+T/R/V behavior is imported from the old sketch. No voice notes or internet radio are included.

## Verification performed here

- Original C++ host behavior and persistence tests passed with AddressSanitizer/UBSan; leak detection was disabled because the execution environment runs under ptrace.
- Original production UI behavior, Unicode/Latin glyph, text-width, wrapping and compact-name tests passed.
- New theme geometry, bubble rendering calls, short/long message bounds, selection borders, and 8-bit palette separation checks passed.
- A byte-for-byte comparison confirmed the packet send/receive and keyboard handlers are unchanged.
- Firmware packager accepted a synthetic valid layout and rejected stock, malformed, truncated and incompatible layouts. It requires an actual newly built `.factory.bin`, checks ESP32-S3 headers and app/font/filesystem partition offsets, and checks the custom SideLink marker.
- **ESP32 firmware compilation, memory budget checks and real hardware/RF tests are pending.** The workflow performs compilation and size checks before making a firmware artifact available. Physical testing remains necessary afterward.

## Online build

Create a new private GitHub repository with a README, upload this folder's contents (including `.github`) at the repository root, and run **Actions → Build SideLink for Cardputer ADV → Run workflow**. The workflow builds automatically when source or build files change on main, and can also be run manually. It has read-only repository permissions. It downloads the exact original project and recursively fetches its pinned engine, applies the checked custom renderer, builds production firmware, checks sizes and uploads an artifact. It does not publish a release, modify upstream, flash a device or use the original project's lab/publishing workflows.

Download the artifact **SideLink-Cardputer-ADV-Firmware** only after the workflow succeeds. Inside it, `SideLink-Cardputer-ADV-merged.bin` is the full image for address `0x0`. The Unicode font is included. The artifact also includes build provenance, checksums, license, custom sources and flashing instructions. If the workflow fails, do not substitute the original project's stock binaries; retain the failed step's log for diagnosis.

## Local build (optional, for an existing development setup)

Requires Git with recursive submodules, Python 3.11, a C++17 compiler, Bash/Perl, and the pinned dependencies. Build in a clean directory next to this kit:

```bash
git clone https://github.com/anton-vinogradov/meshtastic-adv.git upstream
git -C upstream checkout 18f720adf18ce355b9dc2260b7364b63b8339e5f
git -C upstream submodule update --init --recursive
python3 scripts/apply_sidelink.py --root upstream
python3 scripts/check_sidelink.py --root upstream --original upstream/.sidelink-original-ui.cpp
bash upstream/scripts/test-host.sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install --require-hashes --no-deps -r upstream/requirements/pip.txt
python -m pip install --require-hashes -r upstream/hil/requirements.txt
python -m pip install --require-hashes --no-deps -r upstream/requirements/platformio.txt
(cd upstream && GITHUB_REF_NAME=v0.1.0-sidelink python scripts/hil.py build-release)
python upstream/scripts/check-size.py upstream/firmware/.pio/build/m5stack-cardputer-adv-advui
python scripts/package_sidelink.py --root upstream --out dist
```

Do not rerun the apply script on an already customized tree; it deliberately rejects mismatched input. Start again from the clean pinned source if needed.

## Upstream and license

- Meshtastic ADV: https://github.com/anton-vinogradov/meshtastic-adv
- Meshtastic engine: https://github.com/meshtastic/firmware (the recursive checkout pins the engine and dependencies)
- GPL-3.0; see LICENSE. Original attribution remains in the upstream source. This is an unofficial customization, not an official Meshtastic or M5Stack release.
