// SPDX-License-Identifier: GPL-2.0
/*
 *mca_strategy_fg_class.c
 *
 * mca fuelgauge strategy class driver
 *
 * Copyright (c) 2023-2023 Xiaomi Technologies Co., Ltd.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 */
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/srcu.h>
#include "strategy_fg_class.h"

struct fg_source_binding {
	struct strategy_fg_class_ops *ops;
	void *data;
	int (*get_temp_offset)(void *data, int *flag);
	bool strict_owner;
};

static struct fg_source_binding __rcu *fg_provider;
static DEFINE_MUTEX(fg_registry_lock);
DEFINE_STATIC_SRCU(fg_callbacks);

static int fg_register(void *data, struct strategy_fg_class_ops *ops,
		       int (*get_temp_offset)(void *data, int *flag), bool legacy)
{
	struct fg_source_binding *binding, *old;
	int ret = 0;

	if (!ops)
		return legacy ? -EPERM : -EINVAL;
	if (!legacy && !data)
		return -EINVAL;
	binding = kmalloc(sizeof(*binding), GFP_KERNEL);
	if (!binding)
		return -ENOMEM;
	binding->data = data;
	binding->ops = ops;
	binding->get_temp_offset = get_temp_offset;
	binding->strict_owner = !legacy;
	mutex_lock(&fg_registry_lock);
	old = rcu_dereference_protected(fg_provider,
					lockdep_is_held(&fg_registry_lock));
	if (old && (!legacy || old->strict_owner)) {
		if (old->data != data || old->ops != ops ||
		    old->get_temp_offset != get_temp_offset)
			ret = -EBUSY;
		mutex_unlock(&fg_registry_lock);
		kfree(binding);
		return ret;
	}
	/* The native registration API permits provider re-probes. */
	rcu_assign_pointer(fg_provider, binding);
	mutex_unlock(&fg_registry_lock);
	if (old) {
		synchronize_srcu(&fg_callbacks);
		kfree(old);
	}
	return 0;
}

int strategy_class_fg_ops_register(void *data, struct strategy_fg_class_ops *ops)
{
	return fg_register(data, ops, NULL, true);
}
EXPORT_SYMBOL(strategy_class_fg_ops_register);

int strategy_class_fg_source_register(void *data, struct strategy_fg_class_ops *ops,
				     int (*get_temp_offset)(void *data, int *flag))
{
	if (!get_temp_offset)
		return -EINVAL;
	return fg_register(data, ops, get_temp_offset, false);
}
EXPORT_SYMBOL(strategy_class_fg_source_register);

/* The provider must not unregister from inside one of its callbacks. */
int strategy_class_fg_ops_unregister(void *data,
				     struct strategy_fg_class_ops *ops)
{
	struct fg_source_binding *old;

	mutex_lock(&fg_registry_lock);
	old = rcu_dereference_protected(fg_provider,
					lockdep_is_held(&fg_registry_lock));
	if (!old || old->data != data || old->ops != ops) {
		mutex_unlock(&fg_registry_lock);
		return -ENOENT;
	}
	RCU_INIT_POINTER(fg_provider, NULL);
	mutex_unlock(&fg_registry_lock);
	synchronize_srcu(&fg_callbacks);
	kfree(old);
	return 0;
}
EXPORT_SYMBOL(strategy_class_fg_ops_unregister);

#define FG_DISPATCH(member, ...) do { \
	struct fg_source_binding *binding; \
	int ret = -EPERM; \
	int idx = srcu_read_lock(&fg_callbacks); \
	binding = srcu_dereference(fg_provider, &fg_callbacks); \
	if (binding && binding->ops->member) \
		ret = binding->ops->member(binding->data, ##__VA_ARGS__); \
	srcu_read_unlock(&fg_callbacks, idx); \
	return ret; \
} while (0)

int strategy_class_fg_ops_is_init_ok(void)
{
	FG_DISPATCH(strategy_fg_is_init_ok);
}
EXPORT_SYMBOL(strategy_class_fg_ops_is_init_ok);

