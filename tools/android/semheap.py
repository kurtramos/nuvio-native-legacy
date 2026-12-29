#!/usr/bin/env python3
"""semheap.py <AndroidManifest.xml (binary)>: turns android:largeHeap off, in place.

A 32-bit app has 3 GB of addresses. With largeHeap a TCL (heapsize 512 MB) reserves 1 GB of them for Java alone, and
the app died when a 4K trailer or a burst of add-on searches asked for the last ones (29/12/2026: 3,024 MB in use).
Without it Android keeps twice heapgrowthlimit (2 x 192 MB there). Only for the small copy for TVs (tv32.sh).
"""
import struct
import sys

LARGE_HEAP = 0x0101035A


def desligar(b):
    b = bytearray(b)
    tipo, cab, total = struct.unpack_from('<HHI', b, 0)
    if tipo != 0x0003 or total != len(b):
        raise ValueError('not a binary manifest')
    pos, mapa, feitos = cab, [], 0
    while pos < total:
        tipo, cab, tam = struct.unpack_from('<HHI', b, pos)
        if tam < 8 or pos + tam > total:
            raise ValueError('broken chunk')
        if tipo == 0x0180:
            mapa = list(struct.unpack_from('<%dI' % ((tam - cab) // 4), b, pos + cab))
        elif tipo == 0x0102:
            ext = pos + cab
            ini, passo, n = struct.unpack_from('<HHH', b, ext + 8)
            for i in range(n):
                a = ext + ini + i * passo
                nome = struct.unpack_from('<I', b, a + 4)[0]
                if nome < len(mapa) and mapa[nome] == LARGE_HEAP:
                    if b[a + 15] != 0x12:
                        raise ValueError('largeHeap is not a plain true or false')
                    struct.pack_into('<I', b, a + 16, 0)
                    feitos += 1
        pos += tam
    if feitos != 1:
        raise ValueError('largeHeap found %d times' % feitos)
    return bytes(b)


if __name__ == '__main__':
    with open(sys.argv[1], 'rb') as f:
        novo = desligar(f.read())
    with open(sys.argv[1], 'wb') as f:
        f.write(novo)
