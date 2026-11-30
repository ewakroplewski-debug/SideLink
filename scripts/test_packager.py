"""Exercise the real merger without producing a fake firmware artifact."""
import struct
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

