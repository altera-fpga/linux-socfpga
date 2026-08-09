/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Altera FPGA F-tile Ethernet MAC driver
 * Copyright (C) 2026 Altera Corporation. All rights reserved.
 *
 * Contributors:
 *   Preetam Narayan
 *   Subhransu S. Prusty
 *
 */

#ifndef __ALTERA_FPGA_FTILE_H__
#define __ALTERA_FPGA_FTILE_H__

#include <linux/mutex.h>

#include "../altera_eth_intf.h"

struct altera_hssiss;

enum altera_fpga_ftile_eth_rate {
	ALTERA_FPGA_FTILE_ETH_RATE_10G_25G  = 0, /* 10G / 25G */
	ALTERA_FPGA_FTILE_ETH_RATE_50G      = 1,
	ALTERA_FPGA_FTILE_ETH_RATE_40G_100G = 2,
	ALTERA_FPGA_FTILE_ETH_RATE_200G     = 3,
	ALTERA_FPGA_FTILE_ETH_RATE_400G     = 4
};

/* Flow Control defines */
#define FTILE_FLOW_RX	BIT(0)
#define FTILE_FLOW_TX	BIT(1)

#define ETH_EIO_SYS_RST						BIT(0)
#define ETH_SOFT_TX_RST						BIT(1)
#define ETH_SOFT_RX_RST						BIT(2)

#define ETH_TX_MAC_ENABLE_S_ADDR_EN				BIT(3)
#define ETH_TX_MAC_DISABLE_TXMAC				BIT(2)

#define ETH_RX_MAC_CRC_FORWARD					BIT(0)

/*
 * Ethernet Reconfiguration Interface
 * Pause and Priority - Based Flow Control
 * Bit Definitions
 *
 */

#define ETH_TX_EN_STD_FLOW_CTRL					BIT(0)

#define ETH_RX_EN_STD_FLOW_CTRL					BIT(0)

/* Link fault status bits */
#define ETH_RX_MAC_LOCAL_FAULT                                  BIT(0)
#define ETH_RX_MAC_REMOTE_FAULT                                 BIT(1)

/*
 * Ethernet Reconfiguration Interface Register Base Addresses
 * Word Offset	Register Type
 * 0x0000 - 0x00FC  F-Tile AIB Config
 * 0x0100 - 0x0FFC  Soft CSRs
 * 0x1000 - 0x1FFC  EHIP Registers (PHY, MAC, PTP), 10G/25G
 *
 */

