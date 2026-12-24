/** @file
 *
 *  Board init for the Hinlink H68K platform
 *  (Hinlink OPC-H68K, sold by Seeed as LinkStar H68K)
 *
 *  Pin assignments follow the mainline Linux devicetree
 *  (arch/arm64/boot/dts/rockchip/rk3568-hinlink-h68k.dts and
 *  rk3568-hinlink-opc.dtsi).
 *
 *  Copyright (c) 2021-2022, Jared McNeill <jmcneill@invisible.ca>
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include <Base.h>
#include <Library/ArmLib.h>
#include <Library/DebugLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/UefiLib.h>
#include <Library/BaseLib.h>
#include <Library/PcdLib.h>
#include <Library/PrintLib.h>
#include <Library/IoLib.h>
#include <Library/TimerLib.h>
#include <Library/CruLib.h>
#include <Library/GpioLib.h>
#include <Library/I2cLib.h>
#include <Library/MultiPhyLib.h>
#include <Library/OtpLib.h>
#include <Library/SocLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseMemoryLib.h>

#include <IndustryStandard/Rk356x.h>
#include <IndustryStandard/Rk356xCru.h>

#include "EthernetPhy.h"

/*
 * GMAC registers
 */
#define GMAC0_MAC_ADDRESS0_LOW  (GMAC0_BASE + 0x0304)
#define GMAC0_MAC_ADDRESS0_HIGH (GMAC0_BASE + 0x0300)
#define GMAC1_MAC_ADDRESS0_LOW  (GMAC1_BASE + 0x0304)
#define GMAC1_MAC_ADDRESS0_HIGH (GMAC1_BASE + 0x0300)

#define GRF_MAC0_CON0           (SYS_GRF + 0x0380)
#define GRF_MAC1_CON0           (SYS_GRF + 0x0388)
#define  CLK_RX_DL_CFG_SHIFT    8
#define  CLK_TX_DL_CFG_SHIFT    0
#define  CLK_DL_CFG_MASK        0x7F7FU
#define GRF_MAC0_CON1           (SYS_GRF + 0x0384)
#define GRF_MAC1_CON1           (SYS_GRF + 0x038C)
#define  PHY_INTF_SEL_SHIFT     4
#define  PHY_INTF_SEL_MASK      (0x7U << PHY_INTF_SEL_SHIFT)
#define  PHY_INTF_SEL_RGMII     (1U << PHY_INTF_SEL_SHIFT)
#define  FLOWCTRL               BIT3
#define  MAC_SPEED              BIT2
#define  RXCLK_DLY_ENA          BIT1
#define  TXCLK_DLY_ENA          BIT0

/*
 * CRU_CLKSEL_CON31 (GMAC0) / CRU_CLKSEL_CON33 (GMAC1)
 */
#define  CLK_MAC_2TOP_SEL_MASK      (0x3U << 8)   /* 0: cpll_125m */
#define  CLK_GMAC_RGMII_SPEED_MASK  (0x3U << 4)   /* 0: clk_gmac (1000 Mbps) */
#define  CLK_GMAC_SRC_SEL           BIT2          /* 0: clk_mac_2top, 1: gmac_clkin (IO) */
#define  CLK_GMAC_RX_TX_SEL_MASK    (0x3U << 0)   /* 0: RGMII speed clock */
#define  CLK_GMAC_CONFIG_MASK       (CLK_MAC_2TOP_SEL_MASK | CLK_GMAC_RGMII_SPEED_MASK | \
                                     CLK_GMAC_SRC_SEL | CLK_GMAC_RX_TX_SEL_MASK)

/*
 * Both PHYs (RTL8211F, or YT8531 on some boards) are at MDIO address 1.
 */
#define GMAC_PHY_ADDR           1

/*
 * PMIC registers
*/
#define PMIC_I2C_ADDR           0x20

#define PMIC_CHIP_NAME          0xed
#define PMIC_CHIP_VER           0xee
#define PMIC_POWER_EN1          0xb2
#define PMIC_POWER_EN2          0xb3
#define PMIC_POWER_EN3          0xb4
#define PMIC_LDO1_ON_VSEL       0xcc
#define PMIC_LDO2_ON_VSEL       0xce
#define PMIC_LDO3_ON_VSEL       0xd0
#define PMIC_LDO4_ON_VSEL       0xd2
#define PMIC_LDO6_ON_VSEL       0xd6
#define PMIC_LDO7_ON_VSEL       0xd8
#define PMIC_LDO8_ON_VSEL       0xda
#define PMIC_LDO9_ON_VSEL       0xdc

