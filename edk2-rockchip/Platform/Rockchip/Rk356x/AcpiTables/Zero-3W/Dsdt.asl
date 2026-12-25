/** @file
*  Differentiated System Description Table Fields (DSDT) for the Radxa Zero 3W.
*
*  Copyright (c) 2022, Jared McNeill <jmcneill@invisible.ca>
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <IndustryStandard/Acpi60.h>

DefinitionBlock ("DsdtTable.aml", "DSDT",
                 EFI_ACPI_6_0_DIFFERENTIATED_SYSTEM_DESCRIPTION_TABLE_REVISION,
                 "RKCP  ", "RK356X  ", FixedPcdGet32 (PcdAcpiDefaultOemRevision)) {
  Scope (_SB) {

    include ("Cpu.asl")
    include ("Tsadc.asl")
    include ("Uart.asl")
    include ("Wdt.asl")
    include ("Usb2.asl")
    include ("Usb3.asl")
    include ("Mshc.asl")
    include ("Emmc.asl")

    // No Ethernet (that is the ZERO 3E), no PCIe and no SATA on this board.

  } // Scope (_SB)
}
