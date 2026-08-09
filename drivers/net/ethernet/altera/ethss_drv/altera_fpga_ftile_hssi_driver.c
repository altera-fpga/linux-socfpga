// SPDX-License-Identifier: GPL-2.0-only
/*
 * Altera FPGA F-tile Ethernet MAC driver
 * Copyright (C) 2026 Altera Corporation. All rights reserved
 *
 * Contributors:
 *   Preetam Narayan
 *   Subhransu S. Prusty
 *
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/delay.h>
#include <linux/iopoll.h>
#include <linux/mod_devicetable.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/phy.h>
#include <linux/netdevice.h>
#include <linux/io.h>

#include "../altera_utils.h"
#include "../hssiss/altera_hssiss.h"
#include "altera_fpga_ftile.h"

#define FTILE_EHIP_RESET_POLL_INTERVAL	5 /* in us */
#define FTILE_EHIP_RESET_TIMEOUT	10000 /* in us */
#define ALTERA_FPGA_FTILE_NAME "altera_fpga_ftile"
#define CSR_DATA(offset, val, channel, type, access)	\
	((struct get_set_csr_data) {			\
		.offs = (offset),			\
		.data = (val),				\
		.ch = (channel),			\
		.reg_type = (type),			\
		.word = (access),			\
	})

static int ftile_csrrd32(struct altera_fpga_ftile_priv *priv,
			 enum altera_hssiss_tile_regbank regbank,
			 u32 chan, u32 offset, u32 *value)
{
	struct get_set_csr_data csr_access;
	struct altera_hssiss *hssi;
	int ret;

	csr_access = CSR_DATA(offset, 0, chan, regbank, BYTE_ACCESS);

	hssi = priv->intf.priv;

	if (!hssi || !hssi->ops.get_set_csr)
		return -ENODEV;

	ret = hssi->ops.get_set_csr(hssi, &csr_access, true);
	if (ret) {
		dev_err_ratelimited(priv->dev,
				    "Error reading the 32 bit regbank %d offset 0x%x rc %d\n",
				    regbank, offset, ret);
		return ret;
	}

	*value = csr_access.data;
	return 0;
}

static int ftile_csrwr32(struct altera_fpga_ftile_priv *priv,
			 enum altera_hssiss_tile_regbank regbank,
			 u32 chan, u32 offset, u32 reg_value)
{
	struct get_set_csr_data csr_access;
	struct altera_hssiss *hssi;
	int ret;

	csr_access = CSR_DATA(offset, reg_value, chan, regbank, BYTE_ACCESS);

	hssi = priv->intf.priv;
	if (!hssi || !hssi->ops.get_set_csr)
		return -ENODEV;

	ret = hssi->ops.get_set_csr(hssi, &csr_access, false);
	if (ret) {
		dev_err_ratelimited(priv->dev,
				    "Error writing 32 bit regbank %d offset 0x%x rc %d\n",
				    regbank, offset, ret);
	}

	return ret;
}

static int ftile_set_bit(struct altera_fpga_ftile_priv *priv,
			 enum altera_hssiss_tile_regbank regbank,
			 u32 chan, u32 offset, u32 bit_mask)
{
	u32 value;
	int ret;

	mutex_lock(&priv->csr_mutex);
	ret = ftile_csrrd32(priv, regbank, chan, offset, &value);
	if (ret)
		goto out;

	value |= bit_mask;
	ret = ftile_csrwr32(priv, regbank, chan, offset, value);

out:
	mutex_unlock(&priv->csr_mutex);
	return ret;
}

static int ftile_clear_bit(struct altera_fpga_ftile_priv *priv,
			   enum altera_hssiss_tile_regbank regbank,
			   u32 chan, u32 offset, u32 bit_mask)
{
	u32 value;
	int ret;

	mutex_lock(&priv->csr_mutex);
	ret = ftile_csrrd32(priv, regbank, chan, offset, &value);
	if (ret)
		goto out;

	value &= ~bit_mask;
	ret = ftile_csrwr32(priv, regbank, chan, offset, value);

out:
	mutex_unlock(&priv->csr_mutex);
	return ret;
}

