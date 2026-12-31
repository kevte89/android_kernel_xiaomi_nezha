// SPDX-License-Identifier: GPL-2.0
/* Nezha OS4.0.5.0 VACC2 sample policy, separated from FG work ownership. */
#include <linux/bug.h>
#include <linux/minmax.h>
#include <linux/string.h>

#include "mca_vacc2.h"

static void mca_vacc2_reset_measurement(struct mca_vacc2_state *state)
{
	state->calculating = false;
	state->first_cv = false;
	state->nr_samples = 0;
	memset(state->samples, 0, sizeof(state->samples));
}

enum mca_vacc2_action
mca_vacc2_step(struct mca_vacc2_state *state,
	      const struct mca_vacc2_observation *observation,
	      int *vacc_mv, unsigned int *delay_ms)
{
	int delta, result;

	*delay_ms = 0;
	if (state->done) {
		mca_vacc2_reset_measurement(state);
		return MCA_VACC2_STOP;
	}

	if (observation->vacc_calculating) {
		*delay_ms = 5000;
		return MCA_VACC2_REQUEUE;
	}

	if (!observation->constant_voltage) {
		mca_vacc2_reset_measurement(state);
		*delay_ms = 5000;
		return MCA_VACC2_REQUEUE;
	}

	state->calculating = true;
	if (!state->first_cv) {
		state->first_cv = true;
		*delay_ms = 3000;
		return MCA_VACC2_REQUEUE;
	}

	if (observation->fg_update_result) {
		mca_vacc2_reset_measurement(state);
		return MCA_VACC2_STOP;
	}

	/* Keep the original three-sample bounds check and clamp ordering. */
	if (WARN_ON_ONCE(state->nr_samples >= MCA_VACC2_SAMPLES)) {
		mca_vacc2_reset_measurement(state);
		return MCA_VACC2_STOP;
	}

	delta = observation->term_voltage_mv - observation->batt_voltage_mv;
	if (delta >= observation->maximum_delta_mv)
		result = observation->maximum_delta_mv;
	else
		result = max(delta, observation->minimum_delta_mv);

	state->samples[state->nr_samples++] = result;
	if (state->nr_samples < MCA_VACC2_SAMPLES) {
		*delay_ms = 1000;
		return MCA_VACC2_REQUEUE;
	}

	result = min(state->samples[0], state->samples[1]);
	result = min(result, state->samples[2]);
	*vacc_mv = max(*vacc_mv, result);
	state->done = true;
	mca_vacc2_reset_measurement(state);
	return MCA_VACC2_RERUN_FV;
}