/* F-Tile Soft CSRs : 0x0100 - 0x0FFC */
struct altera_fpga_ftile_eth_soft_csr {
	u32 gui_option;							/* 0x0100 */
	u32 qhip_scratch;						/* 0x0104 */
	u32 eth_reset;							/* 0x0108 */
	u32 eth_reset_status;						/* 0x010C */
	u32 phy_tx_pll_locked;						/* 0x0110 */
	u32 phy_eiofreq_locked;						/* 0x0114 */
	u32 pcs_status;							/* 0x0118 */
	u32 pcs_control;						/* 0x011C */
	u32 link_fault_status;						/* 0x0120 */
	u32 reserved_0124;						/* 0x0124 */
	u32 clk_tx_khz;							/* 0x0128 */
	u32 clk_rx_khz;							/* 0x012C */
	u32 clk_pll_khz;						/* 0x0130 */
	u32 clk_tx_div_khz;						/* 0x0134 */
	u32 clk_rec_div64_khz;						/* 0x0138 */
	u32 clk_rec_div_khz;						/* 0x013C */
	u32 rxmac_adapt_dropped_31_0;					/* 0x0140 */
	u32 rxmac_adapt_dropped_63_32;					/* 0x0144 */
	u32 rxmac_adapt_dropped_control;				/* 0x0148 */
	u32 reserved_014C[93];						/* 0x014C - 0x02BC */
	u32 anlt_sequencer_config;					/* 0x02C0 */
	u32 anlt_sequencer_status;					/* 0x02C4 */
	u32 reserved_02C8[14];						/* 0x02C8 - 0x02FC */
	u32 auto_neg_conf_1;						/* 0x0300 */
	u32 auto_neg_conf_2;						/* 0x0304 */
	u32 auto_neg_stat;						/* 0x0308 */
	u32 auto_neg_conf_3;						/* 0x030C */
	u32 reserved_0310;						/* 0x0310 */
	u32 auto_neg_conf_5;						/* 0x0314 */
	u32 auto_neg_conf_6;						/* 0x0318 */
	u32 auto_neg_stat_1;						/* 0x031C */
	u32 auto_neg_stat_2;						/* 0x0320 */
	u32 auto_neg_stat_3;						/* 0x0324 */
	u32 auto_neg_stat_4;						/* 0x0328 */
	u32 reserved_032C;						/* 0x032C */
	u32 auto_neg_an_channel_override;				/* 0x0330 */
	u32 reserved_0334;						/* 0x0334 */
	u32 auto_neg_const_next_page_lp_stat;				/* 0x0338 */
	u32 reserved_033C;						/* 0x033C */
	u32 link_train_conf_1;						/* 0x0340 */
	u32 link_train_conf_2;						/* 0x0344 */
	u32 link_train_stat_1;						/* 0x0348 */
	u32 reserved_034C[301];						/* 0x034C - 0x07FC */
	u32 ptp_tx_tam_adjust;						/* 0x0800 */
	u32 ptp_rx_tam_adjust;						/* 0x0804 */
	u32 reserved_0808;						/* 0x0808 */
	u32 ptp_ref_lane;						/* 0x080C */
	u32 ptp_dr_cfg;							/* 0x0810 */
	u32 ptp_tx_user_cfg_status;					/* 0x0814 */
	u32 ptp_rx_user_cfg_status;					/* 0x0818 */
	u32 ptp_uim_tam_snapshot;					/* 0x081C */
	u32 ptp_tx_uim_tam_info0;					/* 0x0820 */
	u32 ptp_tx_uim_tam_info1;					/* 0x0824 */
	u32 ptp_rx_uim_tam_info0;					/* 0x0828 */
	u32 ptp_rx_uim_tam_info1;					/* 0x082C */
	u32 ptp_status;							/* 0x0830 */
	u32 reserved_0834[3];						/* 0x0834 - 0x083C */
	u32 ptp_status2;						/* 0x0840 */
	u32 reserved_0844[43];						/* 0x0844 - 0x08EC */
	u32 ptp_tx_lane_calc_data_constdelay;				/* 0x08F0 */
	u32 ptp_rx_lane_calc_data_constdelay;				/* 0x08F4 */
	u32 reserved_08F8[2];						/* 0x08F8 - 0x08FC */
	u32 ptp_tx_lane0_calc_data_offset;				/* 0x0900 */
	u32 ptp_rx_lane0_calc_data_offset;				/* 0x0904 */
	u32 ptp_tx_lane0_calc_data_time;				/* 0x0908 */
	u32 ptp_rx_lane0_calc_data_time;				/* 0x090C */
	u32 ptp_tx_lane0_calc_data_wiredelay;				/* 0x0910 */
	u32 ptp_rx_lane0_calc_data_wiredelay;				/* 0x0914 */
	u32 reserved_0918[2];						/* 0x0918 - 0x091C */
	u32 ptp_tx_lane1_calc_data_offset;				/* 0x0920 */
	u32 ptp_rx_lane1_calc_data_offset;				/* 0x0924 */
	u32 ptp_tx_lane1_calc_data_time;				/* 0x0928 */
	u32 ptp_rx_lane1_calc_data_time;				/* 0x092C */
	u32 ptp_tx_lane1_calc_data_wiredelay;				/* 0x0930 */
	u32 ptp_rx_lane1_calc_data_wiredelay;				/* 0x0934 */
	u32 reserved_0938[2];						/* 0x0938 - 0x093C */
	u32 ptp_tx_lane2_calc_data_offset;				/* 0x0940 */
	u32 ptp_rx_lane2_calc_data_offset;				/* 0x0944 */
	u32 ptp_tx_lane2_calc_data_time;				/* 0x0948 */
	u32 ptp_rx_lane2_calc_data_time;				/* 0x094C */
	u32 ptp_tx_lane2_calc_data_wiredelay;				/* 0x0950 */
	u32 ptp_rx_lane2_calc_data_wiredelay;				/* 0x0954 */
	u32 reserved_0958[2];						/* 0x0958 - 0x095C */
	u32 ptp_tx_lane3_calc_data_offset;				/* 0x0960 */
	u32 ptp_rx_lane3_calc_data_offset;				/* 0x0964 */
	u32 ptp_tx_lane3_calc_data_time;				/* 0x0968 */
	u32 ptp_rx_lane3_calc_data_time;				/* 0x096C */
	u32 ptp_tx_lane3_calc_data_wiredelay;				/* 0x0970 */
	u32 ptp_rx_lane3_calc_data_wiredelay;				/* 0x0974 */
	u32 reserved_0978[2];						/* 0x0978 - 0x097C */
	u32 ptp_tx_lane4_calc_data_offset;				/* 0x0980 */
	u32 ptp_rx_lane4_calc_data_offset;				/* 0x0984 */
	u32 ptp_tx_lane4_calc_data_time;				/* 0x0988 */
	u32 ptp_rx_lane4_calc_data_time;				/* 0x098C */
	u32 ptp_tx_lane4_calc_data_wiredelay;				/* 0x0990 */
	u32 ptp_rx_lane4_calc_data_wiredelay;				/* 0x0994 */
	u32 reserved_0998[2];						/* 0x0998 - 0x099C */
	u32 ptp_tx_lane5_calc_data_offset;				/* 0x09A0 */
	u32 ptp_rx_lane5_calc_data_offset;				/* 0x09A4 */
	u32 ptp_tx_lane5_calc_data_time;				/* 0x09A8 */
	u32 ptp_rx_lane5_calc_data_time;				/* 0x09AC */
	u32 ptp_tx_lane5_calc_data_wiredelay;				/* 0x09B0 */
	u32 ptp_rx_lane5_calc_data_wiredelay;				/* 0x09B4 */
	u32 reserved_09B8[2];						/* 0x09B8 - 0x09BC */
	u32 ptp_tx_lane6_calc_data_offset;				/* 0x09C0 */
	u32 ptp_rx_lane6_calc_data_offset;				/* 0x09C4 */
	u32 ptp_tx_lane6_calc_data_time;				/* 0x09C8 */
	u32 ptp_rx_lane6_calc_data_time;				/* 0x09CC */
	u32 ptp_tx_lane6_calc_data_wiredelay;				/* 0x09D0 */
	u32 ptp_rx_lane6_calc_data_wiredelay;				/* 0x09D4 */
	u32 reserved_09D8[2];						/* 0x09D8 - 0x09DC */
	u32 ptp_tx_lane7_calc_data_offset;				/* 0x09E0 */
	u32 ptp_rx_lane7_calc_data_offset;				/* 0x09E4 */
	u32 ptp_tx_lane7_calc_data_time;				/* 0x09E8 */
	u32 ptp_rx_lane7_calc_data_time;				/* 0x09EC */
	u32 ptp_tx_lane7_calc_data_wiredelay;				/* 0x09F0 */
	u32 ptp_rx_lane7_calc_data_wiredelay;				/* 0x09F4 */
	u32 reserved_09F8[386];						/* 0x09F8 - 0x0FFC */
};