static u32 ftile_eth_reconfig_csrrd32(struct altera_fpga_ftile_priv *priv, u32 offs, int *read_err)
{
	u32 value = 0;

	*read_err = ftile_csrrd32(priv, HSSI_ETH_RECONFIG, priv->tile_chan, offs, &value);
	return value;
}

static int ftile_wait_reset_ack(struct altera_fpga_ftile_priv *priv, u32 rst_ack_mask, u32 maskval)
{
	u32 tmp = 0;
	int read_err = 0;
	int ret;

	ret = read_poll_timeout(ftile_eth_reconfig_csrrd32, tmp,
				read_err || (tmp & rst_ack_mask) == maskval,
				FTILE_EHIP_RESET_POLL_INTERVAL,
				FTILE_EHIP_RESET_TIMEOUT, false,
				priv, eth_soft_csroffs(eth_reset_status), &read_err);

	if (read_err)
		ret = read_err;
	if (ret) {
		dev_err(priv->dev, "reset ack timeout: err=%d want=0x%x got=0x%x\n",
			ret, maskval, tmp & rst_ack_mask);
		return ret;
	}

	return 0;
}

static int ftile_ehip_reset(struct altera_eth_intf *intf, bool tx, bool rx, bool sys)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);
	u32 rst_ack_mask = ETH_SOFT_TX_RST | ETH_SOFT_RX_RST | ETH_EIO_SYS_RST;
	u32 chan = priv->tile_chan;
	u32 val;
	int ret;

	ret = ftile_csrrd32(priv, HSSI_ETH_RECONFIG, chan, eth_soft_csroffs(eth_reset), &val);
	if (ret)
		goto out;

	if (tx)
		val |= ETH_SOFT_TX_RST;

	if (rx)
		val |= ETH_SOFT_RX_RST;

	if (sys)
		val |= ETH_EIO_SYS_RST;

	ret = ftile_csrwr32(priv, HSSI_ETH_RECONFIG, chan, eth_soft_csroffs(eth_reset), val);
	if (ret)
		goto out;

	/* Reset acknowledgment is low for asserted soft resets; system reset clears all bits. */
	ret = ftile_wait_reset_ack(priv, rst_ack_mask,
				   val & ETH_EIO_SYS_RST ? 0 : ~val & rst_ack_mask);
out:
	return ret;
}

static int ftile_ehip_deassert_reset(struct altera_eth_intf *intf)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);
	u32 rst_ack_mask = ETH_SOFT_TX_RST | ETH_SOFT_RX_RST | ETH_EIO_SYS_RST;
	u32 chan = priv->tile_chan;
	u32 val;
	int ret;

	ret = ftile_csrrd32(priv, HSSI_ETH_RECONFIG, chan, eth_soft_csroffs(eth_reset), &val);
	if (ret)
		goto out;

	val &= ~(ETH_SOFT_TX_RST | ETH_SOFT_RX_RST | ETH_EIO_SYS_RST);

	ret = ftile_csrwr32(priv, HSSI_ETH_RECONFIG, chan, eth_soft_csroffs(eth_reset), val);
	if (ret)
		goto out;

	ret = ftile_wait_reset_ack(priv, rst_ack_mask, rst_ack_mask);
out:
	return ret;
}

static int ftile_convert_eth_speed_to_eth_rate(struct altera_fpga_ftile_priv *priv,
					       u32 eth_speed, u8 *eth_rate);

static int ftile_enable_mac(struct altera_fpga_ftile_priv *priv)
{
	u32 chan = priv->tile_chan;
	int ret;

	ret = ftile_clear_bit(priv, HSSI_ETH_RECONFIG, chan,
			      eth_mac_ptp_csroffs(priv->eth_rate, tx_mac_conf),
			      ETH_TX_MAC_DISABLE_TXMAC);
	if (ret)
		goto out;

	ret = ftile_clear_bit(priv, HSSI_ETH_RECONFIG, chan,
			      eth_mac_ptp_csroffs(priv->eth_rate, rx_mac_frwd_rx_crc),
			      ETH_RX_MAC_CRC_FORWARD);
out:
	return ret;
}

