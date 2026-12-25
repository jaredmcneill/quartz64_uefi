# @file
#
#  Hinlink OPC-H68K / Seeed LinkStar H68K
#
#  Copyright (c) 2011 - 2020, ARM Limited. All rights reserved.
#  Copyright (c) 2014, Linaro Limited. All rights reserved.
#  Copyright (c) 2015 - 2021, Intel Corporation. All rights reserved.
#  Copyright (c) 2017 - 2021, Andrei Warkentin <andrey.warkentin@gmail.com>
#  Copyright (C) 2021 - 2022, Jared McNeill <jmcneill@invisible.ca>
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
#
##

[Defines]
  PLATFORM_NAME                  = H68K
  PLATFORM_GUID                  = 427EDE46-2CF3-4E2A-9589-206099784769
  PLATFORM_VERSION               = 1.0
  DSC_SPECIFICATION              = 0x0001001A
  OUTPUT_DIRECTORY               = Build/$(PLATFORM_NAME)
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = DEBUG|RELEASE|NOOPT
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = Platform/Rockchip/Rk356x/Rk356x.fdf
  BOARD_DXE_FV_COMPONENTS        = Platform/Hinlink/H68K/H68K.fdf.inc

  #
  # No RTC define: the H68K has no discrete RTC chip (the RK809 RTC is not
  # supported by this firmware), so the virtual RTC is used.
  #

  #
  # Defines for default states.  These can be changed on the command line.
  # -D FLAG=VALUE
  #
  DEFINE DEBUG_PRINT_ERROR_LEVEL = 0x8000004F

!include MdePkg/MdeLibs.dsc.inc
!include ../../Rockchip/Rk356x/Rk356x.dsc.inc

[BuildOptions]
  #
  # GMAC_RGMII_ID: the RGMII clock delays are added by the PHYs, not by the
  # MAC, so ACPI must describe the GMACs as "rgmii-id" (see Gmac.asl).
  # SYSTEM_TABLE_MODE_DEFAULT=1: setup form default is ACPI + Devicetree
  # (see PcdSystemTableMode below and ConfigDxeHii.vfr).
  #
  GCC:*_*_*_CC_FLAGS          = -DRK356X -DH68K
  GCC:*_*_*_PP_FLAGS          = -DRK356X -DH68K
  GCC:*_*_*_ASLPP_FLAGS       = -DRK356X -DH68K -DGMAC_RGMII_ID
  GCC:*_*_*_ASLCC_FLAGS       = -DRK356X -DH68K -DGMAC_RGMII_ID
  GCC:*_*_*_VFRPP_FLAGS       = -DRK356X -DH68K -DSYSTEM_TABLE_MODE_DEFAULT=1

[Components.common]
  Platform/Hinlink/H68K/Drivers/BoardInitDxe/BoardInitDxe.inf
  MdeModulePkg/Logo/LogoDxe.inf

