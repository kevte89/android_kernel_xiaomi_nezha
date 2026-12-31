/* SPDX-License-Identifier: GPL-2.0 */
/* Included by the FG owner after its measurement and fastcharge helpers. */

static int strategy_fg_vacc_resolve_voters(struct strategy_fg *fg)
{
	struct mca_nezha_fg_vacc *vacc = &fg->vacc;

	vacc->vterm_voter = mca_find_votable("term_volt");
	vacc->iterm_voter = mca_find_votable("term_curr");
	vacc->input_suspend_voter = mca_find_votable("input_suspend");
	if (!vacc->vterm_voter || !vacc->iterm_voter ||
	    !vacc->input_suspend_voter)
		return -ENODEV;
	return 0;
}

/* Must not change fastcharge_requested, which belongs to the caller. */
static int strategy_fg_vacc_fastcharge(struct strategy_fg *fg, bool block)
{
	struct mca_nezha_fg_vacc *vacc = &fg->vacc;
	bool enable;
	int ret, slave_ret;

	mutex_lock(&vacc->fastcharge_lock);
	vacc->fastcharge_blocked = block;
	enable = !block && vacc->fastcharge_requested;
	ret = platform_fg_ops_set_fastcharge(FG_IC_MASTER, enable);
	if (fg->cfg.fg_type > MCA_FG_TYPE_SINGLE_NUM_MAX) {
		slave_ret = platform_fg_ops_set_fastcharge(FG_IC_SLAVE, enable);
		if (!ret)
			ret = slave_ret;
	}
	mutex_unlock(&vacc->fastcharge_lock);
	return ret;
}

static void strategy_fg_vacc_check_error(struct strategy_fg *fg, int ret,
				       const char *operation)
{
	if (ret)
		dev_err(fg->dev, "VACC %s failed: %d\n", operation, ret);
}

/* worker_lock is held; callbacks may re-enter the FG status getters. */
static void strategy_fg_vacc_reset(struct strategy_fg *fg)
{
	struct mca_nezha_fg_vacc *vacc = &fg->vacc;
	int phase = vacc->one.phase;
	int ret;

	memset(&vacc->one, 0, sizeof(vacc->one));
	vacc->one.phase = phase;
	if (vacc->hardware_touched) {
		/* The original writes zero only when the saved threshold is zero. */
		if (!vacc->saved_recharge_threshold_mv) {
			ret = platform_class_buckchg_ops_set_hw_rechg_threshold(
				MAIN_BUCK_CHARGER, 0);
			strategy_fg_vacc_check_error(fg, ret, "reset recharge");
		}
		ret = platform_class_buckchg_ops_set_usb_aicl_start_at_max(
			MAIN_BUCK_CHARGER, false);
		strategy_fg_vacc_check_error(fg, ret, "reset AICL");
	}
	if (vacc->hardware_touched || READ_ONCE(vacc->fastcharge_blocked)) {
		if (fg->fg_init_flag) {
			ret = strategy_fg_vacc_fastcharge(fg, false);
			strategy_fg_vacc_check_error(fg, ret, "restore fastcharge");
		} else {
			mutex_lock(&vacc->fastcharge_lock);
			vacc->fastcharge_blocked = false;
			mutex_unlock(&vacc->fastcharge_lock);
		}
	}
	if (vacc->hardware_touched) {
		ret = mca_vote_override(vacc->vterm_voter, "cal_vacc", false, 0);
		strategy_fg_vacc_check_error(fg, ret, "release FV");
		ret = mca_vote_override(vacc->input_suspend_voter, "cal_vacc",
					false, 0);
		strategy_fg_vacc_check_error(fg, ret, "release input suspend");
	}
	vacc->hardware_touched = false;
	WRITE_ONCE(vacc->vacc_busy, false);
}

