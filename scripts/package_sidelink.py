#!/usr/bin/env python3
"""Package only a newly built custom factory image with the matching Unicode font."""
from pathlib import Path
import argparse
import hashlib
import json
import shutil
import struct
import subprocess

FONT_OFFSET = 0x340000
FONT_SIZE = 0x230000
FLASH_SIZE = 0x800000
BUILD_ENV = 'm5stack-cardputer-adv-advui'


def require(ok, why):
    if not ok:
        raise ValueError(why)


def merge(factory, font):
    require(len(factory) >= 0x10020, 'Factory image is truncated')
    require(factory[0] == 0xE9 and struct.unpack_from('<H', factory, 12)[0] == 9,
            'Expected ESP32-S3 bootloader header')
    require(factory[0x10000] == 0xE9 and struct.unpack_from('<H', factory, 0x1000C)[0] == 9,
            'Expected ESP32-S3 application header at 0x10000')
    require(b'SIDELINK' in factory[0x10000:], 'Not a SideLink custom image; refusing stock firmware')
    require(len(factory) <= FONT_OFFSET, 'Factory image overlaps font partition')
    require(font[:4] in (b'AUF1', b'AUF2') and len(font) <= FONT_SIZE, 'Invalid or oversized font')
    found = {}
    for off in range(0x8000, 0x8C00, 32):
        magic, kind, sub, address, size, rawlabel, flags = struct.unpack_from('<HBBII16sI',factory,off)
        if magic != 0x50AA:
            break
        found[rawlabel.split(b'\0',1)[0].decode()] = (kind,address,size)
    require(found.get('app0') == (0,0x10000,0x330000), 'Unexpected application partition')
    require(found.get('font') == (1,FONT_OFFSET,FONT_SIZE), 'Unexpected font partition')
    require(found.get('spiffs') == (1,0x670000,0x180000), 'Unexpected filesystem partition')
    result = factory + b'\xff'*(FONT_OFFSET-len(factory)) + font
    require(len(result) < 0x670000 and len(result) <= FLASH_SIZE, 'Image reaches filesystem')
    require(result[:len(factory)] == factory and result[FONT_OFFSET:] == font, 'Merged bytes differ')
    return result


def commit(path):
    return subprocess.check_output(['git','-C',str(path),'rev-parse','HEAD'],text=True).strip()


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--root', type=Path, required=True)
    p.add_argument('--out', type=Path, required=True)
    a = p.parse_args()
    build = a.root / 'firmware/.pio/build' / BUILD_ENV
    candidates = list(build.glob('*.factory.bin'))
    require(len(candidates)==1, f'Expected exactly one new factory image, found {len(candidates)}')
    # Intentionally never fall back to docs/firmware.factory.bin (that is stock firmware).
    image = merge(candidates[0].read_bytes(),(a.root/'docs/unifont.bin').read_bytes())
    a.out.mkdir(parents=True,exist_ok=True)
    output = a.out/'SideLink-Cardputer-ADV-merged.bin'
    output.write_bytes(image)
    digest = hashlib.sha256(image).hexdigest()
    (a.out/'SHA256SUMS.txt').write_text(digest+'  '+output.name+'\n')
    info = {'custom_version':'v0.3.0-sidelink','upstream_ui_commit':commit(a.root),
            'engine_commit':commit(a.root/'firmware'),'environment':BUILD_ENV,
            'image_sha256':digest,'image_size':len(image),'flash_offset':'0x0',
            'hardware_tested':False,'status':'Compiled custom build; hardware/RF checks still required',
            'source_sha256':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in
                             sorted((a.root/'overlay/src/advui').glob('SideLink*')) + [a.root/'overlay/src/advui/AdvUI.cpp',a.root/'overlay/src/advui/AdvUI.h']}}
    (a.out/'BUILD_INFO.json').write_text(json.dumps(info,indent=2)+'\n')
    shutil.copy2(a.root/'LICENSE',a.out/'LICENSE')
    src = a.out/'custom-source'
    src.mkdir(exist_ok=True)
    for name in ('AdvUI.cpp','AdvUI.h','SideLinkTheme.h','SideLinkStartup.h',
                 'SideLinkApps.h','SideLinkApps.cpp','SideLinkTools.h','SideLinkVoice.h','SideLinkVoice.cpp'):
        shutil.copy2(a.root/'overlay/src/advui'/name,src/name)
    (a.out/'READ_BEFORE_FLASHING.txt').write_text('''SideLink for Cardputer ADV + Cap LoRa-1262
CUSTOM BUILD: compiled, but not tested on physical hardware.

Flash SideLink-Cardputer-ADV-merged.bin as FULL FIRMWARE at address 0x0.
It includes bootloader, partition table, custom application and Unicode font.
It replaces a launcher. Do not install it in a launcher's app/OTA slot.
Back up existing configuration/keys before flashing or erasing.
Keep the antenna attached. Use Chrome or Edge and a USB data cable.

Browser flashing tool: https://espressif.github.io/esptool-js/
1. Power OFF. Hold G0 while connecting USB, then release G0.
2. Connect to the Cardputer port in the flasher.
3. Choose this merged file and flash address 0x0.
4. Keep flash mode/frequency/size from the image if offered (keep/auto).
5. Start programming; leave the cable attached until complete.
6. Press reset or reconnect without holding G0 to run it.
7. Long-press Esc, choose onboard Cap LoRa, US region, and a modem preset
   matching the local mesh (commonly LongFast). Leave frequency automatic
   for the first test; do not copy SideLink's old fixed 915.0 MHz setting.

Tab switches chats/node list; type a name to find a known node;
Enter opens a conversation, type then Enter sends; Esc returns.
Arrow functions on the Cardputer: hold Fn with ; up, . down,
, left, / right. Use the on-screen hints for each view.

Public/default channel messages are readable by other users of that channel.
Direct-message encryption, public-key exchange and routing are handled by the
embedded Meshtastic engine, not the old SideLink AES code.
Wait for a recipient's key; a known node is not proof of a current route.
A channel checkmark means a relay was heard, not that every person read it.
This build starts on a three-page retro home menu. Use TAB to change pages,
1-6 to open an app, and ESC to return. It preserves GPS/status and Wi-Fi,
MQTT/Bluetooth controls. Wi-Fi Radio is replaced with local Voice Memos:
1-3 selects a slot, ENTER records/stops (10 sec max), P plays, D then Y deletes.
No SD is required. Recordings are local; they are not sent over the mesh.
Notes: one 512-character note; ENTER newline, TAB save, ESC save/back.
Calculator: type + - * / and parentheses; ENTER evaluates; C clears.
Calendar: left/right changes month; T today, using the device clock/UTC offset.
Space Shooter is the only game: A/D move, SPACE fires, ENTER restarts game over.
The approved startup artwork, neon palette and pixel menus are included.
Wi-Fi and phone Bluetooth follow Meshtastic's mutually exclusive setup.
Audio, simultaneous mesh traffic, GPS and runtime heap need physical testing.

For validation: send a channel message to a compatible second node, receive
its reply, then test a DM with keys exchanged and verify the private lock
in the official Meshtastic app. Reboot and verify history/keyboard behavior.
Keep build info and this custom source with the binary.
Upstream source: https://github.com/anton-vinogradov/meshtastic-adv
See BUILD_INFO.json for exact commits. License: GPL-3.0.
''')
    print('Packaged',output,'SHA256',digest)


if __name__ == '__main__':
    main()

