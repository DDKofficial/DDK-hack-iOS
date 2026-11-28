#!/bin/bash
set -eu
mu=/root/hakios/hakios/Mu-Silicium
find "$mu/Platforms/Xiaomi" -maxdepth 3 -iname '*odin*'
grep -RlnE 'PAYLOAD_BASE|[Xx][Nn][Uu][Ll]oader' "$mu/Platforms/Xiaomi" "$mu/Silicon/Qualcomm/LahainaPkg" "$mu/Silicon/Silicium/SiliciumPkg/Library" --include='*.c' --include='*.inc' | head -25 || true
python3 - <<'PY'
from pathlib import Path
import lzma
import uuid
fd = Path('/root/hakios/fd-stab5-128mb.fd').read_bytes()
# UEFI LZMA guided sections begin with a registered encapsulation GUID.
guid = uuid.UUID('ee4e5898-3914-4259-9d6e-dc7bd79403cf').bytes_le
plain = [fd]
pos = fd.find(guid)
while pos >= 0:
    start = pos - 4
    length = int.from_bytes(fd[start:start+3], 'little')
    data = start + int.from_bytes(fd[pos+16:pos+18], 'little')
    if start >= 0 and data >= pos+20 and start+length <= len(fd):
        try:
            decoded = lzma.decompress(fd[data:start+length], format=lzma.FORMAT_ALONE)
        except lzma.LZMAError:
            pass
        else:
            plain.append(decoded)
    pos = fd.find(guid, pos+1)
print('Firmware regions', [len(part) for part in plain])
for name, value in {
    'XhciPciEmulation': 'beb12bee-f6e1-11e1-9fb8-6c626de4aeb1',
    'XhciDxe': 'b7f50e91-a759-412c-ade4-dcd03e7f7c28',
    'UsbConfigDxe': 'cd823a4d-7dec-4531-ae5d-4134fa4127b8',
    'UsbBusDxe': '240612b7-a063-11d4-9a3a-0090273fc14d',
    'UsbMassStorageDxe': '9fb4b4a7-42c0-4bcd-8540-9bcc6711f83e',
}.items():
    token = uuid.UUID(value).bytes_le
    hits = []
    for i, part in enumerate(plain):
        pos = part.find(token)
        while pos >= 0:
            if pos % 8 == 0 and pos + 24 <= len(part):
                kind = part[pos + 18]
                size = int.from_bytes(part[pos + 20:pos + 23], 'little')
                if kind in (6, 7, 8) and 24 < size <= len(part) - pos:
                    hits.append((i, hex(pos), kind, size))
            pos = part.find(token, pos + 16)
    print(name, hits)
PY
