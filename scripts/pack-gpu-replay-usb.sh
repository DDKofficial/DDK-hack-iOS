#!/bin/bash
# Repack one of the existing replay images to load the same APFS from USB.
set -euo pipefail
work='/mnt/d/deep seekharness/work1'
case "${1:-}" in
    rescue45) base=rescue43;;
    rescue46) base=rescue44;;
    *) echo 'Usage: pack-gpu-replay-usb.sh rescue45|rescue46' >&2; exit 2;;
esac
run=$1
kernel=/root/hakios/out/odin/rescue40/hakios-kernel
ramdisk="/root/hakios/out/odin/$base/root.apfs"
payload=/root/hakios/out/odin/kernel-payload.bin
loader=/root/hakios/src/odin-xnuloader/loader.efi
system="$work/odin-build/system-gl.apfs"
manifest="$work/odin-build/xnu-odin-$base.img.manifest.txt"
field() { sed -n "s/^$1=//p" "$manifest"; }
sha() { sha256sum "$1" | cut -d ' ' -f 1; }
[[ $(sha "$kernel") == $(field kernel_sha256) ]]
[[ $(sha "$ramdisk") == $(field ramdisk_sha256) ]]
[[ $(sha "$system") == $(field system_sha256) ]]
[[ $(stat -c %s "$system") == $((0x9d568000)) ]]
# The FNV below is the checksum of this exact APFS in the rescue41 loader log.
disk='usb-file:0xe4b86b9c7a04a5be:0x9d568000'
cmdline=$(field cmdline)
[[ $cmdline == *" odinrun=$base" ]]
cmdline="${cmdline%odinrun=$base}odinrun=$run"
export THEOS=/root/theos
KERNEL_SRC="$kernel" IMG="xnu-odin-$run.img" RAMDISK_SRC="$ramdisk" DISK_SPEC="$disk" \
  CMDLINE_OVERRIDE="$cmdline" bash "$work/wsl/pack-any.sh"
image="$work/odin-build/xnu-odin-$run.img.img"
new_manifest="$work/odin-build/xnu-odin-$run.img.manifest.txt"
{
  echo "tag=$run"
  echo "image_sha256=$(sha "$image")"
  echo "payload_sha256=$(sha "$payload")"
  echo "loader_sha256=$(sha "$loader")"
  echo "kernel_sha256=$(field kernel_sha256)"
  echo "ramdisk_sha256=$(field ramdisk_sha256)"
  echo "system_sha256=$(field system_sha256)"
  echo "cmdline=$cmdline"
  echo "resident_disk=$disk"
  echo "replay_base=$base"
} | tee "$new_manifest"
python3 "$work/wsl/verify-rescue-payload.py" "$image" "$new_manifest" --resident-disk "$disk"