/*
 * EHIP PHY registers
 * 0x000 - 0x07C : PCS Config
 * 0x080 - 0x1FC : PCS Status
 *
 */
struct altera_fpga_ftile_eth_phy {
	/* 0x000 - 0x07C : PCS Config */
	u32 config_ctrl;				/* 0x000 */
	u32 reserved_004[2];				/* 0x004 - 0x008 */
	u32 ehip_reset_and_debug;			/* 0x00C */
	u32 phy_tx_pld_conf;				/* 0x010 */
	u32 phy_rx_pld_conf;				/* 0x014 */
	u32 reserved_018[12];				/* 0x018 - 0x044 */
	u32 phy_ehip_pcs_modes;				/* 0x048 */
	u32 phy_rx_pcs_conf;				/* 0x04C */
	u32 phy_tx_am_enc[4];				/* 0x050 - 0x05C */
	u32 phy_rx_am_enc[4];				/* 0x060 - 0x06C */
	u32 phy_timer_window_hiber_check;		/* 0x070 */
	u32 phy_hiber_frm_err;				/* 0x074 */
	u32 phy_pcs_err_inject;				/* 0x078 */
	u32 reserved_07C;				/* 0x07C */
	/* 0x080 - 0x1FC : PCS Status */
	u32 phy_frm_err_detect;				/* 0x080 */
	u32 phy_pcs_stat_anlt;				/* 0x084 */
	u32 phy_am_lock;				/* 0x088 */
	u32 phy_lanes_deskewed;				/* 0x08C */
	u32 phy_ber_cnt;				/* 0x090 */
	u32 phy_pcs_virtual_ln_0;			/* 0x094 */
	u32 phy_pcs_virtual_ln_1;			/* 0x098 */
	u32 phy_pcs_virtual_ln_2;			/* 0x09C */
	u32 phy_pcs_virtual_ln_3;			/* 0x0A0 */
	u32 phy_bip_cnt[20];				/* 0x0A4 - 0x0F0 */
	u32 phy_err_block_cnt;				/* 0x0F4 */
	u32 reserved_0F8;				/* 0x0F8 */
	u32 phy_deskew_dept[4];				/* 0x0FC - 0x108 */
	u32 phy_rx_pcs_test_err_cnt;			/* 0x10C */
	u32 phy_rx_bitslip_cnt;				/* 0x110 */
	u32 ptp_vl_data_lsb[20];			/* 0x114 - 0x160 */
	u32 ptp_vl_data_msb[20];			/* 0x164 - 0x1B0 */
	u32 ptp_lal;					/* 0x1B4 */
	u32 reserved_1B8[2];				/* 0x1B8 - 0x1BC */
	u32 phy_tx_pld_stat;				/* 0x1C0 */
	u32 reserved_1C4[15];				/* 0x1C4 - 0x1FC */
};

/*
 * EHIP MAC/PTP registers
 * 0x200 - 0x7FC : MAC/PTP Config
 * 0x800 - 0xFFC : MAC/PTP Statistics
 *
 */
