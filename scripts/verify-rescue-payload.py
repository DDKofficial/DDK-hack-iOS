from hashlib import sha256
from pathlib import Path
from struct import unpack_from
import argparse
import zlib

parser = argparse.ArgumentParser()
parser.add_argument('image', type=Path)
parser.add_argument('manifest', type=Path)
parser.add_argument('--resident-disk', default='userdata:0x3781d00000:0x9d568000')
args = parser.parse_args()
image = args.image
manifest = dict(line.split('=', 1) for line in args.manifest.read_text().splitlines())

def check_hash(field, data):
    actual = sha256(data).hexdigest()
    if actual != manifest[field]:
        raise ValueError(f'{field} mismatch: {actual}')
    print(f'{field} verified')

raw = image.read_bytes()
check_hash('image_sha256', raw)
if raw[:8] != b'ANDROID!' or unpack_from('<I', raw, 40)[0] != 1:
    raise ValueError('expected Android boot image v1')
size, page = unpack_from('<I24xI', raw, 8)
if page == 0 or page + size > len(raw):
    raise ValueError('invalid Android kernel segment')
blob = zlib.decompress(raw[page:page + size], wbits=31)
checksum = manifest['payload_sha256']
payload = None
at = blob.find(b'XNUP')
while at >= 0:
    if at + 8 <= len(blob):
        size = unpack_from('<I', blob, at + 4)[0]
        candidate = blob[at:at + 8 + size]
        if at + 8 + size == len(blob) and sha256(candidate).hexdigest() == checksum:
            payload = candidate
            break
    at = blob.find(b'XNUP', at + 4)
if payload is None:
    raise ValueError('could not verify the embedded XNUP payload')
print('payload_sha256 verified')
entries = {}
at = 8
while at + 24 <= len(payload):
    name, size, reserved = unpack_from('<16sII', payload, at)
    name = name.rstrip(b'\0')
    at += 24
    if not name:
        if size or reserved or at != len(payload):
            raise ValueError('bad payload terminator')
        break
    padded_size = (size + 15) & ~15
    if name in entries or reserved or at + padded_size > len(payload):
        raise ValueError(f'invalid payload entry {name!r}')
    entries[name] = payload[at:at + size]
    at += padded_size
else:
    raise ValueError('missing payload terminator')
if 'loader_sha256' in manifest:
    check_hash('loader_sha256', entries[b'loader.efi'])
check_hash('kernel_sha256', entries[b'kernel'])
check_hash('ramdisk_sha256', entries[b'ramdisk'])
if entries[b'cmdline'] != manifest['cmdline'].encode() + b'\0':
    raise ValueError('embedded boot arguments differ from the manifest')
if entries[b'residentdisk'] != args.resident_disk.encode() + b'\0':
    raise ValueError('unexpected test-system path on device')
print('embedded command line and test-system extent verified')