[PcdsFixedAtBuild.common]
  #
  # Platform identification
  #
  gRk356xTokenSpaceGuid.PcdPlatformName|"LinkStar H68K"
  gRk356xTokenSpaceGuid.PcdCpuName|"Rockchip RK3568 (Cortex-A55)"
  gRk356xTokenSpaceGuid.PcdPlatformVendorName|"Hinlink"
  gRk356xTokenSpaceGuid.PcdFamilyName|"H68K"
  gRk356xTokenSpaceGuid.PcdProductUrl|"https://www.seeedstudio.com/LinkStar-H68K-1432-p-5501.html"
  gRk356xTokenSpaceGuid.PcdMemoryVendorName|"Rayson"

  #
  # Devicetree blobs bigger than 64 KiB are common (the H68K one is
  # ~90 KiB). Reserve enough room so the tail of the blob that the
  # loader placed at PcdFdtBaseAddress cannot be handed out as free
  # memory before FdtDxe has copied it.
  #
  gRk356xTokenSpaceGuid.PcdFdtSize|0x40000

  #
  # Program local-mac-address for every /aliases/ethernetN node in the
  # devicetree (GMACs and both RTL8125B NICs), derived from the SoC OTP.
  # The RTL8125B chips on this board have no MAC address programmed.
  #
  gRk356xTokenSpaceGuid.PcdFdtFixupEthernetMac|TRUE

  #
  # USB support
  #
  # USB 3.0 host port: XHCI1 (MULTI-PHY1) + USB2 PHY0 host port.
  # Two USB 2.0 ports: EHCI/OHCI 0 and 1 (USB2 PHY1).
  # XHCI0 (USB 3.0 OTG) is not wired up; MULTI-PHY0 is used for SATA0.
  #
  gRk356xTokenSpaceGuid.PcdOhc0Status|0xF
  gRk356xTokenSpaceGuid.PcdOhc1Status|0xF
  gRk356xTokenSpaceGuid.PcdEhc0Status|0xF
  gRk356xTokenSpaceGuid.PcdEhc1Status|0xF
  gRk356xTokenSpaceGuid.PcdXhc0Status|0x0
  gRk356xTokenSpaceGuid.PcdXhc1Status|0xF

  #
  # Ethernet support (GMAC0 and GMAC1, each with an RTL8211F or a YT8531 PHY)
  #
  gRk356xTokenSpaceGuid.PcdMac0Status|0xF
  gRk356xTokenSpaceGuid.PcdMac1Status|0xF

  #
  # SATA0 on MULTI-PHY0 (exposed on the Type-C connector via an adapter)
  #
  gRk356xTokenSpaceGuid.PcdSata0Status|0xF

  #
  # PCI support
  #
  # The H68K uses all three PCIe controllers:
  #   PCIe2x1 - M.2 WiFi slot      (PERST# GPIO2_D6)
  #   PCIe3x1 - RTL8125B "LAN B"   (PERST# GPIO3_A4, PCIe3 PHY lane 1)
  #   PCIe3x2 - RTL8125B "LAN A"   (PERST# GPIO2_D0, PCIe3 PHY lane 0)
  # all powered by vcc3v3_pi6c_05 (GPIO0_C4), which also feeds the PCIe
  # reference clock generator.
  #
  # This firmware only drives a single PCIe controller, so only PCIe3x2
  # (LAN A) is available to UEFI and ACPI OSes. Devicetree OSes bring up
  # all three controllers themselves.
  #
  gRk356xTokenSpaceGuid.PcdPcieApbBase|0xFE280000
  gRk356xTokenSpaceGuid.PcdPcieDbiBase|0x00000003C0800000

  gEfiMdePkgTokenSpaceGuid.PcdPciExpressBaseAddress|0x0000000380000000
  gArmTokenSpaceGuid.PcdPciBusMin|0
  gArmTokenSpaceGuid.PcdPciBusMax|1
  gArmTokenSpaceGuid.PcdPciMmio32Base|0xF0000000
  gArmTokenSpaceGuid.PcdPciMmio32Size|0x02000000
  gArmTokenSpaceGuid.PcdPciMmio64Base|0x0000000390000000
  gArmTokenSpaceGuid.PcdPciMmio64Size|0x000000002FFF0000
  gArmTokenSpaceGuid.PcdPciIoBase|0x0000
  gArmTokenSpaceGuid.PcdPciIoSize|0x10000
  gEmbeddedTokenSpaceGuid.PcdPrePiCpuIoSize|34

  gEfiMdePkgTokenSpaceGuid.PcdPciIoTranslation|0x00000003BFFF0000
  gRk356xTokenSpaceGuid.PcdPcieResetGpioBank|2
  gRk356xTokenSpaceGuid.PcdPcieResetGpioPin|24    # GPIO2_D0
  gRk356xTokenSpaceGuid.PcdPciePowerGpioBank|0
  gRk356xTokenSpaceGuid.PcdPciePowerGpioPin|20    # GPIO0_C4
  gRk356xTokenSpaceGuid.PcdPcieLinkSpeed|0x3
  gRk356xTokenSpaceGuid.PcdPcieNumLanes|0x1
  #
  # PCIe3 PHY lane bifurcation, written as-is to PCIE30PHY_GRF_CON5/CON6:
  # lane 0 -> PCIe3x2 (0), lane 1 -> PCIe3x1 (1). These are the same values
  # Linux and OpenBSD program for 'data-lanes = <1 2>'.
  #
  gRk356xTokenSpaceGuid.PcdPcie30PhyLane0LinkNum|0
  gRk356xTokenSpaceGuid.PcdPcie30PhyLane1LinkNum|1

  #
  # Limit eMMC to 52 MHz (same as the ROC-RK3568-PC)
  #
  gRk356xTokenSpaceGuid.PcdEmmcForceHighSpeed|TRUE

[PcdsDynamicHii.common.DEFAULT]
  #
  # ConfigDxe
  #
  # Default to ACPI + Devicetree: devicetree OSes (OpenBSD, Linux) pick
  # the devicetree, which describes all four Ethernet ports, WiFi and HDMI.
  # Keep in sync with SYSTEM_TABLE_MODE_DEFAULT in [BuildOptions], which sets
  # the matching "load defaults" value in the setup form.
  #
  gRk356xTokenSpaceGuid.PcdSystemTableMode|L"SystemTableMode"|gConfigDxeFormSetGuid|0x0|1
  gRk356xTokenSpaceGuid.PcdCpuClock|L"CpuClock"|gConfigDxeFormSetGuid|0x0|2
  gRk356xTokenSpaceGuid.PcdCustomCpuClock|L"CustomCpuClock"|gConfigDxeFormSetGuid|0x0|816
