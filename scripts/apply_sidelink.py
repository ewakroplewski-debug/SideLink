#!/usr/bin/env python3
"""Apply the custom renderer only to the exact upstream source it was based on."""
from pathlib import Path
import argparse
import hashlib
import json
import shutil


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--root', type=Path, required=True)
    a = p.parse_args()
    kit = Path(__file__).resolve().parents[1]
    info = json.loads((kit / 'UPSTREAM.json').read_text())
    target = a.root / 'overlay/src/advui'
    before = (target / 'AdvUI.cpp').read_bytes()
    if hashlib.sha256(before).hexdigest() != info['original_ui_sha256']:
        raise SystemExit('Upstream UI differs from the reviewed version; no files changed.')
    (a.root / '.sidelink-original-ui.cpp').write_bytes(before)
    for name in ('AdvUI.cpp','SideLinkTheme.h'):
        shutil.copy2(kit / 'custom' / name, target / name)
    print('Applied SideLink renderer to the matching upstream source.')


if __name__ == '__main__':
    main()