static int ftile_disable_mac(struct altera_fpga_ftile_priv *priv)
{
	u32 chan = priv->tile_chan;
	int ret;

	ret = ftile_set_bit(priv, HSSI_ETH_RECONFIG, chan,
			    eth_mac_ptp_csroffs(priv->eth_rate, tx_mac_conf),
			    ETH_TX_MAC_DISABLE_TXMAC);
	if (ret)
		goto out;

	ret = ftile_clear_bit(priv, HSSI_ETH_RECONFIG, chan,
			      eth_mac_ptp_csroffs(priv->eth_rate, tx_mac_conf),
			      ETH_TX_MAC_ENABLE_S_ADDR_EN);

out:
	if (!ret && priv->ndev)
		netif_dbg(priv, drv, priv->ndev, "Tx datapath stop done\n");

	return ret;
}

static int ftile_update_mac_addr(struct altera_eth_intf *intf, const u8 *addr)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);
	u32 chan = priv->tile_chan;
	u32 msb, lsb;
	int ret;

	ret = ftile_clear_bit(priv, HSSI_ETH_RECONFIG, chan,
			      eth_mac_ptp_csroffs(priv->eth_rate, tx_mac_conf),
			      ETH_TX_MAC_ENABLE_S_ADDR_EN);
	if (ret)
		goto out;

	lsb = ((u32)addr[2] << 24) | ((u32)addr[3] << 16) |
	      ((u32)addr[4] << 8) | addr[5];
	msb = ((addr[0] << 8) | addr[1]) & 0xffff;

	ret = ftile_csrwr32(priv, HSSI_ETH_RECONFIG, chan,
			    eth_mac_ptp_csroffs(priv->eth_rate,
						tx_mac_source_addr_lower_bytes), lsb);
	if (ret)
		goto out;

	ret = ftile_csrwr32(priv, HSSI_ETH_RECONFIG, chan,
			    eth_mac_ptp_csroffs(priv->eth_rate,
						tx_mac_source_addr_higher_bytes), msb);
	if (ret)
		goto out;

	ret = ftile_set_bit(priv, HSSI_ETH_RECONFIG, chan,
			    eth_mac_ptp_csroffs(priv->eth_rate, tx_mac_conf),
			    ETH_TX_MAC_ENABLE_S_ADDR_EN);
out:
	return ret;
}

static void ftile_update_mac_address(struct altera_eth_intf *intf)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);
	int ret;

	if (!priv->ndev) {
		dev_err(priv->dev, "netdev is not initialized\n");
		return;
	}

	ret = ftile_update_mac_addr(intf, priv->ndev->dev_addr);
	if (ret)
		netdev_err(priv->ndev, "failed to update MAC address: %d\n", ret);
}

static int ftile_config_mac_flow_ctrl(struct altera_fpga_ftile_priv *priv,
				      bool tx, bool rx, u32 flow_ctrl)
{
	u32 chan = priv->tile_chan;
	int ret;

	if (rx) {
		ret = ftile_set_bit(priv, HSSI_ETH_RECONFIG, chan,
				    eth_mac_ptp_csroffs(priv->eth_rate,
							rx_flow_control_feature_cfg),
				    ETH_RX_EN_STD_FLOW_CTRL);
	} else {
		ret = ftile_clear_bit(priv, HSSI_ETH_RECONFIG, chan,
				      eth_mac_ptp_csroffs(priv->eth_rate,
							  rx_flow_control_feature_cfg),
				      ETH_RX_EN_STD_FLOW_CTRL);
	}

	if (ret)
		goto out;

	if (tx) {
		ret = ftile_set_bit(priv, HSSI_ETH_RECONFIG, chan,
				    eth_mac_ptp_csroffs(priv->eth_rate,
							tx_flow_control_feature_cfg),
				    ETH_TX_EN_STD_FLOW_CTRL);

		if (!ret)
			ret = ftile_csrwr32(priv, HSSI_ETH_RECONFIG, chan,
					    eth_mac_ptp_csroffs(priv->eth_rate,
								pause_quanta_0),
					    priv->pause);
	} else {
		ret = ftile_clear_bit(priv, HSSI_ETH_RECONFIG, chan,
				      eth_mac_ptp_csroffs(priv->eth_rate,
							  tx_flow_control_feature_cfg),
				      ETH_TX_EN_STD_FLOW_CTRL);
	}

	if (ret)
		goto out;

	priv->flow_ctrl = flow_ctrl;

out:
	return ret;
}