/*
 * CPU_GRF registers
*/
#define GRF_CPU_COREPVTPLL_CON0               (CPU_GRF + 0x0010)
#define  CORE_PVTPLL_RING_LENGTH_SEL_SHIFT    3
#define  CORE_PVTPLL_RING_LENGTH_SEL_MASK     (0x1FU << CORE_PVTPLL_RING_LENGTH_SEL_SHIFT)
#define  CORE_PVTPLL_OSC_EN                   BIT1
#define  CORE_PVTPLL_START                    BIT0

/*
 * SYS_GRF registers
 */
#define GRF_IOFUNC_SEL0                       (SYS_GRF + 0x0300)
#define  GMAC1_IOMUX_SEL                      BIT8

/*
 * PMU registers
 */
#define PMU_NOC_AUTO_CON0                     (PMU_BASE + 0x0070)
#define PMU_NOC_AUTO_CON1                     (PMU_BASE + 0x0074)

/*
 * GPIOs (see rk3568-hinlink-opc.dtsi / rk3568-hinlink-h68k.dts)
 */
#define USB_POWER_EN_BANK       0               /* vcc5v0_usb30_otg0, all USB ports */
#define USB_POWER_EN_PIN        GPIO_PIN_PA5
#define SD_POWER_EN_BANK        0               /* vcc3v3_sd */
#define SD_POWER_EN_PIN         GPIO_PIN_PA6
#define GMAC0_PHY_RESET_BANK    2               /* gmac0_rstn, active low */
#define GMAC0_PHY_RESET_PIN     GPIO_PIN_PD3
#define GMAC1_PHY_RESET_BANK    1               /* gmac1_rstn, active low */
#define GMAC1_PHY_RESET_PIN     GPIO_PIN_PB0
#define LED_WAN_BANK            3               /* blue */
#define LED_WAN_PIN             GPIO_PIN_PA5
#define LED_DISK_BANK           3               /* amber */
#define LED_DISK_PIN            GPIO_PIN_PA7
#define LED_STATUS_BANK         3               /* green */
#define LED_STATUS_PIN          GPIO_PIN_PB0

/* reset-assert-us / reset-deassert-us of the PHY nodes */
#define PHY_RESET_ASSERT_US     20000
#define PHY_RESET_DEASSERT_US   100000

/*
 * Only the pins from the DT pinctrl groups gmac0_miim, gmac0_tx_bus2,
 * gmac0_rx_bus2, gmac0_rgmii_clk and gmac0_rgmii_bus. Unlike boards that
 * feed the GMAC clock from the PHY, the H68K does not use the
 * gmac0_mclkinout pin (clock_in_out = "output").
 */
