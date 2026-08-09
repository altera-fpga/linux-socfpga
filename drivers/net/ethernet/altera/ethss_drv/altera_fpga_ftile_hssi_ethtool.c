// SPDX-License-Identifier: GPL-2.0-only
/*
 * Ethtool support for Altera FPGA F-tile Ethernet MAC driver
 * Copyright (C) 2026 Altera Corporation. All rights reserved
 *
 * Contributors:
 *   Preetam Narayan
 *   Subhransu S. Prusty
 *
 */

#include <linux/ethtool.h>
#include <linux/kernel.h>
#include <linux/netdevice.h>
#include "../hssiss/altera_hssiss.h"
#include "altera_fpga_ftile.h"

static char stat_gstrings[][ETH_GSTRING_LEN] = {
	"tx_packets",
	"rx_packets",
	"rx_crc_errors",
	"rx_align_errors",
	"tx_bytes",
	"rx_bytes",
	"tx_pause",
	"rx_pause",
	"rx_errors",
	"tx_errors",
	"rx_unicast",
	"rx_multicast",
	"rx_broadcast",
	"tx_discards",
	"tx_unicast",
	"tx_multicast",
	"tx_broadcast",
	"ether_drops",
	"rx_total_bytes",
	"rx_total_packets",
	"rx_undersize",
	"rx_oversize",
	"rx_64_bytes",
	"rx_65_127_bytes",
	"rx_128_255_bytes",
	"rx_256_511_bytes",
	"rx_512_1023_bytes",
	"rx_1024_1518_bytes",
	"rx_gte_1519_bytes",
	"rx_jabbers",
	"rx_runts",
};

void ftile_ethtool_fill_params(struct altera_fpga_ftile_priv *priv, struct altera_eth_intf *intf)
{
	BUILD_BUG_ON(ARRAY_SIZE(stat_gstrings) != HSSISS_MAC_STATS_MAX);

	strscpy(intf->ethtool_intf.driver, "altera_fpga_ftile", ETH_GSTRING_LEN);
	strscpy(intf->ethtool_intf.bus_info, dev_name(priv->dev), ETH_GSTRING_LEN);

	intf->ethtool_intf.statstring_len = ARRAY_SIZE(stat_gstrings);
	intf->ethtool_intf.statstring_buf = stat_gstrings[0];
}