static void strategy_fg_vacc_work(struct work_struct *work)
{
	struct strategy_fg *fg = container_of(work, struct strategy_fg,
					     vacc.vacc_work.work);
	struct mca_nezha_fg_vacc *vacc = &fg->vacc;
	struct mca_vacc1_observation observation = {};
	struct mca_vacc1_result result;
	int real_type, ret, value_mv;

	mutex_lock(&vacc->worker_lock);
	if (!READ_ONCE(vacc->attached) || !vacc->one.calculating)
		goto stop;
	ret = strategy_fg_vacc_resolve_voters(fg);
	if (ret)
		goto error;
	observation.jeita_fv_mv = mca_get_client_vote(vacc->vterm_voter, "jeita");
	observation.effective_iterm_ma = mca_get_effective_result(vacc->iterm_voter);
	if (observation.jeita_fv_mv <= 0 || observation.effective_iterm_ma < 0) {
		ret = -EINVAL;
		goto error;
	}
	ret = mca_strategy_func_get_status(STRATEGY_FUNC_TYPE_BUCK_CHARGE,
					 MCA_NEZHA_BUCK_REAL_TYPE, &real_type);
	if (ret)
		goto error;
	observation.mode_eligible = real_type == XM_CHARGER_TYPE_PD ||
				    real_type == XM_CHARGER_TYPE_PD_VERIFY ||
				    real_type == XM_CHARGER_TYPE_PPS;
	if (!observation.mode_eligible)
		goto stop;
	vacc->hardware_touched = true;
	ret = strategy_fg_vacc_fastcharge(fg, true);
	if (ret)
		goto error;
	ret = mca_strategy_update_fg_info(fg);
	if (ret)
		goto error;
	observation.battery_voltage_mv = fg->batt_voltage;
	observation.battery_current_ua = fg->batt_current;
	observation.minimum_battery_voltage_mv = vacc->minimum_battery_mv;
	observation.minimum_delta_mv = vacc->minimum_delta_mv;
	observation.maximum_delta_mv = vacc->maximum_delta_mv;
	if (vacc->one.entered_calibration) {
		ret = platform_class_buckchg_ops_get_chg_status(MAIN_BUCK_CHARGER,
							     &observation.charger_status);
		if (ret)
			goto error;
	}
	value_mv = READ_ONCE(vacc->value_mv);
	result = mca_vacc1_step(&vacc->one, &observation, &value_mv);
	WRITE_ONCE(vacc->value_mv, value_mv);
	if (result.action == MCA_VACC1_RESET)
		goto reset;

	if (result.input_suspend_override) {
		ret = mca_vote_override(vacc->input_suspend_voter, "cal_vacc",
					true, 1);
		if (ret)
			goto error;
	}
	if (result.action == MCA_VACC1_ENTER_CALIBRATION) {
		ret = platform_class_buckchg_ops_get_hw_rechg_threshold(
			MAIN_BUCK_CHARGER, &vacc->saved_recharge_threshold_mv);
		if (ret)
			goto error;
		ret = platform_class_buckchg_ops_set_hw_rechg_threshold(
			MAIN_BUCK_CHARGER, result.recharge_threshold_mv);
		if (ret)
			goto error;
		ret = platform_class_buckchg_ops_set_usb_aicl_start_at_max(
			MAIN_BUCK_CHARGER, true);
		if (ret)
			goto error;
		ret = mca_vote_override(vacc->vterm_voter, "cal_vacc", true,
					result.calibration_fv_mv);
		if (ret)
			goto error;
		ret = mca_vote_override(vacc->input_suspend_voter, "cal_vacc",
					false, 0);
		if (ret)
			goto error;
		ret = platform_class_buckchg_ops_set_restart_aicl(
			MAIN_BUCK_CHARGER, true);
		if (ret)
			goto error;
	} else if (result.action == MCA_VACC1_ADJUST_FV) {
		/* The native adjustment helper re-reads the JEITA vote. */
		ret = mca_get_client_vote(vacc->vterm_voter, "jeita");
		if (ret <= 0) {
			ret = -EINVAL;
			goto error;
		}
		vacc->one.calibration_fv_mv = min(result.calibration_fv_mv, ret - 10);
		ret = mca_vote_override(vacc->vterm_voter, "cal_vacc", true,
					vacc->one.calibration_fv_mv);
		if (ret)
			goto error;
		ret = platform_class_buckchg_ops_set_rerun_pmic(MAIN_BUCK_CHARGER);
		if (ret)
			goto error;
		msleep(200);
	}
	if (result.reset_after_action)
		goto reset;
	if (READ_ONCE(vacc->attached))
		schedule_delayed_work(&vacc->vacc_work,
				      msecs_to_jiffies(result.delay_ms));
	mutex_unlock(&vacc->worker_lock);
	return;

error:
	strategy_fg_vacc_check_error(fg, ret, "calibration");
stop:
	WRITE_ONCE(vacc->value_mv, 0);
reset:
	strategy_fg_vacc_reset(fg);
	mutex_unlock(&vacc->worker_lock);
}