STATIC CONST GPIO_IOMUX_CONFIG mGmac0IomuxConfig[] = {
  { "gmac0_mdcm",         2, GPIO_PIN_PC3, 2, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac0_mdio",         2, GPIO_PIN_PC4, 2, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac0_txd0",         2, GPIO_PIN_PB3, 1, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_2 },
  { "gmac0_txd1",         2, GPIO_PIN_PB4, 1, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_2 },
  { "gmac0_txen",         2, GPIO_PIN_PB5, 1, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac0_rxd0",         2, GPIO_PIN_PB6, 1, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac0_rxd1",         2, GPIO_PIN_PB7, 2, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac0_rxdvcrs",      2, GPIO_PIN_PC0, 2, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac0_rxclk",        2, GPIO_PIN_PA5, 2, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac0_txclk",        2, GPIO_PIN_PB0, 2, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_1 },
  { "gmac0_rxd2",         2, GPIO_PIN_PA3, 2, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac0_rxd3",         2, GPIO_PIN_PA4, 2, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac0_txd2",         2, GPIO_PIN_PA6, 2, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_2 },
  { "gmac0_txd3",         2, GPIO_PIN_PA7, 2, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_2 },
};

STATIC CONST GPIO_IOMUX_CONFIG mGmac1IomuxConfig[] = {
  { "gmac1_mdcm1",        4, GPIO_PIN_PB6, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac1_mdiom1",       4, GPIO_PIN_PB7, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac1_txd0m1",       4, GPIO_PIN_PA4, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_2 },
  { "gmac1_txd1m1",       4, GPIO_PIN_PA5, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_2 },
  { "gmac1_txenm1",       4, GPIO_PIN_PA6, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac1_rxd0m1",       4, GPIO_PIN_PA7, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac1_rxd1m1",       4, GPIO_PIN_PB0, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac1_rxdvcrsm1",    4, GPIO_PIN_PB1, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac1_rxclkm1",      4, GPIO_PIN_PA3, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac1_txclkm1",      4, GPIO_PIN_PA0, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_1 },
  { "gmac1_rxd2m1",       4, GPIO_PIN_PA1, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac1_rxd3m1",       4, GPIO_PIN_PA2, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_DEFAULT },
  { "gmac1_txd2m1",       3, GPIO_PIN_PD6, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_2 },
  { "gmac1_txd3m1",       3, GPIO_PIN_PD7, 3, GPIO_PIN_PULL_NONE, GPIO_PIN_DRIVE_2 },
};

STATIC
VOID
GpioOutput (
  IN UINT8    Bank,
  IN UINT8    Pin,
  IN BOOLEAN  Value
  )
{
  GpioPinSetFunction (Bank, Pin, 0);
  GpioPinSetPull (Bank, Pin, GPIO_PIN_PULL_NONE);
  GpioPinWrite (Bank, Pin, Value);
  GpioPinSetDirection (Bank, Pin, GPIO_PIN_OUTPUT);
}

STATIC
VOID
BoardInitGmacClocksAndDelays (
  IN UINTN    ClkSelCon,
  IN UINTN    GrfCon0,
  IN UINTN    GrfCon1
  )
{
  /*
   * clock_in_out = "output": the 125 MHz RGMII TX clock comes from the
   * CRU (cpll_125m -> clk_mac_2top -> clk_gmac), not from an external
   * clock input. Select RGMII mode at 1000 Mbps.
   */
  MmioWrite32 (ClkSelCon, (CLK_GMAC_CONFIG_MASK << 16) | 0);

  /*
   * phy-mode = "rgmii-id": the PHY adds the TX and RX clock delays, so the
   * MAC delay lines must be disabled. Enabling them as well would delay
   * the clocks twice and break the link at 1000 Mbps.
   */
  MmioWrite32 (GrfCon0, CLK_DL_CFG_MASK << 16);
  MmioWrite32 (GrfCon1,
               ((PHY_INTF_SEL_MASK | TXCLK_DLY_ENA | RXCLK_DLY_ENA) << 16) |
               PHY_INTF_SEL_RGMII);
}

STATIC
VOID
BoardInitGmac (
  VOID
  )
{
  UINT32 MacLo, MacHi;

  DEBUG ((DEBUG_INFO, "BOARD: GMAC init\n"));

  /* Assert reset */
  CruAssertSoftReset (13, 7);  // GMAC0
  CruAssertSoftReset (14, 12); // GMAC1

  /* Select M1 mux solution for GMAC1 */
  MmioWrite32 (GRF_IOFUNC_SEL0, (GMAC1_IOMUX_SEL << 16) | GMAC1_IOMUX_SEL);

  /* Configure pins */
  GpioSetIomuxConfig (mGmac0IomuxConfig, ARRAY_SIZE (mGmac0IomuxConfig));
  GpioSetIomuxConfig (mGmac1IomuxConfig, ARRAY_SIZE (mGmac1IomuxConfig));

  /* Clocks and RGMII delays */
  BoardInitGmacClocksAndDelays (CRU_CLKSEL_CON (31), GRF_MAC0_CON0, GRF_MAC0_CON1);
  BoardInitGmacClocksAndDelays (CRU_CLKSEL_CON (33), GRF_MAC1_CON0, GRF_MAC1_CON1);

  /* Reset both PHYs (reset-assert-us / reset-deassert-us from the DT) */
  GpioOutput (GMAC0_PHY_RESET_BANK, GMAC0_PHY_RESET_PIN, FALSE);
  GpioOutput (GMAC1_PHY_RESET_BANK, GMAC1_PHY_RESET_PIN, FALSE);
  MicroSecondDelay (PHY_RESET_ASSERT_US);
  GpioPinWrite (GMAC0_PHY_RESET_BANK, GMAC0_PHY_RESET_PIN, TRUE);
  GpioPinWrite (GMAC1_PHY_RESET_BANK, GMAC1_PHY_RESET_PIN, TRUE);
  MicroSecondDelay (PHY_RESET_DEASSERT_US);

  /* Deassert reset */
  CruDeassertSoftReset (13, 7);  // GMAC0
  CruDeassertSoftReset (14, 12); // GMAC1

  /*
   * Generate MAC addresses from the first 32 bytes in the OTP and write
   * them to GMAC0 and GMAC1. This matches what GmacPlatformDxe uses and
   * what FdtDxe puts in the devicetree, so the addresses are the same in
   * UEFI and in every OS.
   *
   * Use sequential MAC addresses. Last byte is even for GMAC0, and odd for GMAC1.
   */
  OtpGetMacAddress (&MacLo, &MacHi);

  MacHi &= ~(1 << 8);
  MmioWrite32 (GMAC0_MAC_ADDRESS0_LOW, MacLo);
  MmioWrite32 (GMAC0_MAC_ADDRESS0_HIGH, MacHi);

  MacHi |= 1 << 8;
  MmioWrite32 (GMAC1_MAC_ADDRESS0_LOW, MacLo);
  MmioWrite32 (GMAC1_MAC_ADDRESS0_HIGH, MacHi);

  EthernetPhyInit (GMAC0_BASE, GMAC_PHY_ADDR);
  EthernetPhyInit (GMAC1_BASE, GMAC_PHY_ADDR);
}

STATIC
EFI_STATUS
PmicRead (
  IN UINT8 Register,
  OUT UINT8 *Value
  )
{
  return I2cRead (I2C0_BASE, PMIC_I2C_ADDR,
                  &Register, sizeof (Register),
                  Value, sizeof (*Value));
}

STATIC
EFI_STATUS
PmicWrite (
  IN UINT8 Register,
  IN UINT8 Value
  )
{
  return I2cWrite (I2C0_BASE, PMIC_I2C_ADDR,
                  &Register, sizeof (Register),
                  &Value, sizeof (Value));
}

STATIC
VOID
BoardInitPmic (
  VOID
  )
{
  EFI_STATUS Status;
  UINT16 ChipName;
  UINT8 ChipVer;
  UINT8 Value;

  DEBUG ((DEBUG_INFO, "BOARD: PMIC init\n"));

  GpioPinSetPull (0, GPIO_PIN_PB1, GPIO_PIN_PULL_NONE);
  GpioPinSetInput (0, GPIO_PIN_PB1, GPIO_PIN_INPUT_SCHMITT);
  GpioPinSetFunction (0, GPIO_PIN_PB1, 1);
  GpioPinSetPull (0, GPIO_PIN_PB2, GPIO_PIN_PULL_NONE);
  GpioPinSetInput (0, GPIO_PIN_PB2, GPIO_PIN_INPUT_SCHMITT);
  GpioPinSetFunction (0, GPIO_PIN_PB2, 1);

  Status = PmicRead (PMIC_CHIP_NAME, &Value);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_WARN, "Failed to read PMIC chip name! %r\n", Status));
    ASSERT (FALSE);
  }
  ChipName = (UINT16)Value << 4;

  Status = PmicRead (PMIC_CHIP_VER, &Value);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_WARN, "Failed to read PMIC chip version! %r\n", Status));
    ASSERT (FALSE);
  }
  ChipName |= (Value >> 4) & 0xF;
  ChipVer = Value & 0xF;

  DEBUG ((DEBUG_INFO, "PMIC: Detected RK%03X ver 0x%X\n", ChipName, ChipVer));
  ASSERT (ChipName == 0x809);

  /* Initialize PMIC (regulator map is identical to the ROC-RK3568-PC) */
  PmicWrite (PMIC_LDO1_ON_VSEL, 0x0c);  /* 0.9V - vdda0v9_image */
  PmicWrite (PMIC_LDO2_ON_VSEL, 0x0c);  /* 0.9V - vdda_0v9 */
  PmicWrite (PMIC_LDO3_ON_VSEL, 0x0c);  /* 0.9V - vdda0v9_pmu */
  PmicWrite (PMIC_LDO4_ON_VSEL, 0x6c);  /* 3.3V - vccio_acodec */
  /* Skip LDO5 for now; 1.8V/3.3V - vccio_sd */
  PmicWrite (PMIC_LDO6_ON_VSEL, 0x6c);  /* 3.3V - vcc3v3_pmu */
  PmicWrite (PMIC_LDO7_ON_VSEL, 0x30);  /* 1.8V - vcca_1v8 */
  PmicWrite (PMIC_LDO8_ON_VSEL, 0x30);  /* 1.8V - vcca1v8_pmu */
  PmicWrite (PMIC_LDO9_ON_VSEL, 0x30);  /* 1.8V - vcca1v8_image */

  PmicWrite (PMIC_POWER_EN1, 0xff); /* LDO1, LDO2, LDO3, LDO4 */
  PmicWrite (PMIC_POWER_EN2, 0xee); /* LDO6, LDO7, LDO8 */
  PmicWrite (PMIC_POWER_EN3, 0x55); /* LDO9, SW1 */
}

