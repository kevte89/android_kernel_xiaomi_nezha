// SPDX-License-Identifier: GPL-2.0
/* Nezha OS4.0.5.0 VACC1 policy; controller operations stay with the FG owner. */
#include <linux/bug.h>
#include <linux/minmax.h>
#include <linux/string.h>

#include "mca_vacc1.h"

static void mca_vacc1_reset(struct mca_vacc1_state *state)
{
	state->entered_calibration = false;
	state->first_current_check = false;
	state->voltage_checks = 0;
	state->adjustments = 0;
	state->nr_samples = 0;
	state->calibration_fv_mv = 0;
	state->calculating = false;
	memset(state->samples, 0, sizeof(state->samples));
}

static void mca_vacc1_end_phase(struct mca_vacc1_state *state)
{
	if (state->phase == 1)
		state->phase = 2;
	else if (state->phase == 2)
		state->phase = 0;
}

static void mca_vacc1_adjust_fv(struct mca_vacc1_state *state,
			      const struct mca_vacc1_observation *observation,
			      struct mca_vacc1_result *result, int step_mv)
{
	state->adjustments++;
	state->calibration_fv_mv = min(state->calibration_fv_mv + step_mv,
				      observation->jeita_fv_mv - 10);
	result->calibration_fv_mv = state->calibration_fv_mv;
	result->rerun_pmic = true;
	result->action = MCA_VACC1_ADJUST_FV;
}

struct mca_vacc1_result
mca_vacc1_step(struct mca_vacc1_state *state,
	      const struct mca_vacc1_observation *observation, int *vacc_mv)
{
	struct mca_vacc1_result result = { .action = MCA_VACC1_RESET };
	int status = observation->charger_status;
	int delta, sample;

	if (!state->calculating || !observation->mode_eligible ||
	    observation->fastcharge_result < 0 || observation->fg_update_result)
		goto reset_zero;

	result.action = MCA_VACC1_WAIT;
	result.delay_ms = 1000;

	if (!state->entered_calibration) {
		if (observation->battery_voltage_mv >= observation->jeita_fv_mv - 10)
			goto reset_zero;

		result.input_suspend_override = true;
		if (observation->battery_voltage_mv <
		    observation->minimum_battery_voltage_mv) {
			mca_vacc1_end_phase(state);
			goto reset_zero;
		}

		if (++state->voltage_checks < 4)
			return result;

		state->voltage_checks = 0;
		state->entered_calibration = true;
		state->calibration_fv_mv = observation->battery_voltage_mv - 20;
		result.action = MCA_VACC1_ENTER_CALIBRATION;
		result.input_suspend_override = false;
		result.calibration_fv_mv = state->calibration_fv_mv;
		result.recharge_threshold_mv = observation->battery_voltage_mv - 100;
		return result;
	}

	/* Status values and FV steps are observed in the original FG worker. */
	if (status >= 5 && status <= 7) {
		state->nr_samples = 0;
		mca_vacc1_adjust_fv(state, observation, &result, 10);
	} else if (status == 3 || status == 4) {
		if (-observation->battery_current_ua / 1000 <=
		    observation->effective_iterm_ma) {
			mca_vacc1_adjust_fv(state, observation, &result, 10);
		} else if (!state->first_current_check) {
			state->first_current_check = true;
			result.delay_ms = 3000;
		} else if (status == 3) {
			mca_vacc1_adjust_fv(state, observation, &result, -5);
			result.delay_ms = 3000;
		} else {
			if (WARN_ON_ONCE(state->nr_samples >= MCA_VACC1_SAMPLES))
				goto reset_zero;
			delta = state->calibration_fv_mv - observation->battery_voltage_mv;
			if (delta >= observation->maximum_delta_mv)
				sample = observation->maximum_delta_mv;
			else
				sample = max(delta, observation->minimum_delta_mv);
			state->samples[state->nr_samples++] = sample;
		}
	}

	if (state->nr_samples >= MCA_VACC1_SAMPLES) {
		*vacc_mv = min(state->samples[0], state->samples[1]);
		*vacc_mv = min(*vacc_mv, state->samples[2]);
		state->phase = 0;
		goto reset;
	}

	if (state->adjustments >= 15) {
		mca_vacc1_end_phase(state);
		if (result.action == MCA_VACC1_ADJUST_FV) {
			*vacc_mv = 0;
			mca_vacc1_reset(state);
			result.reset_after_action = true;
			return result;
		}
		goto reset_zero;
	}
	return result;

reset_zero:
	*vacc_mv = 0;
reset:
	mca_vacc1_reset(state);
	result.action = MCA_VACC1_RESET;
	result.delay_ms = 0;
	result.input_suspend_override = false;
	result.rerun_pmic = false;
	return result;
}
