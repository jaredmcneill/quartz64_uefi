/** @file
 *
 *  Ethernet PHY init for the Hinlink H68K platform
 *
 *  Both GMACs are connected to a Realtek RTL8211F at MDIO address 1. The
 *  board is designed for the PHY to add the RGMII clock delays ("rgmii-id"),
 *  so the internal TX and RX delays of the PHY are enabled here and the MAC
 *  side delay lines are left disabled by BoardInitDxe.
 *
 *  Copyright (c) 2021-2022, Jared McNeill <jmcneill@invisible.ca>
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include <Base.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/TimerLib.h>
#include "EthernetPhy.h"

/* GMAC registers */
#define GMAC_MAC_MDIO_ADDRESS             0x0200
#define  GMAC_MAC_MDIO_ADDRESS_PA_SHIFT   21
#define  GMAC_MAC_MDIO_ADDRESS_RDA_SHIFT  16
#define  GMAC_MAC_MDIO_ADDRESS_CR_SHIFT   8
#define  GMAC_MAC_MDIO_ADDRESS_CR_100_150 (1U << GMAC_MAC_MDIO_ADDRESS_CR_SHIFT)
#define  GMAC_MAC_MDIO_ADDRESS_GOC_SHIFT  2
#define  GMAC_MAC_MDIO_ADDRESS_GOC_READ   (3U << GMAC_MAC_MDIO_ADDRESS_GOC_SHIFT)
#define  GMAC_MAC_MDIO_ADDRESS_GOC_WRITE  (1U << GMAC_MAC_MDIO_ADDRESS_GOC_SHIFT)
#define  GMAC_MAC_MDIO_ADDRESS_GB         BIT0
#define GMAC_MAC_MDIO_DATA                0x0204

/* MII registers */
#define MII_PHYIDR1                       0x02
#define MII_PHYIDR2                       0x03

/* Realtek RTL8211F PHY registers */
#define RTL8211F_PAGSR                    0x1F
#define RTL8211F_PAGE_MII                 0x0D08
#define RTL8211F_MIICR1                   0x11
#define  RTL8211F_MIICR1_TXDLY_EN         BIT8
#define RTL8211F_MIICR2                   0x15
#define  RTL8211F_MIICR2_RXDLY_EN         BIT3

#define RTL8211F_PHY_ID                   0x001CC916
#define RTL8211F_VD_PHY_ID                0x001CC878

STATIC
EFI_STATUS
MdioWait (
  IN EFI_PHYSICAL_ADDRESS  GmacBase
  )
{
  UINTN  Retry;

  for (Retry = 1000; Retry > 0; Retry--) {
    if ((MmioRead32 (GmacBase + GMAC_MAC_MDIO_ADDRESS) & GMAC_MAC_MDIO_ADDRESS_GB) == 0) {
      return EFI_SUCCESS;
    }

    MicroSecondDelay (10);
  }

  DEBUG ((DEBUG_WARN, "MDIO: timeout (GMAC 0x%lx)\n", GmacBase));
  return EFI_TIMEOUT;
}

STATIC
EFI_STATUS
PhyRead (
  IN  EFI_PHYSICAL_ADDRESS  GmacBase,
  IN  UINT8                 Phy,
  IN  UINT16                Reg,
  OUT UINT16                *Value
  )
{
  EFI_STATUS  Status;

  *Value = 0xFFFFU;

  MmioWrite32 (
    GmacBase + GMAC_MAC_MDIO_ADDRESS,
    GMAC_MAC_MDIO_ADDRESS_CR_100_150 |
    ((UINT32)Phy << GMAC_MAC_MDIO_ADDRESS_PA_SHIFT) |
    ((UINT32)Reg << GMAC_MAC_MDIO_ADDRESS_RDA_SHIFT) |
    GMAC_MAC_MDIO_ADDRESS_GOC_READ |
    GMAC_MAC_MDIO_ADDRESS_GB
    );

  Status = MdioWait (GmacBase);
  if (!EFI_ERROR (Status)) {
    *Value = MmioRead32 (GmacBase + GMAC_MAC_MDIO_DATA) & 0xFFFFU;
  }

  return Status;
}