struct altera_fpga_ftile_eth_mac_ptp {
	/* 0x200 - 0x7FC : MAC/PTP Config */
	u32 tx_mac_link_fault;				/* 0x200 */
	u32 tx_mac_ipg_col_rem;				/* 0x204 */
	u32 tx_mac_max_frm_size;			/* 0x208 */
	u32 tx_mac_conf;				/* 0x20C */
	u32 tx_mac_ehip_conf;				/* 0x210 */
	u32 tx_mac_source_addr_lower_bytes;		/* 0x214 */
	u32 tx_mac_source_addr_higher_bytes;		/* 0x218 */
	u32 rx_mac_max_frm_size;			/* 0x21C */
	u32 rx_mac_frwd_rx_crc;				/* 0x220 */
	u32 rx_mac_conf;				/* 0x224 */
	u32 rx_mac_ehip_conf;				/* 0x228 */
	u32 enable_tx_pause_ports;			/* 0x22C */
	u32 tx_pause_request;				/* 0x230 */
	u32 enable_automatic_tx_pause_retransmission;	/* 0x234 */
	u32 retransmit_holdoff_quanta;			/* 0x238 */
	u32 retransmit_pause_quanta;			/* 0x23C */
	u32 enable_tx_xoff;				/* 0x240 */
	u32 enable_uniform_holdoff;			/* 0x244 */
	u32 set_uniform_holdoff;			/* 0x248 */
	u32 flow_control_fields_lsb;			/* 0x24C */
	u32 flow_control_fields_msb;			/* 0x250 */
	u32 flow_control_frames_lsb;			/* 0x254 */
	u32 flow_control_frames_msb;			/* 0x258 */
	u32 tx_flow_control_feature_cfg;		/* 0x25C */
	u32 enable_rx_pause_frame_processing_fields;	/* 0x260 */
	u32 forward_flow_control_frames;		/* 0x264 */
	u32 rx_pause_frames_lsb;			/* 0x268 */
	u32 rx_pause_frames_msb;			/* 0x26C */
	u32 rx_flow_control_feature_cfg;		/* 0x270 */
	u32 tx_cntr_config;				/* 0x274 */
	u32 rx_cntr_config;				/* 0x278 */
	u32 reserved_27C[2];				/* 0x27C - 0x280 */
	u32 pause_quanta_0;				/* 0x284 */
	u32 pause_quanta_1;				/* 0x288 */
	u32 pause_quanta_2;				/* 0x28C */
	u32 pause_quanta_3;				/* 0x290 */
	u32 pause_quanta_4;				/* 0x294 */
	u32 pause_quanta_5;				/* 0x298 */
	u32 pause_quanta_6;				/* 0x29C */
	u32 pause_quanta_7;				/* 0x2A0 */
	u32 pfc_holdoff_quanta_0;			/* 0x2A4 */
	u32 pfc_holdoff_quanta_1;			/* 0x2A8 */
	u32 pfc_holdoff_quanta_2;			/* 0x2AC */
	u32 pfc_holdoff_quanta_3;			/* 0x2B0 */
	u32 pfc_holdoff_quanta_4;			/* 0x2B4 */
	u32 pfc_holdoff_quanta_5;			/* 0x2B8 */
	u32 pfc_holdoff_quanta_6;			/* 0x2BC */
	u32 pfc_holdoff_quanta_7;			/* 0x2C0 */
	u32 reserved_2C4[7];				/* 0x2C4 - 0x2DC */
	u32 tx_ptp_extra_latency;			/* 0x2E0 */
	u32 tx_ptp_ui;					/* 0x2E4 */
	u32 reserved_2E8;				/* 0x2E8 */
	u32 tx_ptp_phy_lane_num;			/* 0x2EC */
	u32 tx_ptp_ap_filter;				/* 0x2F0 */
	u32 tx_ptp_vl_offset[20];			/* 0x2F4 - 0x340 */
	u32 rx_ptp_extra_latency;			/* 0x344 */
	u32 rx_ptp_ui;					/* 0x348 */
	u32 reserved_34C;				/* 0x34C */
	u32 rx_ptp_phy_lane_num;			/* 0x350 */
	u32 rx_ptp_ap_filter;				/* 0x354 */
	u32 rx_ptp_vl_offset[20];			/* 0x358 - 0x3A4 */
	u32 rx_ptp_vl_to_pl[20];			/* 0x3A8 - 0x3F4 */
	u32 rx_pkt_n_ts_rx_ctr;				/* 0x3F8 */
	u32 reserved_3FC[257];				/* 0x3FC - 0x7FC */
	/* 0x800 - 0xFFC : MAC/PTP Statistics */
	u32 tx_fragments_lsb;				/* 0x800 */
	u32 reserved_804;				/* 0x804 */
	u32 tx_jabbers_lsb;				/* 0x808 */
	u32 reserved_80C;				/* 0x80C */
	u32 reserved_810;				/* 0x810 */
	u32 reserved_814;				/* 0x814 */
	u32 tx_fcserr_lsb;				/* 0x818 */
	u32 reserved_81C;				/* 0x81C */
	u32 tx_mcast_data_err_lsb;			/* 0x820 */
	u32 reserved_824;				/* 0x824 */
	u32 tx_bcast_data_err_lsb;			/* 0x828 */
	u32 reserved_82C;				/* 0x82C */
	u32 tx_ucast_data_err_lsb;			/* 0x830 */
	u32 reserved_834;				/* 0x834 */
	u32 tx_mcast_ctrl_err_lsb;			/* 0x838 */
	u32 reserved_83C;				/* 0x83C */
	u32 tx_bcast_ctrl_err_lsb;			/* 0x840 */
	u32 reserved_844;				/* 0x844 */
	u32 tx_ucast_ctrl_err_lsb;			/* 0x848 */
	u32 reserved_84C;				/* 0x84C */
	u32 tx_pause_err_lsb;				/* 0x850 */
	u32 reserved_854;				/* 0x854 */
	u32 tx_64b_lsb;					/* 0x858 */
	u32 tx_64b_msb;					/* 0x85C */
	u32 tx_65to127b_lsb;				/* 0x860 */
	u32 tx_65to127b_msb;				/* 0x864 */
	u32 tx_128to255b_lsb;				/* 0x868 */
	u32 tx_128to255b_msb;				/* 0x86C */
	u32 tx_256to511b_lsb;				/* 0x870 */
	u32 tx_256to511b_msb;				/* 0x874 */
	u32 tx_512to1023b_lsb;				/* 0x878 */
	u32 tx_512to1023b_msb;				/* 0x87C */
	u32 tx_1024to1518b_lsb;				/* 0x880 */
	u32 tx_1024to1518b_msb;				/* 0x884 */
	u32 tx_1519tomaxb_lsb;				/* 0x888 */
	u32 tx_1519tomaxb_msb;				/* 0x88C */
	u32 tx_oversize_lsb;				/* 0x890 */
	u32 reserved_894;				/* 0x894 */
	u32 tx_mcast_data_ok_lsb;			/* 0x898 */
	u32 tx_mcast_data_ok_msb;			/* 0x89C */
	u32 tx_bcast_data_ok_lsb;			/* 0x8A0 */
	u32 tx_bcast_data_ok_msb;			/* 0x8A4 */
	u32 tx_ucast_data_ok_lsb;			/* 0x8A8 */
	u32 tx_ucast_data_ok_msb;			/* 0x8AC */
	u32 tx_mcast_ctrl_ok_lsb;			/* 0x8B0 */
	u32 tx_mcast_ctrl_ok_msb;			/* 0x8B4 */
	u32 tx_bcast_ctrl_ok_lsb;			/* 0x8B8 */
	u32 tx_bcast_ctrl_ok_msb;			/* 0x8BC */
	u32 tx_ucast_ctrl_ok_lsb;			/* 0x8C0 */
	u32 tx_ucast_ctrl_ok_msb;			/* 0x8C4 */
	u32 tx_pause_lsb;				/* 0x8C8 */
	u32 tx_pause_msb;				/* 0x8CC */
	u32 tx_rnt_lsb;					/* 0x8D0 */
	u32 reserved_8D4;				/* 0x8D4 */
	u32 tx_st_lsb;					/* 0x8D8 */
	u32 tx_st_msb;					/* 0x8DC */
	u32 tx_lenerr_lsb;				/* 0x8E0 */
	u32 reserved_8E4;				/* 0x8E4 */
	u32 tx_pfc_err_lsb;				/* 0x8E8 */
	u32 reserved_8EC;				/* 0x8EC */
	u32 tx_pfc_lsb;					/* 0x8F0 */
	u32 tx_pfc_msb;					/* 0x8F4 */
	u32 tx_payload_octetsok_lsb;			/* 0x8F8 */
	u32 tx_payload_octetsok_msb;			/* 0x8FC */
	u32 tx_frame_octetsok_lsb;			/* 0x900 */
	u32 tx_frame_octetsok_msb;			/* 0x904 */
	u32 tx_malformed_ctrl_lsb;			/* 0x908 */
	u32 reserved_90C;				/* 0x90C */
	u32 tx_dropped_ctrl_lsb;			/* 0x910 */
	u32 reserved_914;				/* 0x914 */
	u32 tx_badlt_ctrl_lsb;				/* 0x918 */
	u32 reserved_91C;				/* 0x91C */
	u32 tx_total_ptp_pkts;				/* 0x920 */
	u32 tx_total_1step_ptp_pkts;			/* 0x924 */
	u32 tx_total_2step_ptp_pkts;			/* 0x928 */
	u32 tx_total_v1_ptp_pkts;			/* 0x92C */
	u32 tx_total_v2_ptp_pkts;			/* 0x930 */
	u32 rx_fragments_lsb;				/* 0x934 */
	u32 reserved_938;				/* 0x938 */
	u32 rx_jabbers_lsb;				/* 0x93C */
	u32 reserved_940;				/* 0x940 */
	u32 reserved_944;				/* 0x944 */
	u32 reserved_948;				/* 0x948 */
	u32 rx_fcserr_lsb;				/* 0x94C */
	u32 reserved_950;				/* 0x950 */
	u32 rx_mcast_data_err_lsb;			/* 0x954 */
	u32 reserved_958;				/* 0x958 */
	u32 rx_bcast_data_err_lsb;			/* 0x95C */
	u32 reserved_960;				/* 0x960 */
	u32 rx_ucast_data_err_lsb;			/* 0x964 */
	u32 reserved;					/* 0x968 */
	u32 rx_mcast_ctrl_err_lsb;			/* 0x96C */
	u32 reserved_970;				/* 0x970 */
	u32 rx_bcast_ctrl_err_lsb;			/* 0x974 */
	u32 reserved_978;				/* 0x978 */
	u32 rx_ucast_ctrl_err_lsb;			/* 0x97C */
	u32 reserved_980;				/* 0x980 */
	u32 rx_pause_err_lsb;				/* 0x984 */
	u32 reserved_988;				/* 0x988 */
	u32 rx_64b_lsb;					/* 0x98C */
	u32 rx_64b_msb;					/* 0x990 */
	u32 rx_65to127b_lsb;				/* 0x994 */
	u32 rx_65to127b_msb;				/* 0x998 */
	u32 rx_128to255b_lsb;				/* 0x99C */
	u32 rx_128to255b_msb;				/* 0x9A0 */
	u32 rx_256to511b_lsb;				/* 0x9A4 */
	u32 rx_256to511b_msb;				/* 0x9A8 */
	u32 rx_512to1023b_lsb;				/* 0x9AC */
	u32 rx_512to1023b_msb;				/* 0x9B0 */
	u32 rx_1024to1518b_lsb;				/* 0x9B4 */
	u32 rx_1024to1518b_msb;				/* 0x9B8 */
	u32 rx_1519tomaxb_lsb;				/* 0x9BC */
	u32 rx_1519tomaxb_msb;				/* 0x9C0 */
	u32 rx_oversize_lsb;				/* 0x9C4 */
	u32 reserved_9C8;				/* 0x9C8 */
	u32 rx_mcast_data_ok_lsb;			/* 0x9CC */
	u32 rx_mcast_data_ok_msb;			/* 0x9D0 */
	u32 rx_bcast_data_ok_lsb;			/* 0x9D4 */
	u32 rx_bcast_data_ok_msb;			/* 0x9D8 */
	u32 rx_ucast_data_ok_lsb;			/* 0x9DC */
	u32 rx_ucast_data_ok_msb;			/* 0x9E0 */
	u32 rx_mcast_ctrl_ok_lsb;			/* 0x9E4 */
	u32 rx_mcast_ctrl_ok_msb;			/* 0x9E8 */
	u32 rx_bcast_ctrl_ok_lsb;			/* 0x9EC */
	u32 rx_bcast_ctrl_ok_msb;			/* 0x9F0 */
	u32 rx_ucast_ctrl_ok_lsb;			/* 0x9F4 */
	u32 rx_ucast_ctrl_ok_msb;			/* 0x9F8 */
	u32 rx_pause_lsb;				/* 0x9FC */
	u32 rx_pause_msb;				/* 0xA00 */
	u32 rx_rnt_lsb;					/* 0xA04 */
	u32 reserved_A08;				/* 0xA08 */
	u32 rx_st_lsb;					/* 0xA0C */
	u32 rx_st_msb;					/* 0xA10 */
	u32 rx_lenerr_lsb;				/* 0xA14 */
	u32 reserved_A18;				/* 0xA18 */
	u32 rx_pfc_err_lsb;				/* 0xA1C */
	u32 reserved_A20;				/* 0xA20 */
	u32 rx_pfc_lsb;					/* 0xA24 */
	u32 rx_pfc_msb;					/* 0xA28 */
	u32 rx_payload_octetsok_lsb;			/* 0xA2C */
	u32 rx_payload_octetsok_msb;			/* 0xA30 */
	u32 rx_frame_octetsok_lsb;			/* 0xA34 */
	u32 rx_frame_octetsok_msb;			/* 0xA38 */
	u32 rx_malformed_lsb;				/* 0xA3C */
	u32 reserved_A40;				/* 0xA40 */
	u32 rx_dropped_lsb;				/* 0xA44 */
	u32 reserved_A48;				/* 0xA48 */
	u32 rx_badlt_lsb;				/* 0xA4C */
	u32 reserved_A50;				/* 0xA50 */
	u32 rx_total_ptp_ts;				/* 0xA54 */
	u32 tx_ptp_cf_overflow;				/* 0xA58 */
	u32 tx_ptp_tam_lo_pl_0;				/* 0xA5C */
	u32 tx_ptp_tam_med_pl_0;			/* 0xA60 */
	u32 tx_ptp_tam_hi_pl_0;				/* 0xA64 */
	u32 tx_ptp_tam_adj_pl_0;			/* 0xA68 */
	u32 tx_ptp_tam_lo_pl_1;				/* 0xA6C */
	u32 tx_ptp_tam_med_pl_1;			/* 0xA70 */
	u32 tx_ptp_tam_hi_pl_1;				/* 0xA74 */
	u32 tx_ptp_tam_adj_pl_1;			/* 0xA78 */
	u32 tx_ptp_tam_lo_pl_2;				/* 0xA7C */
	u32 tx_ptp_tam_med_pl_2;			/* 0xA80 */
	u32 tx_ptp_tam_hi_pl_2;				/* 0xA84 */
	u32 tx_ptp_tam_adj_pl_2;			/* 0xA88 */
	u32 tx_ptp_tam_lo_pl_3;				/* 0xA8C */
	u32 tx_ptp_tam_med_pl_3;			/* 0xA90 */
	u32 tx_ptp_tam_hi_pl_3;				/* 0xA94 */
	u32 tx_ptp_tam_adj_pl_3;			/* 0xA98 */
	u32 tx_ptp_tam_lo_pl_4;				/* 0xA9C */
	u32 tx_ptp_tam_med_pl_4;			/* 0xAA0 */
	u32 tx_ptp_tam_hi_pl_4;				/* 0xAA4 */
	u32 tx_ptp_tam_adj_pl_4;			/* 0xAA8 */
	u32 tx_ptp_tam_lo_pl_5;				/* 0xAAC */
	u32 tx_ptp_tam_med_pl_5;			/* 0xAB0 */
	u32 tx_ptp_tam_hi_pl_5;				/* 0xAB4 */
	u32 tx_ptp_tam_adj_pl_5;			/* 0xAB8 */
	u32 tx_ptp_tam_lo_pl_6;				/* 0xABC */
	u32 tx_ptp_tam_med_pl_6;			/* 0xAC0 */
	u32 tx_ptp_tam_hi_pl_6;				/* 0xAC4 */
	u32 tx_ptp_tam_adj_pl_6;			/* 0xAC8 */
	u32 tx_ptp_tam_lo_pl_7;				/* 0xACC */
	u32 tx_ptp_tam_med_pl_7;			/* 0xAD0 */
	u32 tx_ptp_tam_hi_pl_7;				/* 0xAD4 */
	u32 tx_ptp_tam_adj_pl_7;			/* 0xAD8 */
	u32 tx_ptp_tam_lo_pl_8;				/* 0xADC */
	u32 tx_ptp_tam_med_pl_8;			/* 0xAE0 */
	u32 tx_ptp_tam_hi_pl_8;				/* 0xAE4 */
	u32 tx_ptp_tam_adj_pl_8;			/* 0xAE8 */
	u32 tx_ptp_tam_lo_pl_9;				/* 0xAEC */
	u32 tx_ptp_tam_med_pl_9;			/* 0xAF0 */
	u32 tx_ptp_tam_hi_pl_9;				/* 0xAF4 */
	u32 tx_ptp_tam_adj_pl_9;			/* 0xAF8 */
	u32 tx_ptp_tam_lo_pl_10;			/* 0xAFC */
	u32 tx_ptp_tam_med_pl_10;			/* 0xB00 */
	u32 tx_ptp_tam_hi_pl_10;			/* 0xB04 */
	u32 tx_ptp_tam_adj_pl_10;			/* 0xB08 */
	u32 tx_ptp_tam_lo_pl_11;			/* 0xB0C */
	u32 tx_ptp_tam_med_pl_11;			/* 0xB10 */
	u32 tx_ptp_tam_hi_pl_11;			/* 0xB14 */
	u32 tx_ptp_tam_adj_pl_11;			/* 0xB18 */
	u32 tx_ptp_tam_lo_pl_12;			/* 0xB1C */
	u32 tx_ptp_tam_med_pl_12;			/* 0xB20 */
	u32 tx_ptp_tam_hi_pl_12;			/* 0xB24 */
	u32 tx_ptp_tam_adj_pl_12;			/* 0xB28 */
	u32 tx_ptp_tam_lo_pl_13;			/* 0xB2C */
	u32 tx_ptp_tam_med_pl_13;			/* 0xB30 */
	u32 tx_ptp_tam_hi_pl_13;			/* 0xB34 */
	u32 tx_ptp_tam_adj_pl_13;			/* 0xB38 */
	u32 tx_ptp_tam_lo_pl_14;			/* 0xB3C */
	u32 tx_ptp_tam_med_pl_14;			/* 0xB40 */
	u32 tx_ptp_tam_hi_pl_14;			/* 0xB44 */
	u32 tx_ptp_tam_adj_pl_14;			/* 0xB48 */
	u32 tx_ptp_tam_lo_pl_15;			/* 0xB4C */
	u32 tx_ptp_tam_med_pl_15;			/* 0xB50 */
	u32 tx_ptp_tam_hi_pl_15;			/* 0xB54 */
	u32 tx_ptp_tam_adj_pl_15;			/* 0xB58 */
	u32 tx_ts_ss_lo;				/* 0xB5C */
	u32 tx_ts_ss_mid;				/* 0xB60 */
	u32 tx_ts_ss_hi;				/* 0xB64 */
	u32 reserved_B68;				/* 0xB68 */
	u32 rx_ptp_tam_lo_pl_0;				/* 0xB6C */
	u32 rx_ptp_tam_med_pl_0;			/* 0xB70 */
	u32 rx_ptp_tam_hi_pl_0;				/* 0xB74 */
	u32 rx_ptp_tam_adj_pl_0;			/* 0xB78 */
	u32 rx_ptp_tam_lo_pl_1;				/* 0xB7C */
	u32 rx_ptp_tam_med_pl_1;			/* 0xB80 */
	u32 rx_ptp_tam_hi_pl_1;				/* 0xB84 */
	u32 rx_ptp_tam_adj_pl_1;			/* 0xB88 */
	u32 rx_ptp_tam_lo_pl_2;				/* 0xB8C */
	u32 rx_ptp_tam_med_pl_2;			/* 0xB90 */
	u32 rx_ptp_tam_hi_pl_2;				/* 0xB94 */
	u32 rx_ptp_tam_adj_pl_2;			/* 0xB98 */
	u32 rx_ptp_tam_lo_pl_3;				/* 0xB9C */
	u32 rx_ptp_tam_med_pl_3;			/* 0xBA0 */
	u32 rx_ptp_tam_hi_pl_3;				/* 0xBA4 */
	u32 rx_ptp_tam_adj_pl_3;			/* 0xBA8 */
	u32 rx_ptp_tam_lo_pl_4;				/* 0xBAC */
	u32 rx_ptp_tam_med_pl_4;			/* 0xBB0 */
	u32 rx_ptp_tam_hi_pl_4;				/* 0xBB4 */
	u32 rx_ptp_tam_adj_pl_4;			/* 0xBB8 */
	u32 rx_ptp_tam_lo_pl_5;				/* 0xBBC */
	u32 rx_ptp_tam_med_pl_5;			/* 0xBC0 */
	u32 rx_ptp_tam_hi_pl_5;				/* 0xBC4 */
	u32 rx_ptp_tam_adj_pl_5;			/* 0xBC8 */
	u32 rx_ptp_tam_lo_pl_6;				/* 0xBCC */
	u32 rx_ptp_tam_med_pl_6;			/* 0xBD0 */
	u32 rx_ptp_tam_hi_pl_6;				/* 0xBD4 */
	u32 rx_ptp_tam_adj_pl_6;			/* 0xBD8 */
	u32 rx_ptp_tam_lo_pl_7;				/* 0xBDC */
	u32 rx_ptp_tam_med_pl_7;			/* 0xBE0 */
	u32 rx_ptp_tam_hi_pl_7;				/* 0xBE4 */
	u32 rx_ptp_tam_adj_pl_7;			/* 0xBE8 */
	u32 rx_ptp_tam_lo_pl_8;				/* 0xBEC */
	u32 rx_ptp_tam_med_pl_8;			/* 0xBF0 */
	u32 rx_ptp_tam_hi_pl_8;				/* 0xBF4 */
	u32 rx_ptp_tam_adj_pl_8;			/* 0xBF8 */
	u32 rx_ptp_tam_lo_pl_9;				/* 0xBFC */
	u32 rx_ptp_tam_med_pl_9;			/* 0xC00 */
	u32 rx_ptp_tam_hi_pl_9;				/* 0xC04 */
	u32 rx_ptp_tam_adj_pl_9;			/* 0xC08 */
	u32 rx_ptp_tam_lo_pl_10;			/* 0xC0C */
	u32 rx_ptp_tam_med_pl_10;			/* 0xC10 */
	u32 rx_ptp_tam_hi_pl_10;			/* 0xC14 */
	u32 rx_ptp_tam_adj_pl_10;			/* 0xC18 */
	u32 rx_ptp_tam_lo_pl_11;			/* 0xC1C */
	u32 rx_ptp_tam_med_pl_11;			/* 0xC20 */
	u32 rx_ptp_tam_hi_pl_11;			/* 0xC24 */
	u32 rx_ptp_tam_adj_pl_11;			/* 0xC28 */
	u32 rx_ptp_tam_lo_pl_12;			/* 0xC2C */
	u32 rx_ptp_tam_med_pl_12;			/* 0xC30 */
	u32 rx_ptp_tam_hi_pl_12;			/* 0xC34 */
	u32 rx_ptp_tam_adj_pl_12;			/* 0xC38 */
	u32 rx_ptp_tam_lo_pl_13;			/* 0xC3C */
	u32 rx_ptp_tam_med_pl_13;			/* 0xC40 */
	u32 rx_ptp_tam_hi_pl_13;			/* 0xC44 */
	u32 rx_ptp_tam_adj_pl_13;			/* 0xC48 */
	u32 rx_ptp_tam_lo_pl_14;			/* 0xC4C */
	u32 rx_ptp_tam_med_pl_14;			/* 0xC50 */
	u32 rx_ptp_tam_hi_pl_14;			/* 0xC54 */
	u32 rx_ptp_tam_adj_pl_14;			/* 0xC58 */
	u32 rx_ptp_tam_lo_pl_15;			/* 0xC5C */
	u32 rx_ptp_tam_med_pl_15;			/* 0xC60 */
	u32 rx_ptp_tam_hi_pl_15;			/* 0xC64 */
	u32 rx_ptp_tam_adj_pl_15;			/* 0xC68 */
	u32 rx_ts_ss_lo;				/* 0xC6C */
	u32 rx_ts_ss_mid;				/* 0xC70 */
	u32 rx_ts_ss_hi;				/* 0xC74 */
	u32 reserved_C78[226];				/* 0xC78 - 0xFFC */
};