int strategy_class_fg_is_chip_ok(void)
{
	FG_DISPATCH(strategy_fg_is_chip_ok);
}
EXPORT_SYMBOL(strategy_class_fg_is_chip_ok);

int strategy_class_fg_dual_is_chip_ok(int index)
{
	FG_DISPATCH(strategy_fg_dual_is_chip_ok, index);
}
EXPORT_SYMBOL(strategy_class_fg_dual_is_chip_ok);

int strategy_class_fg_ops_is_vacc_ok(void)
{
	FG_DISPATCH(strategy_fg_is_vacc_ok);
}
EXPORT_SYMBOL(strategy_class_fg_ops_is_vacc_ok);

int strategy_class_fg_ops_is_vacc2_ok(void)
{
	FG_DISPATCH(strategy_fg_is_vacc2_ok);
}
EXPORT_SYMBOL(strategy_class_fg_ops_is_vacc2_ok);

int strategy_class_fg_ops_get_rsoc(int *rsoc)
{
	if (!rsoc)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_rsoc, rsoc);
}
EXPORT_SYMBOL(strategy_class_fg_ops_get_rsoc);

int strategy_class_fg_ops_get_soc(void)
{
	FG_DISPATCH(strategy_fg_get_soc);
}
EXPORT_SYMBOL(strategy_class_fg_ops_get_soc);

int strategy_class_fg_ops_get_temperature(int *temp)
{
	if (!temp)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_temp, temp);
}
EXPORT_SYMBOL(strategy_class_fg_ops_get_temperature);

int strategy_class_fg_ops_get_thermal_temperature(int *temp)
{
	if (!temp)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_thermal_temperature, temp);
}
EXPORT_SYMBOL(strategy_class_fg_ops_get_thermal_temperature);

int strategy_class_fg_ops_get_current(int *curr)
{
	if (!curr)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_current, curr);
}
EXPORT_SYMBOL(strategy_class_fg_ops_get_current);

int strategy_class_fg_ops_get_voltage(int *volt)
{
	if (!volt)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_voltage, volt);
}
EXPORT_SYMBOL(strategy_class_fg_ops_get_voltage);

int strategy_class_fg_ops_get_cyclecount(int *cycle)
{
	if (!cycle)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_cycle, cycle);
}
EXPORT_SYMBOL(strategy_class_fg_ops_get_cyclecount);

int strategy_class_fg_get_rm(int *rm)
{
	if (!rm)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_rm, rm);
}
EXPORT_SYMBOL(strategy_class_fg_get_rm);

int strategy_class_fg_get_comp_rm(int *comp_rm)
{
	if (!comp_rm)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_comp_rm, comp_rm);
}
EXPORT_SYMBOL(strategy_class_fg_get_comp_rm);

int strategy_class_fg_get_voltage_mean(int *vol_mean)
{
	if (!vol_mean)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_voltage_mean, vol_mean);
}
EXPORT_SYMBOL(strategy_class_fg_get_voltage_mean);

int strategy_class_fg_ops_get_real_soc_decimal(void)
{
	FG_DISPATCH(strategy_fg_get_real_soc_decimal);
}
EXPORT_SYMBOL(strategy_class_fg_ops_get_real_soc_decimal);

int strategy_class_fg_ops_get_charging_done(bool *charging_done)
{
	if (!charging_done)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_charging_done, charging_done);
}
EXPORT_SYMBOL(strategy_class_fg_ops_get_charging_done);

int strategy_class_fg_ops_set_charging_done(bool charging_done)
{
	FG_DISPATCH(strategy_fg_set_charging_done, charging_done);
}
EXPORT_SYMBOL(strategy_class_fg_ops_set_charging_done);

int strategy_class_fg_get_model_name(const char **model_name)
{
	if (!model_name)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_model_name, model_name);
}
EXPORT_SYMBOL(strategy_class_fg_get_model_name);

int strategy_class_fg_set_fastcharge(bool en)
{
	FG_DISPATCH(strategy_fg_set_fastcharge, en);
}
EXPORT_SYMBOL(strategy_class_fg_set_fastcharge);