static void ftile_enable_mac_flow_ctrl(struct altera_eth_intf *intf,
				       bool tx, bool rx, u32 flow_ctrl)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);
	int ret;

	ret = ftile_config_mac_flow_ctrl(priv, tx, rx, flow_ctrl);
	if (ret && priv->ndev)
		netdev_err(priv->ndev, "failed to update flow control: %d\n", ret);
}

static int ftile_convert_eth_speed_to_eth_rate(struct altera_fpga_ftile_priv *priv,
					       u32 eth_speed, u8 *eth_rate)
{
	switch (eth_speed) {
	case SPEED_10000:
	case SPEED_25000:
		*eth_rate = ALTERA_FPGA_FTILE_ETH_RATE_10G_25G;
		return 0;
	default:
		dev_err(priv->dev, "unsupported Ethernet speed %u\n", eth_speed);
		return -EINVAL;
	}
}

static int ftile_init(struct altera_eth_intf *intf)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);
	int ret;

	ret = ftile_convert_eth_speed_to_eth_rate(priv, priv->link_speed,
						  &priv->eth_rate);
	if (ret)
		goto out;

	if (!priv->ndev) {
		ret = -ENODEV;
		goto out;
	}

	ret = ftile_update_mac_addr(intf, priv->ndev->dev_addr);
	if (ret)
		goto out;

	ret = ftile_enable_mac(priv);
	if (ret)
		goto out;

	ret = ftile_config_mac_flow_ctrl(priv, !!(priv->flow_ctrl & FTILE_FLOW_TX),
					 !!(priv->flow_ctrl & FTILE_FLOW_RX),
					 priv->flow_ctrl);
out:
	return ret;
}

static int ftile_uninit(struct altera_eth_intf *intf)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);
	u32 value;
	int ret;

	ret = ftile_disable_mac(priv);
	if (ret)
		goto out;

	ret = ftile_config_mac_flow_ctrl(priv, false, false, priv->flow_ctrl);

	/* Pulse the PIO datapath reset for this HSSI port. */
	if (priv->pio_datapath_reset_base) {
		value = readl(priv->pio_datapath_reset_base);
		writel(value | BIT(priv->hssi_rel_port), priv->pio_datapath_reset_base);

		usleep_range(10, 20);

		value = readl(priv->pio_datapath_reset_base);
		writel(value & ~BIT(priv->hssi_rel_port), priv->pio_datapath_reset_base);
	}

out:
	return ret;
}

static int ftile_start(struct altera_eth_intf *intf)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);
	u32 value;

	if (priv->pio_speed_base) {
		value = readl(priv->pio_speed_base);

		if (priv->link_speed == SPEED_10000)
			value |= BIT(priv->hssi_rel_port);
		else
			value &= ~BIT(priv->hssi_rel_port);

		writel(value, priv->pio_speed_base);
	}

	return 0;
}

static void ftile_drv_set_params(struct altera_eth_intf *intf,
				 struct altera_drv_params *params)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);

	if (params->flag & ALTERA_ETH_PARAM_LINK_SPEED) {
		u8 eth_rate;

		if (!ftile_convert_eth_speed_to_eth_rate(priv, params->link_speed,
							 &eth_rate)) {
			priv->link_speed = params->link_speed;
			priv->eth_rate = eth_rate;
		}
	}

	if (params->flag & ALTERA_ETH_PARAM_FLOW_CTRL)
		priv->flow_ctrl = params->flow_ctrl;

	if (params->flag & ALTERA_ETH_PARAM_PAUSE_QUANTA)
		priv->pause = params->pause;

	if (params->flag & ALTERA_ETH_PARAM_MSG_ENABLE)
		priv->msg_enable = params->msg_enable;
}

static void ftile_drv_init(struct altera_eth_intf *intf, struct net_device *ndev,
			   struct altera_drv_params *params, bool ptp_enable __maybe_unused)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);

	priv->ndev = ndev;
	ftile_drv_set_params(intf, params);
}

