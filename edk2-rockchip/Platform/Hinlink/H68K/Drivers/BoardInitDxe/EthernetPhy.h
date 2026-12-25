/** @file
 *
 *  Copyright (c) 2022, Jared McNeill <jmcneill@invisible.ca>
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#ifndef ETHERNETPHY_H__
#define ETHERNETPHY_H__

VOID
EthernetPhyInit (
  IN EFI_PHYSICAL_ADDRESS  GmacBase,
  IN UINT8                 PhyAddr
  );

#endif /* ETHERNETPHY_H__ */
