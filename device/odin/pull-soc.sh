#!/bin/bash
# Pull the MIX 4's own device tree over adb and turn it into the SoC boot-arguments HakiOS needs on
# this device (tools/soc-args.py). The tree is the phone's own: it is the only place these
# addresses come from, so this is the first thing to run on a new phone (M0 of the port).
#
# Needs the phone in Android with adb. /sys/firmware/fdt is readable by everybody on most ROMs;
# where only root can read it (seen on an SM7325 unit running a KernelSU build) the tree is copied
# under su to a staging file the shell can read, pulled from there, and the staging file is removed.
#
# On Windows run it from Git Bash, with adb on PATH:
#   export PATH="D:/deep seekharness/work1/tools/platform-tools:$PATH"
#   devices/odin/pull-soc.sh
# ADB=/path/to/adb also works.
set -e -o pipefail
here=$(cd "$(dirname "$0")" && pwd)             # before the cd: $0 may be a relative path
cd "$here/../.."
ADB=${ADB:-adb}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
if ! "$ADB" pull /sys/firmware/fdt "$tmp/fdt" >/dev/null 2>&1; then
	stage=/data/local/tmp/hakios-fdt
	"$ADB" shell "su -c 'cat /sys/firmware/fdt > $stage && chmod 644 $stage'" >/dev/null 2>&1 || true
	got=0; "$ADB" pull "$stage" "$tmp/fdt" >/dev/null 2>&1 || got=1
	"$ADB" shell "su -c 'rm -f $stage'" >/dev/null 2>&1 || true
	[ "$got" -eq 0 ] || { echo "pull-soc.sh: cannot read /sys/firmware/fdt over adb, with or without su"; exit 1; }
fi
# Also keep the tree: it is the source of every board fact of the port, and it is not in git
# (it is Xiaomi's). devices/odin-facts/ is where tools/collect-facts.sh writes, too.
mkdir -p "$here/../odin-facts"
cp "$tmp/fdt" "$here/../odin-facts/odin-fdt.dtb"
# made aside and copied over, so that a failure leaves the soc.args that was there
python3 tools/soc-args.py "$tmp/fdt" > "$tmp/soc.args"
if ! grep -qE '^[[:space:]]*soc_' "$tmp/soc.args"; then
	echo "pull-soc.sh: tools/soc-args.py found no soc_* argument in the tree; the entries need adding by hand"
	echo "pull-soc.sh: the tree is in devices/odin-facts/odin-fdt.dtb; see devices/odin/soc.args"
fi
cp "$tmp/soc.args" "$here/soc.args"
cat "$here/soc.args"
echo "pull-soc.sh: wrote $here/soc.args (and devices/odin-facts/odin-fdt.dtb)"