static bool ftile_check_remote_fault_status(struct altera_fpga_ftile_priv *priv)
{
	bool curr_link_state = true;
	u32 rx_mac_link_fault = 0;
	int ret;

	ret = ftile_csrwr32(priv, HSSI_ETH_RECONFIG, priv->tile_chan,
			    eth_soft_csroffs(link_fault_status),
			    ETH_RX_MAC_REMOTE_FAULT | ETH_RX_MAC_LOCAL_FAULT);
	if (ret)
		return false;

	ret = ftile_csrrd32(priv, HSSI_ETH_RECONFIG, priv->tile_chan,
			    eth_soft_csroffs(link_fault_status), &rx_mac_link_fault);
	if (ret)
		return false;

	if ((rx_mac_link_fault & ETH_RX_MAC_REMOTE_FAULT) ||
	    (rx_mac_link_fault & ETH_RX_MAC_LOCAL_FAULT))
		curr_link_state = false;

	return curr_link_state;
}

static int ftile_parse_dts(struct platform_device *pdev, struct altera_eth_intf *intf)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);
	struct device_node *np;
	struct resource *pio_speed_res =
		platform_get_resource_byname(pdev, IORESOURCE_MEM, "pio_speed");
	struct resource *pio_datapath_reset_res =
		platform_get_resource_byname(pdev, IORESOURCE_MEM, "pio_datapath_reset");
	int ret = 0;

	np = pdev->dev.of_node;

	ret = of_property_read_u32(np, "altr,hssi-port", &priv->port);
	if (ret) {
		dev_err(&pdev->dev, "cannot obtain hssi port info\n");

		goto out;
	}

	ret = of_property_read_u32(np, "altr,tile-chan", &priv->tile_chan);
	if (ret) {
		dev_err(&pdev->dev, "cannot obtain tile channel info\n");

		goto out;
	}

	if (pio_speed_res || pio_datapath_reset_res) {
		ret = of_property_read_u32(np, "altr,hssi-relative-port", &priv->hssi_rel_port);
		if (ret) {
			dev_err(&pdev->dev, "PIO resources require altr,hssi-relative-port\n");
			goto out;
		}

		if (priv->hssi_rel_port > 31) {
			dev_err(&pdev->dev, "altr,hssi-relative-port out of range: %u\n",
				priv->hssi_rel_port);
			ret = -EINVAL;
			goto out;
		}
	}

	if (pio_speed_res)
		priv->pio_speed_base = devm_ioremap_resource(&pdev->dev, pio_speed_res);
	if (IS_ERR(priv->pio_speed_base)) {
		dev_err(&pdev->dev, "failed to map pio_speed register: %pe\n",
			priv->pio_speed_base);
		ret = PTR_ERR(priv->pio_speed_base);
		goto out;
	}

	if (pio_datapath_reset_res)
		priv->pio_datapath_reset_base =
			devm_ioremap_resource(&pdev->dev, pio_datapath_reset_res);
	if (IS_ERR(priv->pio_datapath_reset_base)) {
		dev_err(&pdev->dev, "failed to map pio_datapath_reset register: %pe\n",
			priv->pio_datapath_reset_base);
		ret = PTR_ERR(priv->pio_datapath_reset_base);
		goto out;
	}

out:
	return ret;
}

static bool ftile_get_link_status(struct altera_eth_intf *intf)
{
	struct altera_fpga_ftile_priv *priv = INTF_TO_FTILE(intf);

	if (priv->hssi->ops.is_link_stable)
		return priv->hssi->ops.is_link_stable(intf) &&
		       ftile_check_remote_fault_status(priv);

	return false;
}

