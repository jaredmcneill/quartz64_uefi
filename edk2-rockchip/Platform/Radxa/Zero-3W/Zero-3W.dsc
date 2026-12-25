# @file
#
#  Copyright (c) 2011 - 2020, ARM Limited. All rights reserved.
#  Copyright (c) 2014, Linaro Limited. All rights reserved.
#  Copyright (c) 2015 - 2021, Intel Corporation. All rights reserved.
#  Copyright (c) 2017 - 2021, Andrei Warkentin <andrey.warkentin@gmail.com>
#  Copyright (C) 2021, Jared McNeill <jmcneill@invisible.ca>
#  Copyright (c) 2023, Dang Huynh <danct12@disroot.org>
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
#
##

[Defines]
  PLATFORM_NAME                  = Zero-3W
  PLATFORM_GUID                  = 2EDE49F2-1EFA-4149-AE6E-EA4D1BA2A23F
  PLATFORM_VERSION               = 1.0
  DSC_SPECIFICATION              = 0x0001001A
  OUTPUT_DIRECTORY               = Build/$(PLATFORM_NAME)
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = DEBUG|RELEASE|NOOPT
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = Platform/Rockchip/Rk356x/Rk356x.fdf
  BOARD_DXE_FV_COMPONENTS        = Platform/Radxa/Zero-3W/Zero-3W.fdf.inc

  #
  # Defines for default states.  These can be changed on the command line.
  # -D FLAG=VALUE
  #
  DEFINE DEBUG_PRINT_ERROR_LEVEL = 0x8000004F

  #
  # This board has no PCIe controller wired up.
  #
  DEFINE RK356X_NO_PCIE          = TRUE

!include MdePkg/MdeLibs.dsc.inc
!include ../../Rockchip/Rk356x/Rk356x.dsc.inc

[Components.common]
  Platform/Radxa/Zero-3W/Drivers/BoardInitDxe/BoardInitDxe.inf
  MdeModulePkg/Logo/LogoDxe.inf

[PcdsFixedAtBuild.common]
  #
  # Platform identification
  #
  gRk356xTokenSpaceGuid.PcdPlatformName|"Radxa Zero-3W"
  gRk356xTokenSpaceGuid.PcdCpuName|"Rockchip RK3566 (Cortex-A55)"
  gRk356xTokenSpaceGuid.PcdPlatformVendorName|"Radxa"
  gRk356xTokenSpaceGuid.PcdFamilyName|"Zero3"
  gRk356xTokenSpaceGuid.PcdProductUrl|"https://radxa.com/products/zeros/zero3w/"
  gRk356xTokenSpaceGuid.PcdMemoryVendorName|"Unknown"

  #
  # USB support
  #
  # USB-C OTG (USB 2.0): usb_host0_xhci on usb2phy0_otg
  # USB-C host (USB 3.0): usb_host1_xhci on usb2phy0_host + combphy1
  # The EHCI/OHCI controllers sit on usb2phy1, which is not wired up.
  #
  gRk356xTokenSpaceGuid.PcdOhc0Status|0x0
  gRk356xTokenSpaceGuid.PcdOhc1Status|0x0
  gRk356xTokenSpaceGuid.PcdEhc0Status|0x0
  gRk356xTokenSpaceGuid.PcdEhc1Status|0x0
  gRk356xTokenSpaceGuid.PcdXhc0Status|0xF
  gRk356xTokenSpaceGuid.PcdXhc1Status|0xF

  #
  # No SATA and no PCIe on this board. Combphy1 is used by the USB 3.0
  # host port and combphy2 is not connected.
  #
  gRk356xTokenSpaceGuid.PcdSata1Status|0x0

  #
  # PCI address windows, kept at the common RK3566 values. The PCIe host
  # bridge driver itself is left out (RK356X_NO_PCIE), so no PCIe reset or
  # power GPIOs are configured.
  #
  gEfiMdePkgTokenSpaceGuid.PcdPciExpressBaseAddress|0x0000000300000000
  gArmTokenSpaceGuid.PcdPciBusMin|0
  gArmTokenSpaceGuid.PcdPciBusMax|1
  gArmTokenSpaceGuid.PcdPciMmio32Base|0xF4000000
  gArmTokenSpaceGuid.PcdPciMmio32Size|0x02000000
  gArmTokenSpaceGuid.PcdPciMmio64Base|0x0000000310000000
  gArmTokenSpaceGuid.PcdPciMmio64Size|0x000000002FFF0000
  gArmTokenSpaceGuid.PcdPciIoBase|0x0000
  gArmTokenSpaceGuid.PcdPciIoSize|0x10000
  gEmbeddedTokenSpaceGuid.PcdPrePiCpuIoSize|34
  gEfiMdePkgTokenSpaceGuid.PcdPciIoTranslation|0x000000033FFF0000

  #
  # The microSD slot is powered from the always-on vcc3v3_sys rail; the
  # SDMMC0_PWREN pin is not used.
  #
  gRk356xTokenSpaceGuid.PcdMshcDxePwrEnUsed|FALSE

  #
  # Rockchip RK8600 CPU regulator (FAN53555 compatible) on I2C0.
  # VSEL0 is the normal-mode register (fcs,suspend-voltage-selector = <1>).
  #
  gRk356xTokenSpaceGuid.PcdCpuVoltageI2cAddr|0x40
  gRk356xTokenSpaceGuid.PcdCpuVoltageVselReg|0x0
  gRk356xTokenSpaceGuid.PcdCpuVoltageUVolBase|712500
  gRk356xTokenSpaceGuid.PcdCpuVoltageUVolStep|12500
  # Mainline rk3566t.dtsi runs 1416 MHz at 1.025 V. The shared OPP table
  # (0.900 V at 1416 MHz) is suspected of causing memory corruption here.
  gRk356xTokenSpaceGuid.PcdCpuVoltageUVolMin|1025000

  #
  # The ZERO 3 boards use the RK3566T, which is limited to 1416 MHz.
  #
  gRk356xTokenSpaceGuid.PcdCpuMaxClockMhz|1416

[PcdsDynamicHii.common.DEFAULT]
  #
  # ConfigDxe
  #
  gRk356xTokenSpaceGuid.PcdSystemTableMode|L"SystemTableMode"|gConfigDxeFormSetGuid|0x0|0
  gRk356xTokenSpaceGuid.PcdCpuClock|L"CpuClock"|gConfigDxeFormSetGuid|0x0|2
  gRk356xTokenSpaceGuid.PcdCustomCpuClock|L"CustomCpuClock"|gConfigDxeFormSetGuid|0x0|816
  gRk356xTokenSpaceGuid.PcdMultiPhy1Mode|L"MultiPhy1Mode"|gConfigDxeFormSetGuid|0x0|0