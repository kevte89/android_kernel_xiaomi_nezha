// SPDX-License-Identifier: GPL-2.0
/*
 *mca_strategy_class.c
 *
 * mca strategy class driver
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
#include <mca/strategy/strategy_class.h>
#ifdef CONFIG_MCA_NEZHA_STRATEGY_SOURCE
#include <mca/strategy/strategy_nezha.h>
#endif

struct mca_strategy_func_data {
	mca_strategy_func func;
	mca_strategy_get_status get_func;
	mca_strategy_set_config set_config;
	void *data;
};

static struct mca_strategy_func_data __rcu *g_mca_stg_func[STRATEGY_FUNC_TYPE_MAX];
static DEFINE_MUTEX(strategy_registry_lock);
DEFINE_STATIC_SRCU(strategy_callbacks);

#define STRATEGY_DISPATCH(type, member, ...) do { \
	struct mca_strategy_func_data *binding; \
	int ret = -ENODEV; \
	int idx; \
	if ((unsigned int)(type) >= STRATEGY_FUNC_TYPE_MAX) \
		return -EINVAL; \
	idx = srcu_read_lock(&strategy_callbacks); \
	binding = srcu_dereference(g_mca_stg_func[type], &strategy_callbacks); \
	if (binding && binding->member) \
		ret = binding->member(__VA_ARGS__, binding->data); \
	srcu_read_unlock(&strategy_callbacks, idx); \
	return ret; \
} while (0)

int mca_strategy_func_get_status(int type, int status, void *value)
{
	STRATEGY_DISPATCH(type, get_func, status, value);
}
EXPORT_SYMBOL(mca_strategy_func_get_status);

int mca_strategy_func_process(unsigned int type, int event, int value)
{
	STRATEGY_DISPATCH(type, func, event, value);
}
EXPORT_SYMBOL(mca_strategy_func_process);

int mca_strategy_func_set_config(int type, int config, int value)
{
	STRATEGY_DISPATCH(type, set_config, config, value);
}
EXPORT_SYMBOL(mca_strategy_func_set_config);

int mca_strategy_ops_register(unsigned int type, mca_strategy_func func,
	mca_strategy_get_status get_func, mca_strategy_set_config set_config, void *data)
{
	struct mca_strategy_func_data *binding, *old;
	int ret = 0;

	if (type >= STRATEGY_FUNC_TYPE_MAX || (!func && !get_func && !set_config))
		return -EINVAL;
	binding = kmalloc(sizeof(*binding), GFP_KERNEL);
	if (!binding)
		return -ENOMEM;
	binding->func = func;
	binding->get_func = get_func;
	binding->set_config = set_config;
	binding->data = data;
	mutex_lock(&strategy_registry_lock);
	old = rcu_dereference_protected(g_mca_stg_func[type],
					lockdep_is_held(&strategy_registry_lock));
	if (old) {
		if (old->data != data || old->func != func ||
		    old->get_func != get_func || old->set_config != set_config)
			ret = -EBUSY;
		kfree(binding);
	} else {
		rcu_assign_pointer(g_mca_stg_func[type], binding);
	}
	mutex_unlock(&strategy_registry_lock);
	return ret;
}
EXPORT_SYMBOL(mca_strategy_ops_register);

#ifdef CONFIG_MCA_NEZHA_STRATEGY_SOURCE
/* Called outside dispatch callbacks, before releasing the provider's state. */
int mca_strategy_ops_unregister(unsigned int type, void *data)
{
	struct mca_strategy_func_data *old;

	if (type >= STRATEGY_FUNC_TYPE_MAX)
		return -EINVAL;
	mutex_lock(&strategy_registry_lock);
	old = rcu_dereference_protected(g_mca_stg_func[type],
					lockdep_is_held(&strategy_registry_lock));
	if (!old || old->data != data) {
		mutex_unlock(&strategy_registry_lock);
		return -ENOENT;
	}
	RCU_INIT_POINTER(g_mca_stg_func[type], NULL);
	mutex_unlock(&strategy_registry_lock);
	synchronize_srcu(&strategy_callbacks);
	kfree(old);
	return 0;
}
EXPORT_SYMBOL(mca_strategy_ops_unregister);
#endif

bool mca_strategy_is_support_pps_100w(void)
{
	int value = 0;
#ifdef CONFIG_MCA_NEZHA_STRATEGY_SOURCE
	int status = MCA_NEZHA_BUCK_SUPPORT_PPS_100W;
#else
	int status = 18;
#endif
	int ret = mca_strategy_func_get_status(STRATEGY_FUNC_TYPE_BUCK_CHARGE,
					     status, &value);

	return !ret && value == 1;
}
EXPORT_SYMBOL(mca_strategy_is_support_pps_100w);

static struct platform_driver mca_strategy_class_driver = {
	.driver = { .name = "mca_strategy_class" },
};
module_platform_driver(mca_strategy_class_driver);
MODULE_DESCRIPTION("mca strategy class");
MODULE_AUTHOR("getian@xiaomi.com");
MODULE_LICENSE("GPL v2");
