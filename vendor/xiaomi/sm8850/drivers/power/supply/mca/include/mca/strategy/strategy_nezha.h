/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MCA_STRATEGY_NEZHA_H_
#define _MCA_STRATEGY_NEZHA_H_

/* Provider-local requests in the OS4.0.5.0 buck strategy contract. */
enum mca_nezha_buck_status {
	MCA_NEZHA_BUCK_REAL_TYPE = 18,
	MCA_NEZHA_BUCK_SUPPORT_PPS_100W = 19,
};

enum mca_nezha_pps_policy {
	MCA_NEZHA_PPS_DISABLED = 0,
	MCA_NEZHA_PPS_COUNTRY_ZERO,
	MCA_NEZHA_PPS_COUNTRY_NONZERO,
	MCA_NEZHA_PPS_ALL_COUNTRIES,
};

bool strategy_buckchg_is_support_pps_100w(void);

#endif
