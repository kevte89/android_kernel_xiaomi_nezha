/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MCA_NEZHA_VACC1_H_
#define _MCA_NEZHA_VACC1_H_

#include <linux/types.h>

#define MCA_VACC1_SAMPLES 3

struct mca_vacc1_state {
	bool calculating;
	bool entered_calibration;
	bool first_current_check;
	unsigned int voltage_checks;
	unsigned int adjustments;
	unsigned int nr_samples;
	int samples[MCA_VACC1_SAMPLES];
	int calibration_fv_mv;
	int phase;
};

/* Internal policy inputs. No field is a substitute for an OEM callback. */
struct mca_vacc1_observation {
	bool mode_eligible;
	int fastcharge_result;
	int fg_update_result;
	int charger_status;
	int jeita_fv_mv;
	int effective_iterm_ma;
	int battery_current_ua;
	int battery_voltage_mv;
	int minimum_battery_voltage_mv;
	int minimum_delta_mv;
	int maximum_delta_mv;
};

enum mca_vacc1_action {
	MCA_VACC1_RESET,
	MCA_VACC1_WAIT,
	MCA_VACC1_ENTER_CALIBRATION,
	MCA_VACC1_ADJUST_FV,
};

struct mca_vacc1_result {
	enum mca_vacc1_action action;
	unsigned int delay_ms;
	bool input_suspend_override;
	bool rerun_pmic;
	bool reset_after_action;
	int calibration_fv_mv;
	int recharge_threshold_mv;
};

struct mca_vacc1_result
mca_vacc1_step(struct mca_vacc1_state *state,
	      const struct mca_vacc1_observation *observation, int *vacc_mv);

#endif
