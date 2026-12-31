/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MCA_NEZHA_VACC_OWNER_H_
#define _MCA_NEZHA_VACC_OWNER_H_

#include <linux/mutex.h>
#include <linux/workqueue.h>

#include "mca_vacc1.h"
#include "mca_vacc2.h"

struct mca_votable;

/* Private source-owned state, not an overlay of a vendor allocation. */
struct mca_nezha_fg_vacc {
	struct mutex event_lock;
	struct mutex worker_lock;
	struct mutex fastcharge_lock;
	struct delayed_work vacc_work;
	struct delayed_work vacc2_work;
	struct mca_vacc1_state one;
	struct mca_vacc2_state two;
	struct mca_votable *vterm_voter;
	struct mca_votable *iterm_voter;
	struct mca_votable *input_suspend_voter;
	bool enabled;
	bool attached;
	bool usb_present;
	bool wireless_present;
	bool vacc_busy;
	bool vacc2_busy;
	bool fastcharge_requested;
	bool fastcharge_blocked;
	bool hardware_touched;
	int value_mv;
	int minimum_delta_mv;
	int maximum_delta_mv;
	int minimum_battery_mv;
	int saved_recharge_threshold_mv;
};

#endif
