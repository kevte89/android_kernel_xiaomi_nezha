/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MCA_COMMON_NEZHA_EVENT_H_
#define _MCA_COMMON_NEZHA_EVENT_H_

/* OS4.0.5.0 Nezha battery notifications; distinct from the XRING IDs. */
enum mca_nezha_hw_event {
	MCA_NEZHA_BATTERY_STS_CHANGE = 0x13,
	MCA_NEZHA_BATTERY_FAKE_POWER = 0x14,
	MCA_NEZHA_VBAT_OVP_CHANGE = 0x2d,
	MCA_NEZHA_IBAT_OCP_CHANGE = 0x2e,
};

#endif
