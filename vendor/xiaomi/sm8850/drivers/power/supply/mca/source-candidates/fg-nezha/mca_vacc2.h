/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MCA_NEZHA_VACC2_H_
#define _MCA_NEZHA_VACC2_H_

#include <linux/types.h>

#define MCA_VACC2_SAMPLES 3

struct mca_vacc2_state {
	bool done;
	bool calculating;
	bool first_cv;
	unsigned int nr_samples;
	int samples[MCA_VACC2_SAMPLES];
};

/* Internal FG policy result; this is not an exported MCA callback contract. */
enum mca_vacc2_action {
	MCA_VACC2_STOP,
	MCA_VACC2_REQUEUE,
	MCA_VACC2_RERUN_FV,
};

struct mca_vacc2_observation {
	bool vacc_calculating;
	bool constant_voltage;
	int fg_update_result;
	int term_voltage_mv;
	int batt_voltage_mv;
	int minimum_delta_mv;
	int maximum_delta_mv;
};

enum mca_vacc2_action
mca_vacc2_step(struct mca_vacc2_state *state,
	      const struct mca_vacc2_observation *observation,
	      int *vacc_mv, unsigned int *delay_ms);

#endif
