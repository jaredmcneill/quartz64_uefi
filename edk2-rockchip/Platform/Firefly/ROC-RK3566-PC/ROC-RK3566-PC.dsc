# @file
#
#  Copyright (c) 2011 - 2020, ARM Limited. All rights reserved.
#  Copyright (c) 2014, Linaro Limited. All rights reserved.
#  Copyright (c) 2015 - 2021, Intel Corporation. All rights reserved.
#  Copyright (c) 2017 - 2021, Andrei Warkentin <andrey.warkentin@gmail.com>
#  Copyright (C) 2021, Jared McNeill <jmcneill@invisible.ca>
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
#
##

[Defines]
  PLATFORM_NAME                  = ROC-RK3566-PC
  PLATFORM_GUID                  = 381B9B4F-A5CD-44E0-B781-CD7036A900F9
  PLATFORM_VERSION               = 1.0
  DSC_SPECIFICATION              = 0x0001001A
  OUTPUT_DIRECTORY               = Build/$(PLATFORM_NAME)
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = DEBUG|RELEASE|NOOPT
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = Platform/Rockchip/Rk356x/Rk356x.fdf
  BOARD_DXE_FV_COMPONENTS        = Platform/Firefly/ROC-RK3566-PC/ROC-RK3566-PC.fdf.inc
  RTC                            = HYM8563

  #
  # Defines for default states.  These can be changed on the command line.
  # -D FLAG=VALUE
  #
  DEFINE DEBUG_PRINT_ERROR_LEVEL = 0x8000004F

!include MdePkg/MdeLibs.dsc.inc
!include ../../Rockchip/Rk356x/Rk356x.dsc.inc

[Components.common]
  Platform/Firefly/ROC-RK3566-PC/Drivers/BoardInitDxe/BoardInitDxe.inf
  MdeModulePkg/Logo/LogoDxe.inf

