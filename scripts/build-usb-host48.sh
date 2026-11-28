#!/bin/bash
set -euo pipefail
work='/mnt/d/deep seekharness/work1'
mu=/root/hakios/hakios/Mu-Silicium
fd=/root/hakios/fd-stab5-128mb.fd
probe=$(mktemp -d /root/hakios/out/odin/usb-host48.XXXXXX)
cp -r "$work/hakios/hakios-xnu-kernel/xnuloader/." "$probe/"
cp /root/hakios/src/odin-xnuloader/identity.h "$probe/identity.h"
cd "$probe"
python3 - <<'PY'
from pathlib import Path

p = Path('loader.c')
s = p.read_text()


def replace(before, after):
    global s
    assert s.count(before) == 1, before
    s = s.replace(before, after)


replace('open_usb_system_file(void)', 'open_usb_system_file(int report)')
replace('\t\tif (EFI_ERROR(root->open(root, &file, filename, EFI_FILE_MODE_READ, 0))) {\n\t\t\tfile = NULL;\n\t\t}', r'''		efi_status status = root->open(root, &file, filename, EFI_FILE_MODE_READ, 0);
		if (report) {
			print("usb-host48: USB FAT volume %d open status=%x\n", i, status);
		}
		if (EFI_ERROR(status)) {
			file = NULL;
		}''')
replace('file = open_usb_system_file();', 'file = open_usb_system_file(0);')
replace('\tIMAGE = image;\n', '\tIMAGE = image;\n\tprint("usb-host48: loader entry\\n");\n')
replace('efi_status EFIAPI\nefi_main', r'''static uint64_t
probe_handle_count(const efi_guid *guid, int usb_only)
{
	static const efi_guid dp_guid = EFI_DEVICE_PATH_GUID;
	efi_handle *handles;
	uint64_t count, total = 0;

	if (EFI_ERROR(BS->locate_handle_buffer(ByProtocol, guid, NULL, &count, &handles))) {
		return 0;
	}
	if (!usb_only) {
		BS->free_pool(handles);
		return count;
	}
	for (uint64_t i = 0; i < count; i++) {
		const efi_device_path *path;
		if (EFI_ERROR(BS->handle_protocol(handles[i], &dp_guid, (void **)&path)) || path == NULL) {
			continue;
		}
		for (unsigned n = 0; n < 64 && path->type != 0x7f; n++) {
			unsigned len = path->length[0] | (unsigned)path->length[1] << 8;
			if (len < sizeof(*path)) {
				break;
			}
			if (path->type == 3 && path->subtype == 5 && len == 6) {
				total++;
				break;
			}
			path = (const void *)((const uint8_t *)path + len);
		}
	}
	BS->free_pool(handles);
	return total;
}

static void
probe_usb_apfs(void)
{
	static const efi_guid hc_guid = { 0x3e745226, 0x9818, 0x45b6,
	    { 0xa2, 0xac, 0xd7, 0xcd, 0x0e, 0x8b, 0xa2, 0xbc } };
	static const efi_guid usb_guid = { 0x2b2f68d6, 0x0cd2, 0x44cf,
	    { 0x8e, 0x8b, 0xbb, 0xa2, 0x0b, 0x1b, 0x5b, 0x75 } };
	static const efi_guid blk_guid = EFI_BLOCK_IO_GUID, fs_guid = EFI_SIMPLE_FILE_SYSTEM_GUID;
	static const efi_guid info_guid = EFI_FILE_INFO_GUID;
	uint8_t info[512] __attribute__((aligned(8)));
	static uint8_t head[4096] __attribute__((aligned(4096)));
	uint64_t info_size = sizeof(info), bytes = sizeof(head), size = 0;
	efi_file *file = NULL;
	int passed = 0;

	print("usb-host48: waiting 120 s for USB disk\n");
	flush_log();
	for (unsigned elapsed = 0; elapsed <= 120; elapsed++) {
		int report = elapsed % 10 == 0;
		if (report) {
			print("usb-host48: t=%d HC=%d USB=%d disk=%d FAT=%d\n", (uint64_t)elapsed,
			    probe_handle_count(&hc_guid, 0), probe_handle_count(&usb_guid, 0),
			    probe_handle_count(&blk_guid, 1), probe_handle_count(&fs_guid, 1));
		}
		file = open_usb_system_file(report);
		if (file != NULL || elapsed == 120) {
			break;
		}
		if (wdt_armed) {
			wdt_pet();
		}
		BS->stall(1000000);
	}
	if (file != NULL) {
		print("usb-host48: opened system-gl.apfs\n");
		flush_log();
		efi_status status = file->get_info(file, &info_guid, &info_size, info);
		if (!EFI_ERROR(status) && info_size >= EFI_FILE_INFO_FILE_SIZE_OFFSET + sizeof(size)) {
			size = *(const uint64_t *)(info + EFI_FILE_INFO_FILE_SIZE_OFFSET);
		}
		print("usb-host48: file info=%x size=%x\n", status, size);
		status = file->read(file, &bytes, head);
		int nxsb = !EFI_ERROR(status) && bytes >= 36 && memcmp(head + 32, "NXSB", 4) == 0;
		print("usb-host48: read=%x bytes=%d NXSB=%d\n", status, bytes, (uint64_t)nxsb);
		passed = nxsb && bytes == sizeof(head) && size == 0x9d568000ULL;
		file->close(file);
	}
	print("usb-host48: result %s; reboot in 8 s\n", passed ? "PASS" : file != NULL ? "BAD FILE" : "NO FILE");
	flush_log();
	BS->stall(8000000);
	reboot();
}

efi_status EFIAPI
efi_main''')
start = s.index('\tint have_payload = parse_payload(&pi, 0);', s.index('\nefi_main('))
s = s[:start] + '\tprobe_usb_apfs();\n\treturn 0;\n}\n'
replace('\tstruct payload_info pi;\n\n\tST = st;', '\n\tST = st;')
p.write_text(s)
PY
bash build.sh
python3 mkpayload.py -o payload.bin "loader.efi=$probe/loader.efi" --no-version
mkdir shim
cp "$mu/BootShim/Makefile" "$mu/BootShim/BootShim.S" shim/
make -C shim REQUIRES_KERNEL_HEADER=1 FD_BASE=0x9FD00000 FD_SIZE=0x200000 \
    CFLAGS='--target=aarch64-linux-gnu -DPAYLOAD_BASE=0xF0000000'