int strategy_class_fg_get_fastcharge(void)
{
	FG_DISPATCH(strategy_fg_get_fastcharge);
}
EXPORT_SYMBOL(strategy_class_fg_get_fastcharge);

int strategy_class_fg_get_authentic(bool *authentic)
{
	if (!authentic)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_authentic, authentic);
}
EXPORT_SYMBOL(strategy_class_fg_get_authentic);

int strategy_class_fg_get_dc(int *dc)
{
	if (!dc)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_dc, dc);
}
EXPORT_SYMBOL(strategy_class_fg_get_dc);

int strategy_class_fg_get_fcc(int *fcc)
{
	if (!fcc)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_fcc, fcc);
}
EXPORT_SYMBOL(strategy_class_fg_get_fcc);

int strategy_class_fg_get_comp_fcc(int *comp_fcc)
{
	if (!comp_fcc)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_comp_fcc, comp_fcc);
}
EXPORT_SYMBOL(strategy_class_fg_get_comp_fcc);

int strategy_class_fg_get_health(int *health)
{
	if (!health)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_health, health);
}
EXPORT_SYMBOL(strategy_class_fg_get_health);

int strategy_class_fg_get_soh(int *soh)
{
	if (!soh)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_soh, soh);
}
EXPORT_SYMBOL(strategy_class_fg_get_soh);

int strategy_class_fg_get_first_termination(int *value)
{
	if (!value)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_first_termination, value);
}
EXPORT_SYMBOL(strategy_class_fg_get_first_termination);

int strategy_class_fg_get_pack_vendor_id(int *vendor_id)
{
	if (!vendor_id)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_pack_vendor_id, vendor_id);
}
EXPORT_SYMBOL(strategy_class_fg_get_pack_vendor_id);

int strategy_class_fg_get_is_support_fast_mode(bool *support)
{
	if (!support)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_is_support_fast_mode, support);
}
EXPORT_SYMBOL(strategy_class_fg_get_is_support_fast_mode);

int strategy_class_fg_get_vacc(int *vacc)
{
	if (!vacc)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_vacc, vacc);
}
EXPORT_SYMBOL(strategy_class_fg_get_vacc);

int strategy_class_fg_ops_get_soc_decimal(int *soc_decimal, int *rate)
{
	if (!soc_decimal || !rate)
		return -EINVAL;
	FG_DISPATCH(strategy_fg_get_soc_decimal_info, soc_decimal, rate);
}
EXPORT_SYMBOL(strategy_class_fg_ops_get_soc_decimal);

/* The older source callers use a separate, source-owned extension. */
int strategy_class_fg_get_temp_offset_flag(int *flag)
{
	struct fg_source_binding *binding;
	int idx, ret = -ENODEV;

	if (!flag)
		return -EINVAL;
	idx = srcu_read_lock(&fg_callbacks);
	binding = srcu_dereference(fg_provider, &fg_callbacks);
	if (binding && binding->get_temp_offset)
		ret = binding->get_temp_offset(binding->data, flag);
	srcu_read_unlock(&fg_callbacks, idx);
	return ret;
}
EXPORT_SYMBOL(strategy_class_fg_get_temp_offset_flag);

static struct platform_driver strategy_fg_class_driver = {
	.driver = { .name = "strategy_fg_class" },
};
static int __init strategy_fg_class_init(void)
{
	return platform_driver_register(&strategy_fg_class_driver);
}

static void __exit strategy_fg_class_exit(void)
{
	struct fg_source_binding *old;

	platform_driver_unregister(&strategy_fg_class_driver);
	mutex_lock(&fg_registry_lock);
	old = rcu_dereference_protected(fg_provider,
					lockdep_is_held(&fg_registry_lock));
	RCU_INIT_POINTER(fg_provider, NULL);
	mutex_unlock(&fg_registry_lock);
	synchronize_srcu(&fg_callbacks);
	kfree(old);
}
module_init(strategy_fg_class_init);
module_exit(strategy_fg_class_exit);
MODULE_DESCRIPTION("platform fg class");
MODULE_AUTHOR("liyuze1@xiaomi.com");
MODULE_LICENSE("GPL v2");
