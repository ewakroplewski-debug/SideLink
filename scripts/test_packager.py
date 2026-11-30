"""Exercise the real merger without producing a fake firmware artifact."""
import struct
import json
from pathlib import Path
import shutil
import tempfile
from unittest.mock import patch
from package_sidelink import main
import unittest
from package_sidelink import merge


def factory():
    f=bytearray(0x11000)
    f[0]=f[0x10000]=0xe9
    struct.pack_into('<H',f,12,9)
    struct.pack_into('<H',f,0x1000c,9)
    f[0x10100:0x10108]=b'SIDELINK'
    for i,(name,kind,off,size) in enumerate([
        ('app0',0,0x10000,0x330000),('font',1,0x340000,0x230000),('spiffs',1,0x670000,0x180000)
    ]):
        struct.pack_into('<HBBII16sI',f,0x8000+i*32,0x50aa,kind,0,off,size,name.encode(),0)
    return f


class Packaging(unittest.TestCase):
    def setUp(self):
        self.f=factory()
        self.font=b'AUF2'+bytes(16)

    def test_package_current_sources(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d)/'upstream';out=Path(d)/'dist'
            build=root/'firmware/.pio/build/m5stack-cardputer-adv-advui'
            build.mkdir(parents=True)
            (build/'firmware-test.factory.bin').write_bytes(self.f)
            (root/'docs').mkdir()
            (root/'docs/unifont.bin').write_bytes(self.font)
            (root/'LICENSE').write_text('test fixture')
            kit=Path(__file__).resolve().parents[1]
            shutil.copytree(kit/'custom',root/'overlay/src/advui')
            with patch('sys.argv',['package_sidelink.py','--root',str(root),'--out',str(out)]), patch('package_sidelink.commit',return_value='test'):
                main()
            self.assertEqual(json.loads((out/'BUILD_INFO.json').read_text())['custom_version'],json.loads((kit/'UPSTREAM.json').read_text())['version'])
            for name in ('SideLinkVoice.cpp','SideLinkApps.cpp','SideLinkStartup.h'):
                self.assertEqual((out/'custom-source'/name).read_bytes(),(kit/'custom'/name).read_bytes())
            self.assertIn('Voice Memos',(out/'READ_BEFORE_FLASHING.txt').read_text())

    def test_exact_offsets(self):
        b=merge(bytes(self.f),self.font)
        self.assertEqual(b[:len(self.f)],self.f)
        self.assertEqual(b[0x340000:],self.font)
        self.assertEqual(b[len(self.f):0x340000],b'\xff'*(0x340000-len(self.f)))

    def test_wrong_chip(self):
        struct.pack_into('<H',self.f,12,0)
        with self.assertRaises(ValueError):merge(bytes(self.f),self.font)

    def test_wrong_app_chip(self):
        struct.pack_into('<H',self.f,0x1000c,0)
        with self.assertRaises(ValueError):merge(bytes(self.f),self.font)

    def test_stock_rejected(self):
        with self.assertRaises(ValueError):merge(bytes(self.f).replace(b'SIDELINK',b'NOTTHEME'),self.font)

    def test_wrong_partitions(self):
        struct.pack_into('<I',self.f,0x8000+32+4,0x350000)
        with self.assertRaises(ValueError):merge(bytes(self.f),self.font)

    def test_overlap_rejected(self):
        self.f.extend(bytes(0x340001-len(self.f)))
        with self.assertRaises(ValueError):merge(bytes(self.f),self.font)

    def test_invalid_font(self):
        with self.assertRaises(ValueError):merge(bytes(self.f),b'wrong')

    def test_truncated_rejected(self):
        with self.assertRaises(ValueError):merge(b'bad',self.font)


if __name__=='__main__':unittest.main(verbosity=2)