static int ftile_hssi_driver_probe(struct platform_device *pdev)
{
	struct altera_fpga_ftile_priv *priv;
	struct platform_device *pdev_hssi = NULL;
	struct device_link *hssi_link;
	struct altera_eth_intf *intf;
	struct device_node *dev_hssi;
	int ret;

	priv = devm_kzalloc(&pdev->dev, sizeof(*priv), GFP_KERNEL);
	if (!priv) {
		ret = -ENOMEM;
		goto out;
	}

	priv->dev = &pdev->dev;
	mutex_init(&priv->csr_mutex);

	ret = ftile_parse_dts(pdev, &priv->intf);
	if (ret)
		goto out;

	dev_hssi = of_parse_phandle(pdev->dev.of_node, "altr,hssiss", 0);
	if (!dev_hssi) {
		dev_err(&pdev->dev, "Interface device not found\n");

		ret = -ENXIO;

		goto out;
	}

	if (!of_device_is_compatible(dev_hssi, "altr,hssiss-1.0")) {
		dev_err(&pdev->dev, "altr,hssiss must reference an HSSI subsystem\n");
		of_node_put(dev_hssi);
		ret = -EINVAL;

		goto out;
	}

	pdev_hssi = of_find_device_by_node(dev_hssi);
	of_node_put(dev_hssi);

	if (pdev_hssi)
		priv->hssi = dev_get_drvdata(&pdev_hssi->dev);

	if (!pdev_hssi || !priv->hssi) {
		ret = -EPROBE_DEFER;

		goto out_put_device;
	}

	if (!priv->hssi->ops.register_intf || !priv->hssi->ops.unregister_intf) {
		dev_err(&pdev->dev, "HSSI subsystem does not provide interface registration\n");
		ret = -EINVAL;
		goto out_put_device;
	}

	hssi_link = device_link_add(&pdev->dev, &pdev_hssi->dev, DL_FLAG_AUTOREMOVE_CONSUMER);
	if (!hssi_link) {
		ret = -EINVAL;
		goto out_put_device;
	}

	put_device(&pdev_hssi->dev);
	pdev_hssi = NULL;

	intf = &priv->intf;
	intf->ops.get_link_status = ftile_get_link_status;
	intf->ops.ehip_reset = ftile_ehip_reset;
	intf->ops.ehip_deassert_reset = ftile_ehip_deassert_reset;
	intf->ops.ehip_init = ftile_init;
	intf->ops.ehip_uninit = ftile_uninit;
	intf->ops.ehip_start = ftile_start;
	intf->ops.ehip_update_macaddr = ftile_update_mac_address;
	intf->ops.ehip_enable_flowctrl = ftile_enable_mac_flow_ctrl;
	intf->ops.drv_init = ftile_drv_init;
	intf->ops.set_drv_param = ftile_drv_set_params;

	ftile_ethtool_fill_params(priv, intf);
	platform_set_drvdata(pdev, intf);

	ret = priv->hssi->ops.register_intf(intf, priv->hssi, priv->port);
	if (ret) {
		platform_set_drvdata(pdev, NULL);
		device_link_del(hssi_link);

		goto out;
	}

	return 0;

out_put_device:
	if (pdev_hssi)
		put_device(&pdev_hssi->dev);
out:
	return ret;
}

static void ftile_hssi_driver_remove(struct platform_device *pdev)
{
	struct altera_eth_intf *intf = platform_get_drvdata(pdev);
	struct altera_hssiss *hssi;

	if (!intf)
		return;

	hssi = intf->priv;
	if (hssi && hssi->ops.unregister_intf)
		hssi->ops.unregister_intf(intf, hssi);

	platform_set_drvdata(pdev, NULL);
}

static const struct of_device_id ftile_ids[] = {
	{ .compatible = "altr,ftile-hssi-1.0"},
	{},
};

MODULE_DEVICE_TABLE(of, ftile_ids);

static struct platform_driver ftile_driver = {
	.probe		= ftile_hssi_driver_probe,
	.remove		= ftile_hssi_driver_remove,
	.driver		= {
		.name	= ALTERA_FPGA_FTILE_NAME,
		.suppress_bind_attrs = IS_BUILTIN(CONFIG_ALTERA_FPGA_FTILE_HSSI),
		.of_match_table = ftile_ids,
	},
};

module_platform_driver(ftile_driver);

MODULE_AUTHOR("Subhransu S. Prusty <subhransu.sekhar.prusty@altera.com>");
MODULE_DESCRIPTION("Altera Ftile HSSI SS interface driver");
MODULE_LICENSE("GPL");
