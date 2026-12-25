/** @file
 *
 *  Copyright (c) 2021, Jared McNeill <jmcneill@invisible.ca>
 *  Copyright (c) 2017,2021 Andrey Warkentin <andrey.warkentin@gmail.com>
 *  Copyright (c) 2016, Linaro, Ltd. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/
#include <PiDxe.h>

#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/DxeServicesLib.h>
#include <Library/FdtLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/OtpLib.h>
#include <Library/PrintLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <IndustryStandard/Rk356x.h>
#include <Guid/Fdt.h>
#include <ConfigVars.h>

STATIC VOID *mFdtImage;

STATIC
EFI_STATUS
CleanMemoryNodes (
  VOID
  )
{
  INTN Node;
  INT32 Retval;

  Node = FdtPathOffset (mFdtImage, "/memory");
  if (Node < 0) {
    return EFI_SUCCESS;
  }

  /*
   * Remove bogus memory nodes which can make the booted
   * OS go crazy and ignore the UEFI map.
   */
  DEBUG ((DEBUG_INFO, "Removing bogus /memory\n"));
  Retval = FdtDelNode (mFdtImage, Node);
  if (Retval != 0) {
    DEBUG ((DEBUG_ERROR, "Failed to remove /memory\n"));
    return EFI_NOT_FOUND;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
FixUartSpeed (
  VOID
  )
{
  INTN Node;
  const char *StdOutPath;
  char Buf[80];
  UINT8 UartIndex;

  Node = FdtPathOffset (mFdtImage, "/chosen");
  if (Node < 0) {
    return EFI_SUCCESS;
  }

  StdOutPath = FdtGetProp (mFdtImage, Node, "stdout-path", NULL);
  if (StdOutPath == NULL) {
    return EFI_SUCCESS;
  }

  if (FixedPcdGet64 (PcdSerialRegisterBase) == UART_BASE (0)) {
    UartIndex = 0;
  } else {
    UartIndex = 1 + (FixedPcdGet64 (PcdSerialRegisterBase) - UART_BASE (1)) / 0x10000;
  }
  AsciiSPrint (Buf, sizeof (Buf), "serial%u:%lun8", UartIndex, FixedPcdGet64 (PcdUartDefaultBaudRate));
  FdtSetPropString (mFdtImage, Node, "stdout-path", Buf);

  return EFI_SUCCESS;
}

/*
 * Give every Ethernet controller referenced by /aliases/ethernetN a stable,
 * unique MAC address derived from the SoC OTP, in the same way U-Boot fills
 * in local-mac-address. ethernet0/ethernet1 get exactly the addresses that
 * GmacPlatformDxe uses for the first/second GMAC (last octet even/odd);
 * higher indices additionally flip bits 1-2 of the last octet.
 *
 * This matters for controllers without a factory programmed address, like
 * the RTL8125B NICs on the Hinlink H68K, and keeps the GMAC addresses the
 * same in UEFI and in devicetree OSes.
 */
STATIC
EFI_STATUS
FixEthernetMacAddresses (
  VOID
  )
{
  INTN        Aliases;
  INTN        Node;
  CONST CHAR8 *Prop;
  INT32       PropLen;
  CHAR8       Path[128];
  CHAR8       Name[16];
  UINT32      MacLo;
  UINT32      MacHi;
  UINT8       Base[6];
  UINT8       Mac[6];
  UINT32      Index;
  INT32       Retval;

  if (FdtPathOffset (mFdtImage, "/aliases") < 0) {
    return EFI_SUCCESS;
  }

  OtpGetMacAddress (&MacLo, &MacHi);
  Base[0] = MacLo & 0xFF;
  Base[1] = (MacLo >> 8) & 0xFF;
  Base[2] = (MacLo >> 16) & 0xFF;
  Base[3] = (MacLo >> 24) & 0xFF;
  Base[4] = MacHi & 0xFF;
  Base[5] = (MacHi >> 8) & 0xFF;

  for (Index = 0; Index < 8; Index++) {
    //
    // Adding a property can move other nodes and properties in the blob,
    // so look up /aliases again and copy the path out of it every time.
    //
    Aliases = FdtPathOffset (mFdtImage, "/aliases");
    if (Aliases < 0) {
      break;
    }

    AsciiSPrint (Name, sizeof (Name), "ethernet%u", Index);
    Prop = FdtGetProp (mFdtImage, Aliases, Name, &PropLen);
    if ((Prop == NULL) || (PropLen <= 0) || (PropLen > (INT32)sizeof (Path)) ||
        (Prop[PropLen - 1] != '\0'))
    {
      continue;
    }

    CopyMem (Path, Prop, PropLen);

    Node = FdtPathOffset (mFdtImage, Path);
    if (Node < 0) {
      DEBUG ((DEBUG_WARN, "FDT: %a -> %a not found\n", Name, Path));
      continue;
    }

    CopyMem (Mac, Base, sizeof (Mac));
    Mac[5] = (Mac[5] & ~1U) | (Index & 1U);
    Mac[5] ^= (Index & ~1U);

    Retval = FdtSetProp (mFdtImage, Node, "local-mac-address", Mac, sizeof (Mac));
    if (Retval != 0) {
      DEBUG ((DEBUG_ERROR, "FDT: failed to set MAC address of %a: %d\n", Path, Retval));
      continue;
    }

    DEBUG ((
      DEBUG_INFO,
      "FDT: %a (%a) MAC address %02X:%02X:%02X:%02X:%02X:%02X\n",
      Name,
      Path,
      Mac[0],
      Mac[1],
      Mac[2],
      Mac[3],
      Mac[4],
      Mac[5]
      ));
  }

  return EFI_SUCCESS;
}

#ifdef QUARTZ64
STATIC
EFI_STATUS
FixMultiPhy1Mode (
  VOID
  )
{
  INTN Node;

  Node = FdtPathOffset (mFdtImage, "/sata@fc400000");
  if (Node < 0) {
    DEBUG ((DEBUG_ERROR, "Node /sata@fc400000 not found"));
    return EFI_SUCCESS;
  }
  FdtSetPropString (mFdtImage, Node, "status",
                    PcdGet32 (PcdMultiPhy1Mode) == MULTIPHY_MODE_SEL_SATA ? "okay" : "disabled");

  Node = FdtPathOffset (mFdtImage, "/usb@fd000000");
  if (Node < 0) {
    DEBUG ((DEBUG_ERROR, "Node /usb@fd000000 not found"));
    return EFI_SUCCESS;
  }
  FdtSetPropString (mFdtImage, Node, "status",
                    PcdGet32 (PcdMultiPhy1Mode) == MULTIPHY_MODE_SEL_USB3 ? "okay" : "disabled");

  return EFI_SUCCESS;
}
#endif

/**
  @param  ImageHandle   of the loaded driver
  @param  SystemTable   Pointer to the System Table

  @retval EFI_SUCCESS           Protocol registered
  @retval EFI_OUT_OF_RESOURCES  Cannot allocate protocol data structure
  @retval EFI_DEVICE_ERROR      Hardware problems

**/
EFI_STATUS
EFIAPI
FdtDxeInitialize (
  IN EFI_HANDLE         ImageHandle,
  IN EFI_SYSTEM_TABLE   *SystemTable
  )
{
  INT32      Retval;
  EFI_STATUS Status;
  UINTN      FdtSize;
  VOID       *FdtImage = NULL;

  switch (PcdGet32 (PcdSystemTableMode)) {
  case SYSTEM_TABLE_MODE_BOTH:
  case SYSTEM_TABLE_MODE_DT:
    break;
  default:
    DEBUG ((DEBUG_ERROR, "Not installing FDT (user config)\n"));
    return EFI_SUCCESS;
  }

  FdtImage = (VOID*)(UINTN)PcdGet64 (PcdFdtBaseAddress);
  Retval = FdtCheckHeader (FdtImage);
  if (Retval != 0) {
    DEBUG ((DEBUG_ERROR, "No devicetree passed from loader.\n"));
    return EFI_NOT_FOUND;
  }

  FdtSize = FdtTotalSize (FdtImage);

  /*
   * Probably overkill.
   */
  FdtSize += EFI_PAGE_SIZE * 2;
  Status = gBS->AllocatePages (AllocateAnyPages, EfiBootServicesData,
                  EFI_SIZE_TO_PAGES (FdtSize), (EFI_PHYSICAL_ADDRESS*)&mFdtImage);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Failed to allocate devicetree: %r\n", Status));
    goto out;
  }

  Retval = FdtOpenInto (FdtImage, mFdtImage, FdtSize);
  if (Retval != 0) {
     DEBUG ((DEBUG_ERROR, "FdtOpenInto failed: %d\n", Retval));
     goto out;
  }

  /*
   * These are all best-effort.
   */

  Status = CleanMemoryNodes ();
  if (EFI_ERROR (Status)) {
    Print (L"Failed to clean memory nodes: %r\n", Status);
  }

  Status = FixUartSpeed ();
  if (EFI_ERROR (Status)) {
    Print (L"Failed to fix UART speed: %r\n", Status);
  }

  if (FixedPcdGetBool (PcdFdtFixupEthernetMac)) {
    Status = FixEthernetMacAddresses ();
    if (EFI_ERROR (Status)) {
      Print (L"Failed to set Ethernet MAC addresses: %r\n", Status);
    }
  }

#ifdef QUARTZ64
  Status = FixMultiPhy1Mode ();
  if (EFI_ERROR (Status)) {
    Print (L"Failed to fix MULTI-PHY1 mode: %r\n", Status);
  }
#endif

  DEBUG ((DEBUG_INFO, "Installed devicetree at address %p\n", mFdtImage));
  Status = gBS->InstallConfigurationTable (&gFdtTableGuid, mFdtImage);
  if (EFI_ERROR (Status)) {
     DEBUG ((DEBUG_ERROR, "Couldn't register devicetree: %r\n", Status));
     goto out;
  }

out:
  if (EFI_ERROR(Status)) {
    if (mFdtImage != NULL) {
      gBS->FreePages ((EFI_PHYSICAL_ADDRESS) mFdtImage, EFI_SIZE_TO_PAGES (FdtSize));
    }
  }
  return Status;
}