static void strategy_fg_vacc2_work(struct work_struct *work)
{
	struct strategy_fg *fg = container_of(work, struct strategy_fg,
					     vacc.vacc2_work.work);
	struct mca_nezha_fg_vacc *vacc = &fg->vacc;
	struct mca_vacc2_observation observation = {};
	enum mca_vacc2_action action;
	unsigned int delay_ms;
	int status = 0, term_voltage, measured_term_voltage, ret, value_mv;

	mutex_lock(&vacc->worker_lock);
	if (!READ_ONCE(vacc->attached))
		goto stop;
	ret = strategy_fg_vacc_resolve_voters(fg);
	if (ret)
		goto error;
	term_voltage = mca_get_effective_result(vacc->vterm_voter);
	if (term_voltage <= 0) {
		ret = -EINVAL;
		goto error;
	}
	observation.vacc_calculating = vacc->one.calculating;
	if (!vacc->two.done && !observation.vacc_calculating) {
		ret = platform_class_buckchg_ops_get_chg_status(MAIN_BUCK_CHARGER,
							     &status);
		if (ret)
			goto error;
		observation.constant_voltage = status == 4;
		if (observation.constant_voltage && vacc->two.first_cv) {
			observation.fg_update_result = mca_strategy_update_fg_info(fg);
			if (!observation.fg_update_result) {
				ret = platform_class_buckchg_ops_get_term_volt(
					MAIN_BUCK_CHARGER, &measured_term_voltage);
				if (!ret)
					term_voltage = measured_term_voltage;
			}
		}
	}
	observation.term_voltage_mv = term_voltage;
	observation.batt_voltage_mv = fg->batt_voltage;
	observation.minimum_delta_mv = vacc->minimum_delta_mv;
	observation.maximum_delta_mv = vacc->maximum_delta_mv;
	value_mv = READ_ONCE(vacc->value_mv);
	action = mca_vacc2_step(&vacc->two, &observation, &value_mv,
				&delay_ms);
	WRITE_ONCE(vacc->value_mv, value_mv);
	WRITE_ONCE(vacc->vacc2_busy, vacc->two.calculating);
	if (action == MCA_VACC2_RERUN_FV) {
		ret = mca_rerun_election(vacc->vterm_voter);
		strategy_fg_vacc_check_error(fg, ret, "VACC2 FV election");
	} else if (action == MCA_VACC2_REQUEUE && READ_ONCE(vacc->attached)) {
		schedule_delayed_work(&vacc->vacc2_work, msecs_to_jiffies(delay_ms));
	}
	mutex_unlock(&vacc->worker_lock);
	return;

error:
	strategy_fg_vacc_check_error(fg, ret, "VACC2");
stop:
	memset(&vacc->two, 0, sizeof(vacc->two));
	WRITE_ONCE(vacc->vacc2_busy, false);
	mutex_unlock(&vacc->worker_lock);
}

static void strategy_fg_vacc_stop_locked(struct strategy_fg *fg)
{
	struct mca_nezha_fg_vacc *vacc = &fg->vacc;

	WRITE_ONCE(vacc->attached, false);
	cancel_delayed_work_sync(&vacc->vacc2_work);
	cancel_delayed_work_sync(&vacc->vacc_work);
	mutex_lock(&vacc->worker_lock);
	vacc->one.phase = 0;
	strategy_fg_vacc_reset(fg);
	memset(&vacc->two, 0, sizeof(vacc->two));
	WRITE_ONCE(vacc->vacc2_busy, false);
	mutex_unlock(&vacc->worker_lock);
}

static void strategy_fg_vacc_stop(struct strategy_fg *fg)
{
	mutex_lock(&fg->vacc.event_lock);
	strategy_fg_vacc_stop_locked(fg);
	mutex_unlock(&fg->vacc.event_lock);
}