image="$work/odin-build/xnu-odin-usb-host48.img"
python3 - "$fd" "$mu" "$image" <<'PY'
import gzip
import hashlib
from pathlib import Path
import struct
import subprocess
import sys
import zlib

fd_path, mu, dest = map(Path, sys.argv[1:])
fd = fd_path.read_bytes()
assert len(fd) == 0x200000
payload = Path('payload.bin').read_bytes()
loader = Path('loader.efi').read_bytes()
assert b'usb-host48: loader entry' in loader and b'usb-host48: waiting 120 s for USB disk' in loader
assert struct.unpack_from('<4sI', payload) == (b'XNUP', len(payload) - 8)
assert struct.unpack_from('<16sII', payload, 8) == (b'loader.efi'.ljust(16, bytes(1)), len(loader), 0)
assert payload[32:32 + len(loader)] == loader
assert payload[32 + ((len(loader) + 15) & ~15):] == bytes(24)
shim = Path('shim/BootShim.bin').read_bytes()
dtb = (mu / 'Resources/DTBs/odin.dtb').read_bytes()
blob = shim + fd + payload
ramdisk = b'ODIN' + struct.pack('<I', 0)
Path('ramdisk').write_bytes(ramdisk)
Path('kernel').write_bytes(gzip.compress(blob, 6, mtime=0) + dtb)
subprocess.check_call([sys.executable, str(mu / 'Resources/Scripts/mkbootimg.py'),
                       '--kernel', 'kernel', '--ramdisk', 'ramdisk', '--header_version', '1', '-o', 'host48.img'])
image = Path('host48.img').read_bytes()
assert image[:8] == b'ANDROID!' and struct.unpack_from('<I', image, 40)[0] == 1
klen, rlen, page = struct.unpack_from('<I4xI16xI', image, 8)
assert image[page:page + klen] == Path('kernel').read_bytes()
assert zlib.decompress(image[page:page + klen], wbits=31) == blob
assert image[page:page + klen].endswith(dtb)
assert rlen == len(ramdisk)
ramdisk_offset = page + (klen + page - 1) // page * page
assert image[ramdisk_offset:ramdisk_offset + rlen] == ramdisk
with dest.open('xb') as out:
    out.write(image)
assert dest.read_bytes() == image
print('HOST48 VERIFIED', len(image), hashlib.sha256(image).hexdigest(), dest)
PY
