#!/bin/sh
#
# Rebuild dtb/rk3568-hinlink-h68k.dtb from a Linux source tree.
#
# Usage: scripts/build-h68k-dtb.sh /path/to/linux
#
# dtb/rk3568-hinlink-h68k.dtb was built from Linux v7.3.
#
set -e

LINUX=${1:?usage: $0 /path/to/linux}
TOP=$(cd "$(dirname "$0")/.." && pwd)
DTS_DIR=$LINUX/arch/arm64/boot/dts/rockchip
SRC=$TOP/dtb/src/rk3568-hinlink-h68k-uefi.dts
OUT=$TOP/dtb/rk3568-hinlink-h68k.dtb
TMP=$(mktemp)
trap 'rm -f "$TMP"' EXIT

test -r "$DTS_DIR/rk3568-hinlink-h68k.dts" || {
	echo "$DTS_DIR/rk3568-hinlink-h68k.dts not found" >&2
	exit 1
}

cpp -nostdinc -undef -D__DTS__ -x assembler-with-cpp \
    -I "$DTS_DIR" -I "$LINUX/include" -I "$LINUX/scripts/dtc/include-prefixes" \
    -o "$TMP" "$SRC"
dtc -I dts -O dtb -b 0 -Wno-unit_address_vs_reg -Wno-pci_device_reg \
    -o "$OUT" "$TMP"

echo "Wrote $OUT ($(wc -c < "$OUT") bytes)"
