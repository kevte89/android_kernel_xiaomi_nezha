/* SPDX-License-Identifier: GPL-2.0 */
/* Source-cohort probe/removal; all callbacks are published after work init. */

static void strategy_fg_source_quiesce(struct strategy_fg *fg)
{
	WRITE_ONCE(fg->source_stopping, true);
	strategy_fg_vacc_stop(fg);
	cancel_delayed_work_sync(&fg->batt_abnormal_dfx_work);
	cancel_delayed_work_sync(&fg->delay_reset_full_flag_work);
	cancel_delayed_work_sync(&fg->reset_default_work);
	cancel_delayed_work_sync(&fg->dtpt_monitor_work);
	cancel_delayed_work_sync(&fg->fl4p0_calibration_work);
	cancel_delayed_work_sync(&fg->force_report_full_work);
	cancel_delayed_work_sync(&fg->ota_update_work);
	cancel_delayed_work_sync(&fg->monitor_work);
}

static int strategy_fg_probe(struct platform_device *pdev)
{
	struct strategy_fg *fg;
	int ret;

	fg = devm_kzalloc(&pdev->dev, sizeof(*fg), GFP_KERNEL);
	if (!fg)
		return -ENOMEM;
	fg->dev = &pdev->dev;
	platform_set_drvdata(pdev, fg);
	ret = strategy_fg_parse_dt(fg);
	if (ret)
		return dev_err_probe(fg->dev, -EPROBE_DEFER,
				     "FG configuration unavailable: %d\n", ret);
	INIT_DELAYED_WORK(&fg->monitor_work, strategy_fg_monitor_workfunc);
	INIT_DELAYED_WORK(&fg->delay_reset_full_flag_work, delay_reset_full_flag_work);
	INIT_DELAYED_WORK(&fg->reset_default_work, strategy_fg_reset_default_work);
	INIT_DELAYED_WORK(&fg->batt_abnormal_dfx_work, strategy_batt_abnormal_dfx_work);
	INIT_DELAYED_WORK(&fg->dtpt_monitor_work, strategy_fg_dtpt_monitor_work);
	INIT_DELAYED_WORK(&fg->fl4p0_calibration_work, strategy_fl4p0_calibration_work);
	INIT_DELAYED_WORK(&fg->force_report_full_work, strategy_force_report_full_work);
	INIT_DELAYED_WORK(&fg->ota_update_work, strategy_nvt1000_ota_monitor_work);
	ret = strategy_fg_vacc_init(fg);
	if (ret)
		return ret;
	fg->batt_psy = power_supply_get_by_name("battery");
	charger_partition_get_eu_model(&fg->is_eu_model);
	if (fg->is_eu_model)
		fg->boot_update_soc = true;
	fg->fake_bap_match = STRATEGY_FG_FAKE_BAP_MATCH_NONE;
	fg->fake_soc = STRATEGY_FG_FAKE_SOC_NONE;
	fg->fake_temp = STRATEGY_FG_FAKE_TEMP_NONE;
	fg->update_period = STRATEGY_FG_UPDATE_PERIOD_NONE;
	fg->batt_health = POWER_SUPPLY_HEALTH_GOOD;
	strategy_fg_init_voter(fg);
	fg->panel_nb.notifier_call = strategy_fg_panel_notifier_cb;
	fg->thermal_board_nb.notifier_call = strategy_fg_thermal_notifier_cb;
	fg->reboot_nb.notifier_call = mca_strategy_fg_shutdown_cb;

	ret = strategy_class_fg_source_register(fg, &g_strategy_fg_ops,
						strategy_fg_ops_get_temp_offset_flag);
	if (ret)
		goto put_psy;
	ret = strategy_fg_auth_create_group(fg->dev);
	if (ret)
		goto unregister_fg;
	ret = mca_event_block_notify_register(MCA_EVENT_TYPE_PANEL, &fg->panel_nb);
	if (ret)
		goto remove_sysfs;
	ret = mca_event_block_notify_register(MCA_EVENT_TYPE_THERMAL_TEMP,
					    &fg->thermal_board_nb);
	if (ret)
		goto unregister_panel;
	ret = register_reboot_notifier(&fg->reboot_nb);
	if (ret)
		goto unregister_thermal;
	ret = mca_strategy_ops_register(STRATEGY_FUNC_TYPE_FG,
				       strategy_fg_process_event,
				       strategy_fg_get_status, NULL, fg);
	if (ret)
		goto unregister_reboot;

	mca_queue_delayed_work(&fg->monitor_work, 0);
	queue_delayed_work(system_wq, &fg->batt_abnormal_dfx_work,
			   msecs_to_jiffies(STRATEGY_FG_ABNORMAL_DFX_DELAY));
	if (fg->cfg.support_nvt1000_ota)
		queue_delayed_work(system_wq, &fg->ota_update_work,
				   msecs_to_jiffies(NVT1000_OTA_MONITOR_INTERVAL));
	return 0;

unregister_reboot:
	unregister_reboot_notifier(&fg->reboot_nb);
unregister_thermal:
	mca_event_block_notify_unregister(MCA_EVENT_TYPE_THERMAL_TEMP,
					  &fg->thermal_board_nb);
unregister_panel:
	mca_event_block_notify_unregister(MCA_EVENT_TYPE_PANEL, &fg->panel_nb);
remove_sysfs:
	strategy_fg_auth_remove_group(fg->dev);
unregister_fg:
	strategy_class_fg_ops_unregister(fg, &g_strategy_fg_ops);
	strategy_fg_source_quiesce(fg);
put_psy:
	if (fg->batt_psy)
		power_supply_put(fg->batt_psy);
	return ret;
}

static void strategy_fg_remove(struct platform_device *pdev)
{
	struct strategy_fg *fg = platform_get_drvdata(pdev);

	WRITE_ONCE(fg->source_stopping, true);
	mca_strategy_ops_unregister(STRATEGY_FUNC_TYPE_FG, fg);
	strategy_class_fg_ops_unregister(fg, &g_strategy_fg_ops);
	unregister_reboot_notifier(&fg->reboot_nb);
	mca_event_block_notify_unregister(MCA_EVENT_TYPE_PANEL, &fg->panel_nb);
	mca_event_block_notify_unregister(MCA_EVENT_TYPE_THERMAL_TEMP,
					  &fg->thermal_board_nb);
	strategy_fg_auth_remove_group(fg->dev);
	strategy_fg_source_quiesce(fg);
	if (fg->batt_psy)
		power_supply_put(fg->batt_psy);
}