STATIC
EFI_STATUS
PhyWrite (
  IN EFI_PHYSICAL_ADDRESS  GmacBase,
  IN UINT8                 Phy,
  IN UINT16                Reg,
  IN UINT16                Value
  )
{
  MmioWrite32 (GmacBase + GMAC_MAC_MDIO_DATA, Value);
  MmioWrite32 (
    GmacBase + GMAC_MAC_MDIO_ADDRESS,
    GMAC_MAC_MDIO_ADDRESS_CR_100_150 |
    ((UINT32)Phy << GMAC_MAC_MDIO_ADDRESS_PA_SHIFT) |
    ((UINT32)Reg << GMAC_MAC_MDIO_ADDRESS_RDA_SHIFT) |
    GMAC_MAC_MDIO_ADDRESS_GOC_WRITE |
    GMAC_MAC_MDIO_ADDRESS_GB
    );

  return MdioWait (GmacBase);
}

STATIC
VOID
PhyModify (
  IN EFI_PHYSICAL_ADDRESS  GmacBase,
  IN UINT8                 Phy,
  IN UINT16                Reg,
  IN UINT16                Clear,
  IN UINT16                Set
  )
{
  UINT16  Value;

  if (!EFI_ERROR (PhyRead (GmacBase, Phy, Reg, &Value))) {
    PhyWrite (GmacBase, Phy, Reg, (Value & ~Clear) | Set);
  }
}

STATIC
VOID
Rtl8211fPhyInit (
  IN EFI_PHYSICAL_ADDRESS  GmacBase,
  IN UINT8                 Phy
  )
{
  UINT16  Cr1;
  UINT16  Cr2;

  /* RGMII-ID: enable the PHY internal TX and RX clock delays. */
  PhyWrite (GmacBase, Phy, RTL8211F_PAGSR, RTL8211F_PAGE_MII);
  PhyModify (GmacBase, Phy, RTL8211F_MIICR1, 0, RTL8211F_MIICR1_TXDLY_EN);
  PhyModify (GmacBase, Phy, RTL8211F_MIICR2, 0, RTL8211F_MIICR2_RXDLY_EN);
  PhyRead (GmacBase, Phy, RTL8211F_MIICR1, &Cr1);
  PhyRead (GmacBase, Phy, RTL8211F_MIICR2, &Cr2);
  PhyWrite (GmacBase, Phy, RTL8211F_PAGSR, 0);

  DEBUG ((
    DEBUG_INFO,
    "MDIO: RTL8211F@%u TX delay %a, RX delay %a\n",
    Phy,
    (Cr1 & RTL8211F_MIICR1_TXDLY_EN) != 0 ? "on" : "off",
    (Cr2 & RTL8211F_MIICR2_RXDLY_EN) != 0 ? "on" : "off"
    ));
}

VOID
EthernetPhyInit (
  IN EFI_PHYSICAL_ADDRESS  GmacBase,
  IN UINT8                 PhyAddr
  )
{
  UINT16  Id1;
  UINT16  Id2;
  UINT32  PhyId;

  if (EFI_ERROR (PhyRead (GmacBase, PhyAddr, MII_PHYIDR1, &Id1)) ||
      EFI_ERROR (PhyRead (GmacBase, PhyAddr, MII_PHYIDR2, &Id2)))
  {
    DEBUG ((DEBUG_ERROR, "MDIO: no response from PHY %u on GMAC 0x%lx\n", PhyAddr, GmacBase));
    return;
  }

  PhyId = ((UINT32)Id1 << 16) | Id2;

  switch (PhyId) {
    case RTL8211F_PHY_ID:
    case RTL8211F_VD_PHY_ID:
      DEBUG ((DEBUG_INFO, "MDIO: Found Realtek RTL8211F GbE PHY at %u\n", PhyAddr));
      Rtl8211fPhyInit (GmacBase, PhyAddr);
      break;
    default:
      DEBUG ((DEBUG_WARN, "MDIO: Unknown PHY ID %08X at %u\n", PhyId, PhyAddr));
      break;
  }
}