STATIC
VOID
BoardInitPcie (
  VOID
  )
{
  /*
   * The PCIe host bridge library drives LAN A's PERST# (GPIO2_D0) and the
   * PCIe power switch vcc3v3_pi6c_05 (GPIO0_C4) through the GPIO controller
   * (see PcdPcieResetGpio* / PcdPciePowerGpio*). Make sure both pads are
   * muxed as GPIOs, like the lan_reseta / lan_power_en pinctrl nodes in the DT.
   */
  GpioPinSetFunction (2, GPIO_PIN_PD0, 0);
  GpioPinSetPull (2, GPIO_PIN_PD0, GPIO_PIN_PULL_NONE);
  GpioPinSetFunction (0, GPIO_PIN_PC4, 0);
  GpioPinSetPull (0, GPIO_PIN_PC4, GPIO_PIN_PULL_NONE);
}

STATIC
VOID
BoardInitLeds (
  VOID
  )
{
  /* Status LED on (linux,default-trigger = "default-on"), the others off */
  GpioOutput (LED_STATUS_BANK, LED_STATUS_PIN, TRUE);
  GpioOutput (LED_WAN_BANK, LED_WAN_PIN, FALSE);
  GpioOutput (LED_DISK_BANK, LED_DISK_PIN, FALSE);
}