/*
 * F-Tile EHIP registers for 10G/25G start at offset 0x1000.
 */
struct altera_fpga_ftile_eth_ehip {
	struct altera_fpga_ftile_eth_phy     phy;			/* 0x000 - 0x1FC */
	struct altera_fpga_ftile_eth_mac_ptp mac_ptp;			/* 0x200 - 0xFFC */
};

struct altera_fpga_ftile_ethernet {
	u32 reserved_0000[256 / 4];					/* 0x0000 - 0x00FC */
	struct altera_fpga_ftile_eth_soft_csr   soft_csr;		/* 0x0100 - 0x0FFC */
	struct altera_fpga_ftile_eth_ehip       ehip[5];			/* 0x1000-0x5FFC */
};

#define eth_soft_csroffs(a) \
	(offsetof(struct altera_fpga_ftile_ethernet, soft_csr.a))
#define eth_mac_ptp_csroffs(s, a)					\
	((offsetof(struct altera_fpga_ftile_ethernet, ehip[s].mac_ptp.a)) & 0xffff)

struct altera_fpga_ftile_priv {
	struct altera_eth_intf intf;
	struct net_device *ndev;
	struct device *dev;
	struct altera_hssiss *hssi;
	u32 port;
	u32 tile_chan;
	u32 hssi_rel_port;

	/* Driver params */
	u32 link_speed;
	u32 flow_ctrl;
	u32 pause;
	u32 msg_enable;
	u8  eth_rate;
	struct mutex csr_mutex; /* Serializes CSR read-modify-write sequences. */
	void __iomem *pio_speed_base;
	void __iomem *pio_datapath_reset_base;
};

#define INTF_TO_FTILE(_intf) container_of((_intf), struct altera_fpga_ftile_priv, intf)

void ftile_ethtool_fill_params(struct altera_fpga_ftile_priv *priv,
			       struct altera_eth_intf *intf);

#endif /* __ALTERA_FPGA_FTILE_H__ */