[PcdsFixedAtBuild.common]
  #
  # Platform identification
  #
  gRk356xTokenSpaceGuid.PcdPlatformName|"Firefly ROC-RK3566-PC"
  gRk356xTokenSpaceGuid.PcdCpuName|"Rockchip RK3566 (Cortex-A55)"
  gRk356xTokenSpaceGuid.PcdPlatformVendorName|"Firefly"
  gRk356xTokenSpaceGuid.PcdFamilyName|"ROC-RK3566-PC"
  gRk356xTokenSpaceGuid.PcdProductUrl|"https://en.t-firefly.com/product/industry/rocrk3566pc.html"
  gRk356xTokenSpaceGuid.PcdMemoryVendorName|"Unknown"
  
  #
  # USB support
  #
  gRk356xTokenSpaceGuid.PcdOhc0Status|0xF
  gRk356xTokenSpaceGuid.PcdOhc1Status|0xF
  gRk356xTokenSpaceGuid.PcdEhc0Status|0xF
  gRk356xTokenSpaceGuid.PcdEhc1Status|0xF
  gRk356xTokenSpaceGuid.PcdXhc0Status|0xF
  gRk356xTokenSpaceGuid.PcdXhc1Status|0xF

  #
  # Ethernet support
  #
  gRk356xTokenSpaceGuid.PcdMac1Status|0xF

  #
  # PCI support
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
  gRk356xTokenSpaceGuid.PcdPcieResetGpioBank|1
  gRk356xTokenSpaceGuid.PcdPcieResetGpioPin|10
  gRk356xTokenSpaceGuid.PcdPciePowerGpioBank|0
  gRk356xTokenSpaceGuid.PcdPciePowerGpioPin|20

  #
  # The ROC-RK3566-PC has a WiFi card on the second MSHC
  #
  gRk356xTokenSpaceGuid.PcdMshc1Status|0xF
  gRk356xTokenSpaceGuid.PcdMshc1SdioIrq|TRUE
  gRk356xTokenSpaceGuid.PcdMshc1NonRemovable|TRUE
  gRk356xTokenSpaceGuid.PcdWiFiNvram|"#AP6256_NVRAM_V1.1_08252017\n# Cloned from bcm94345wlpagb_p2xx.txt \nNVRAMRev=$Rev: 498373 $\nsromrev=11\nvendid=0x14e4\ndevid=0x43ab\nmanfid=0x2d0\nprodid=0x06e4\nmacaddr=00:90:4c:c5:12:38\nnocrc=1\nboardtype=0x6e4\nboardrev=0x1304\nxtalfreq=37400\n#boardflags: 5GHz eTR switch by default\n#            2.4GHz eTR switch by default\n#            bit1 for btcoex\nboardflags=0x00480201\nboardflags2=0x40800000\nboardflags3=0x48200100\n#phycal_tempdelta=15\nrxchain=1\ntxchain=1\naa2g=1\naa5g=1\ntssipos5g=1\ntssipos2g=1\nfemctrl=0\nAvVmid_c0=0,157,1,126,1,126,1,126,1,126\npa2ga0=-164,5427,-623\npa2ga1=-165,3699,-515\n#pa5ga0=-146,5304,-612,-140,5341,-613,-166,5326,-633,-154,5272,-621\n#pa5ga0=-134,5385,-609,-132,5359,-605,-154,5360,-621,-140,5288,-604\npa5ga0=-127,5380,-603,-130,5395,-608,-148,5369,-622,-147,5222,-608\npa5ga1=-161,3544,-499,-166,3543,-497,-169,3569,-497,-171,3598,-498\nitrsw=1\npdoffset2g40ma0=10\npdoffset40ma0=0xaaaa\npdoffset80ma0=0xaaaa\nextpagain5g=2\nextpagain2g=2\ntworangetssi2g=0\ntworangetssi5g=0\n# LTECX flags\n# WCI2\nltecxmux=0\nltecxpadnum=0x0504\nltecxfnsel=0x22\nltecxgcigpio=0x32\n\npacalshift5g=0,0,3\n\nmaxp2ga0=70\ncckbw202gpo=0x1000\ncckbw20ul2gpo=0x1000\nofdmlrbw202gpo=0x0033\ndot11agofdmhrbw202gpo=0x2222\nmcsbw202gpo=0x99333322\n\ncckdigfilttype=5\n\n#maxp5ga0=82,82,82,82\n#mcsbw205glpo=0x99555000\n#mcsbw205gmpo=0x99555000\n#mcsbw205ghpo=0x99555000\n#mcsbw405glpo=0x99555000\n#mcsbw405gmpo=0x99555000\n#mcsbw405ghpo=0x99555000\n#mcsbw805glpo=0x99555000\n#mcsbw805gmpo=0x99555000\n#mcsbw805ghpo=0x99555000\n\nmaxp5ga0=73,74,73,73     \nmcsbw205glpo=0x8a875444\nmcsbw205gmpo=0x8a875444\nmcsbw205ghpo=0x8a875444\n\nmcsbw405glpo=0xda844333\nmcsbw405gmpo=0xdb844333\nmcsbw405ghpo=0xda844333\n\nmcsbw805glpo=0xdb555444\nmcsbw805gmpo=0xda555444\nmcsbw805ghpo=0xda555444\n\n\nswctrlmap_2g=0x00040004,0x00020002,0x00040004,0x010a02,0x1ff\nswctrlmap_5g=0x00100010,0x00200020,0x00200020,0x010a02,0x2f4\nswctrlmapext_5g=0x00000000,0x00000000,0x00000000,0x000000,0x3\nswctrlmapext_2g=0x00000000,0x00000000,0x00000000,0x000000,0x3\n\nvcodivmode=1\ndeadman_to=481500000\ned_thresh2g=-54\ned_thresh5g=-54\neu_edthresh2g=-54\neu_edthresh5g=-54\n\n\nmuxenab=0x10\n"

  #
  # RTC support (hym8563 at 0x51 on I2C2)
  #
  gRk356xTokenSpaceGuid.PcdRtcI2cBusBase|0xFE5B0000
  gRk356xTokenSpaceGuid.PcdRtcI2cAddr|0x51

[PcdsDynamicHii.common.DEFAULT]
  #
  # ConfigDxe
  #
  gRk356xTokenSpaceGuid.PcdSystemTableMode|L"SystemTableMode"|gConfigDxeFormSetGuid|0x0|0
  gRk356xTokenSpaceGuid.PcdCpuClock|L"CpuClock"|gConfigDxeFormSetGuid|0x0|2
  gRk356xTokenSpaceGuid.PcdCustomCpuClock|L"CustomCpuClock"|gConfigDxeFormSetGuid|0x0|816