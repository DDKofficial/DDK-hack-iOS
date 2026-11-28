#!/bin/bash
# Pull the MIX 4's own firmware out of its Android into the fw-*/ directories at the top of the
# repository (never committed: it is the vendor's). The phone is on adb, in Android.
#
# The file names are the phone's, not ours: nothing here is a guess. First the two firmware
# directories are listed into devices/odin-facts/firmware-listing.txt, then the families HakiOS
# loads are pulled by pattern. Run it once early (it is cheap) and once more after a reboot: what
# the phone ships is what the port has to drive.
#
#   Git Bash:  export PATH="D:/deep seekharness/work1/tools/platform-tools:$PATH"
#              devices/odin/pull-firmware.sh
set -e
cd "$(dirname "$0")/../.."
ADB=${ADB:-adb}
FACTS=devices/odin-facts
mkdir -p "$FACTS"
"$ADB" get-state >/dev/null

# The listing first: it is the map of what this phone has (and what the pullers below must match).
"$ADB" shell 'ls -l /vendor/firmware /vendor/firmware_mnt/image /vendor/etc 2>/dev/null' \
	| tr -d '\r' > "$FACTS/firmware-listing.txt" || true
echo "pull-firmware.sh: $FACTS/firmware-listing.txt ($(wc -l < "$FACTS/firmware-listing.txt" | tr -d ' ') lines)"

names() { # DIR REGEX: the names in that directory on the phone that match
	"$ADB" shell "ls /vendor/firmware_mnt/image $1 2>/dev/null" | tr -d '\r' | grep -iE "$2" || true
}
pull() { # DIR SOURCE...  (missing files are told, not fatal)
	local dir=$1; shift
	mkdir -p "$dir"
	for f in "$@"; do [ -n "$f" ] && "$ADB" pull "$f" "$dir/" >/dev/null 2>&1 || true; done
	echo "pull-firmware.sh: $dir: $(ls -1 "$dir" 2>/dev/null | wc -l | tr -d ' ') files"
}

# GPU: Adreno 660 -- the driver wants the GPU's own firmware by the names the a6xx table in it uses.
# The SM8350 family files start with a660 (or a6xx on some builds).
pull fw-gpu $(for f in $(names /vendor/firmware '^/.*/(a6[0-9]{2}(_|\.)|a6xx(_|\.))'); do echo /vendor/firmware/$(basename "$f"); done)

# Audio: the ADSP image (sound, microphone, and the battery/charging daemons go through it), and
# whatever the speaker amplifier's calibration file is called here (/vendor/etc/aw88*.bin on many).
pull fw-audio $(for f in $(names /vendor/firmware_mnt/image '^/.*/(adsp\.mdt|adsp\.b[0-9]+)$'); do echo /vendor/firmware_mnt/image/$(basename "$f"); done) \
	$(for f in $(names /vendor/etc 'aw88[0-9]+_acf\.bin'); do echo /vendor/etc/$(basename "$f"); done)

# Wi-Fi: the WCN6855 family. Its image names differ between builds -- take whatever is there.
pull fw-wifi $(for f in $(names /vendor/firmware_mnt/image '^/.*/(wcn[0-9]+.*|wpss\..*|bdwlan.*|wlanmdsp\.mbn|amss\.bin)$'); do echo /vendor/firmware_mnt/image/$(basename "$f"); done)

# Haptics: the vibration motor's waveform table; some phones keep it in /vendor/firmware.
pull fw-haptic $(for f in $(names /vendor/firmware 'aw8[0-9]+_haptic\.bin'); do echo /vendor/firmware/$(basename "$f"); done)

# Touch: the MIX 4's touch controller is a FocalTech one behind the name "st,spi" in the device tree
# (compatible = "st,spi", firmware st_fts_k8.ftb, spec st_fts_k8_thp.ftb -- see odin-sm8350.dtsi).
# The firmware is NOT the one hakios.goodix.c carries (that one is the POCO X5 Pro's); pull this
# phone's and turn it into a header before enabling the driver.
pull fw-touch $(for f in $(names /vendor/firmware '^/.*/(st_fts[^/]*|fts[^/]*|focaltech[^/]*)\.(ftb|bin)$'); do echo /vendor/firmware/$(basename "$f"); done) \
	$(for f in $(names /vendor/etc 'stm_fts[^/]*\.csv'); do echo /vendor/etc/$(basename "$f"); done)

# Modem: its image (modem.mdt + modem.b*NN) grows fast; the TFTP files are the whole image directory.
pull fw-modem $(for f in $(names /vendor/firmware_mnt/image '^/.*/modem\.(mdt|b[0-9]+)$'); do echo /vendor/firmware_mnt/image/$(basename "$f"); done)
mkdir -p fw-modem/image && "$ADB" pull /vendor/firmware_mnt/image fw-modem/ >/dev/null 2>&1 \
	&& echo "pull-firmware.sh: fw-modem/image: the modem's own files (TFTP)"

# Cameras: the tuned/sensor-module files are named after the vendor's hal, not after the phone, so
# they have to be found in the listing: see devices/odin-facts/firmware-listing.txt and
# /vendor/lib64/camera. Not pulled here -- there is nothing yet that would load them.

echo "pull-firmware.sh: done; Wi-Fi also wants fw-wifi/mac (the radio's address) and fw-wifi/network (the network's name and passphrase)"
