# Hinlink H68K (Seeed LinkStar H68K)

RK3568 board with two 1 GbE ports (GMAC0/GMAC1 with RTL8211F PHYs, or YT8531
PHYs on some boards such as the H68K-V2), two 2.5 GbE ports (RTL8125B on PCIe),
an M.2 PCIe WiFi slot, one USB 3.0 port, two USB 2.0 ports, microSD and eMMC.

## Building

```
$ make BOARDS=H68K sdcard
```

This produces `H68K_EFI.img`. Write it to a microSD card (or to the eMMC) with
`dd`. The serial console is UART2 at `115200 8n1`.

## System tables

The default is **ACPI + Devicetree**. Devicetree operating systems (OpenBSD,
Linux, NetBSD, FreeBSD) use the devicetree, which describes every device on the
board. The setting is *System Configuration → System Table Selection* in the
setup menu; loading the defaults restores ACPI + Devicetree.

The devicetree is `dtb/rk3568-hinlink-h68k.dtb`, built from the mainline Linux
`rk3568-hinlink-h68k.dts` plus `dtb/src/rk3568-hinlink-h68k-uefi.dts`. To
rebuild it from a Linux source tree:

```
$ scripts/build-h68k-dtb.sh /path/to/linux
```

## Ethernet

| Port | Controller | UEFI | ACPI | Devicetree alias |
| --- | --- | --- | --- | --- |
| 1 GbE (WAN) | GMAC0 | yes | yes | `ethernet0` |
| 1 GbE | GMAC1 | yes | yes | `ethernet1` |
| 2.5 GbE "LAN A" | RTL8125B on PCIe3x2 | PCIe only | yes | `ethernet2` |
| 2.5 GbE "LAN B" | RTL8125B on PCIe3x1 | no | no | `ethernet3` |

The firmware sets up the GMACs the way the board is wired: the RGMII TX clock
comes from the SoC (no external clock input), and the RGMII clock delays are
added by the PHYs (`rgmii-id`), so the MAC delay lines stay disabled.

The firmware only drives one PCIe controller, so in UEFI and in ACPI mode only
PCIe3x2 is available. Devicetree operating systems bring up all three PCIe
controllers themselves.

### MAC addresses

The RTL8125B chips on this board have no MAC address programmed. The firmware
derives four stable, locally administered MAC addresses from the SoC OTP. It
programs the GMAC addresses into the controllers and stores all four as
`local-mac-address` in the devicetree nodes behind `/aliases/ethernet0..3`.

Linux uses these addresses for every port. OpenBSD's dwqe(4) uses them for the
GMACs. OpenBSD's rge(4) only reads the (empty) address storage of the chip, and
OpenBSD resets the NICs when it initializes PCIe, so the firmware cannot pass
an address to it. Set one in `/etc/hostname.rge0` and `/etc/hostname.rge1`,
for example:

```
lladdr 02:xx:xx:xx:xx:xx
dhcp
```

Use a unique, locally administered address (second hex digit 2, 6, A or E).