EFI_STATUS
EFIAPI
BoardInitDriverEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  DEBUG ((DEBUG_INFO, "BOARD: BoardInitDriverEntryPoint() called\n"));

  SocSetDomainVoltage (PMUIO2, VCC_3V3);  /* vcc3v3_pmu */
  SocSetDomainVoltage (VCCIO1, VCC_3V3);  /* vccio_acodec */
  /* VCCIO3 is vccio_sd */
  SocSetDomainVoltage (VCCIO4, VCC_1V8);  /* vcc_1v8 */
  SocSetDomainVoltage (VCCIO5, VCC_3V3);  /* vcc_3v3 */
  SocSetDomainVoltage (VCCIO6, VCC_1V8);  /* vcc_1v8 */
  SocSetDomainVoltage (VCCIO7, VCC_3V3);  /* vcc_3v3 */

  BoardInitPmic ();

  /* Enable automatic clock gating */
  MmioWrite32 (PMU_NOC_AUTO_CON0, 0xFFFFFFFFU);
  MmioWrite32 (PMU_NOC_AUTO_CON1, 0x000F000FU);

  /* Set core_pvtpll ring length */
  MmioWrite32 (GRF_CPU_COREPVTPLL_CON0,
               ((CORE_PVTPLL_RING_LENGTH_SEL_MASK | CORE_PVTPLL_OSC_EN | CORE_PVTPLL_START) << 16) |
               (5U << CORE_PVTPLL_RING_LENGTH_SEL_SHIFT) | CORE_PVTPLL_OSC_EN | CORE_PVTPLL_START);

  BoardInitLeds ();

  /*
   * MULTI-PHY 0: SATA0 (on the Type-C connector, via an adapter)
   * MULTI-PHY 1: USB 3.0 host (XHCI1)
   * MULTI-PHY 2: PCIe2x1 (M.2 WiFi slot), configured by the OS
   */
  MultiPhySetMode (0, MULTIPHY_MODE_SATA);
  MultiPhySetMode (1, MULTIPHY_MODE_USB3);

  /* Power the USB ports (vcc5v0_usb30_otg0) */
  GpioOutput (USB_POWER_EN_BANK, USB_POWER_EN_PIN, TRUE);

  /* Power the microSD slot (vcc3v3_sd) */
  GpioOutput (SD_POWER_EN_BANK, SD_POWER_EN_PIN, TRUE);

  /* PCIe pin setup (the host bridge driver does the rest) */
  BoardInitPcie ();

  /* GMAC setup */
  BoardInitGmac ();

  return EFI_SUCCESS;
}
