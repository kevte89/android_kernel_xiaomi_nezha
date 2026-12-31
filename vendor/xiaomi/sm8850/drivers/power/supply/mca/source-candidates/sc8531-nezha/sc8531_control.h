/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _NEZHA_SC8531_CONTROL_H_
#define _NEZHA_SC8531_CONTROL_H_

#include <linux/device.h>
#include <linux/of.h>
#include <linux/pm_wakeup.h>

#include "sc8531_io.h"

struct sc8531_limits {
	u32 bat_ovp_mv;
	u32 bus_ovp_mv[2];
	u32 bus_ocp_ma[2];
	u32 usb_ovp_mv[2];
	u32 vbus2out_ovp_mv;
	u32 role;
	bool support_wls;
};

struct sc8531_control {
	struct sc8531_io io;
	struct mutex lock;
	struct sc8531_limits limits;
	struct wakeup_source *reverse_ws;
	bool configured;
	bool resume_ready;
	bool gate_requested;
	bool reverse_awake;
	bool wls_inserted;
};

void sc8531_control_init(struct sc8531_control *sc,
			struct i2c_client *client);
int sc8531_control_parse_dt(struct sc8531_control *sc,
			    struct device_node *node);
int sc8531_control_set_mode(struct sc8531_control *sc, unsigned int mode);
int sc8531_control_get_mode(struct sc8531_control *sc, int *mode);
int sc8531_control_enable_charge(struct sc8531_control *sc, bool enable);
int sc8531_control_get_charge(struct sc8531_control *sc, bool *enabled);
int sc8531_control_enable_adc(struct sc8531_control *sc, bool enable);
int sc8531_control_enable_busucp(struct sc8531_control *sc, bool enable);
int sc8531_control_enable_acdrv_manual(struct sc8531_control *sc, bool enable);
int sc8531_control_enable_gate(struct sc8531_control *sc, bool enable);
int sc8531_control_vote_gate(struct sc8531_control *sc, unsigned int voter,
			     bool enable);
int sc8531_control_get_gate(struct sc8531_control *sc, bool *enabled);
int sc8531_control_get_int_stat(struct sc8531_control *sc, int channel,
				bool *asserted);
int sc8531_control_device_init(struct sc8531_control *sc);
int sc8531_control_reverse(struct sc8531_control *sc, bool enable);
int sc8531_control_manual_reverse(struct sc8531_control *sc, bool enable);
void sc8531_control_release_wakeup(struct sc8531_control *sc);

#endif