static void strategy_fg_vacc_connect_locked(struct strategy_fg *fg, bool wired)
{
	struct mca_nezha_fg_vacc *vacc = &fg->vacc;

	if (wired)
		WRITE_ONCE(vacc->attached, false);
	cancel_delayed_work_sync(&vacc->vacc2_work);
	if (wired)
		cancel_delayed_work_sync(&vacc->vacc_work);
	mutex_lock(&vacc->worker_lock);
	if (wired)
		strategy_fg_vacc_reset(fg);
	memset(&vacc->two, 0, sizeof(vacc->two));
	WRITE_ONCE(vacc->vacc2_busy, false);
	WRITE_ONCE(vacc->attached, true);
	if (wired) {
		vacc->one.phase = 1;
		vacc->one.calculating = true;
		WRITE_ONCE(vacc->value_mv, 0);
		WRITE_ONCE(vacc->vacc_busy, true);
		mutex_lock(&vacc->fastcharge_lock);
		vacc->fastcharge_blocked = true;
		mutex_unlock(&vacc->fastcharge_lock);
		schedule_delayed_work(&vacc->vacc_work, msecs_to_jiffies(2000));
	}
	schedule_delayed_work(&vacc->vacc2_work, msecs_to_jiffies(2000));
	mutex_unlock(&vacc->worker_lock);
}

static void strategy_fg_vacc_event(struct strategy_fg *fg, int event)
{
	struct mca_nezha_fg_vacc *vacc = &fg->vacc;
	bool run = vacc->enabled && !READ_ONCE(fg->source_stopping);

	mutex_lock(&vacc->event_lock);
	switch (event) {
	case MCA_EVENT_USB_CONNECT:
		vacc->usb_present = true;
		if (run)
			strategy_fg_vacc_connect_locked(fg, true);
		break;
	case MCA_EVENT_WIRELESS_CONNECT:
		vacc->wireless_present = true;
		if (run)
			strategy_fg_vacc_connect_locked(fg, false);
		break;
	case MCA_EVENT_USB_DISCONNECT:
		vacc->usb_present = false;
		if (run)
			strategy_fg_vacc_stop_locked(fg);
		break;
	case MCA_EVENT_WIRELESS_DISCONNECT:
		vacc->wireless_present = false;
		if (run && !vacc->usb_present)
			strategy_fg_vacc_stop_locked(fg);
		break;
	}
	fg->power_present = vacc->usb_present || vacc->wireless_present;
	mutex_unlock(&vacc->event_lock);
}

static int strategy_fg_vacc_init(struct strategy_fg *fg)
{
	struct mca_nezha_fg_vacc *vacc = &fg->vacc;
	const struct mca_hwid *hwid = mca_get_hwid_info();
	struct device_node *node = fg->dev->of_node;
	u32 maximum, minimum_voltage;
	int minimum;

	mutex_init(&vacc->event_lock);
	mutex_init(&vacc->worker_lock);
	mutex_init(&vacc->fastcharge_lock);
	INIT_DELAYED_WORK(&vacc->vacc_work, strategy_fg_vacc_work);
	INIT_DELAYED_WORK(&vacc->vacc2_work, strategy_fg_vacc2_work);
	vacc->enabled = of_property_read_bool(node,
		hwid && !hwid->country_version ? "support_pmic_vacc" :
						"support_pmic_vacc_gl");
	if (!vacc->enabled)
		return 0;
	mca_parse_dts_u32(node, "pmic_vacc_hys_h", &maximum, 15);
	mca_parse_dts_s32(node, "pmic_vacc_hys_l", &minimum, -20);
	mca_parse_dts_u32(node, "pmic_vacc_vol_hys_l", &minimum_voltage, 3700);
	if (maximum > INT_MAX || minimum_voltage > INT_MAX ||
	    !minimum_voltage || minimum > (int)maximum)
		return -EINVAL;
	vacc->maximum_delta_mv = maximum;
	vacc->minimum_delta_mv = minimum;
	vacc->minimum_battery_mv = minimum_voltage;
	return 0;
}

static int strategy_fg_ops_is_vacc_ok(void *data)
{
	struct strategy_fg *fg = data;

	if (!fg)
		return -EINVAL;
	return !READ_ONCE(fg->vacc.vacc_busy);
}

static int strategy_fg_ops_is_vacc2_ok(void *data)
{
	struct strategy_fg *fg = data;

	if (!fg)
		return -EINVAL;
	return !READ_ONCE(fg->vacc.vacc2_busy);
}

static int strategy_fg_ops_get_vacc(void *data, int *value)
{
	struct strategy_fg *fg = data;

	if (!fg || !value || !fg->fg_init_flag)
		return -EINVAL;
	*value = READ_ONCE(fg->vacc.value_mv);
	return 0;
}

static int strategy_fg_ops_get_real_soc_decimal(void *data)
{
	struct strategy_fg *fg = data;

	if (!fg)
		return -EINVAL;
	return READ_ONCE(fg->batt_ui_soc_decimal);
}
