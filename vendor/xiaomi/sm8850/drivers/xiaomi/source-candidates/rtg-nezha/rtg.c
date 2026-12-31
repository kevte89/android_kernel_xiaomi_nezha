// SPDX-License-Identifier: GPL-2.0
/* Nezha RTG control, adapted from the GPL reconstruction in README.md. */
#define pr_fmt(fmt) "rtg: " fmt

#include <linux/irqflags.h>
#include <linux/module.h>
#include <linux/preempt.h>
#include <linux/rcupdate.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/uaccess.h>

#include "rtg.h"

static struct walt_related_thread_group *task_rtg(struct task_struct *task)
{
	struct walt_task_struct *wts = (void *)android_task_vendor_data(task);

	return rcu_dereference(wts->grp);
}

static bool group_has_preference(struct walt_related_thread_group *group)
{
	return (u32)READ_ONCE(cpumask_bits(&group->rtg_prefer_cpus)[0]);
}

struct walt_related_thread_group *get_related_thread_group(unsigned int id)
{
	if (id == RTG_DEFAULT_COLOC_ID || id >= RTG_GROUP_COUNT)
		return NULL;
	return plat_lookup_related_thread_group(id);
}

void os_cpu_get_group_prefer_cpus(struct task_struct *task, struct cpumask *mask)
{
	struct walt_related_thread_group *group;

	rcu_read_lock();
	group = task_rtg(task);
	if (group && group_has_preference(group))
		cpumask_copy(mask, &group->rtg_prefer_cpus);
	else
		cpumask_setall(mask);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(os_cpu_get_group_prefer_cpus);

unsigned long os_cpu_get_group_prefer_util(struct task_struct *task)
{
	struct walt_related_thread_group *group;
	unsigned long util;

	rcu_read_lock();
	group = task_rtg(task);
	util = group ? READ_ONCE(group->rtg_util) : 0;
	rcu_read_unlock();
	return util;
}
EXPORT_SYMBOL_GPL(os_cpu_get_group_prefer_util);

bool os_cpu_is_task_prefer_cpu(struct task_struct *task, unsigned int cpu)
{
	struct walt_related_thread_group *group;
	bool preferred = true;

	if (cpu >= nr_cpu_ids)
		return false;
	rcu_read_lock();
	group = task_rtg(task);
	if (group && group_has_preference(group))
		preferred = cpumask_test_cpu(cpu, &group->rtg_prefer_cpus);
	rcu_read_unlock();
	return preferred;
}
EXPORT_SYMBOL_GPL(os_cpu_is_task_prefer_cpu);

bool os_cpu_can_migrate_task(struct task_struct *task, unsigned int src,
			     unsigned int dst)
{
	struct walt_related_thread_group *group;
	bool allowed = true;

	if (src >= nr_cpu_ids || dst >= nr_cpu_ids)
		return false;
	rcu_read_lock();
	group = task_rtg(task);
	if (group && group_has_preference(group) &&
	    cpumask_test_cpu(src, &group->rtg_prefer_cpus))
		allowed = cpumask_test_cpu(dst, &group->rtg_prefer_cpus);
	rcu_read_unlock();
	return allowed;
}
EXPORT_SYMBOL_GPL(os_cpu_can_migrate_task);

void os_cpu_init_rtg_grp_prefer_cpus(u8 cpus)
{
	struct walt_related_thread_group *group;

	group = plat_lookup_related_thread_group(13);
	if (!group) {
		pr_warn("init grp 13 prefer_cpus 0x%x failed: grp not found\n", cpus);
		return;
	}
	WRITE_ONCE(cpumask_bits(&group->rtg_prefer_cpus)[0], (unsigned long)cpus);
	pr_info("init grp 13 prefer_cpus 0x%x\n", cpus);
}
EXPORT_SYMBOL_GPL(os_cpu_init_rtg_grp_prefer_cpus);

static int perf_actuator_set_task_rtg(void __user *arg)
{
	struct rtg_task_arg request;
	struct task_struct *task;
	int ret;

	if (!arg)
		return -EINVAL;
	if (copy_from_user(&request, arg, sizeof(request)))
		return -EFAULT;
	rcu_read_lock();
	task = find_task_by_vpid(request.pid);
	ret = task ? plat_sched_set_group_id(task, request.grp_id) : -ENOENT;
	rcu_read_unlock();
	return ret;
}

static int perf_actuator_set_task_array_rtg(void __user *arg)
{
	struct rtg_task_array_arg request;
	struct task_struct *task;
	unsigned int i;
	int ret = 0;

	if (!arg)
		return -EINVAL;
	if (copy_from_user(&request, arg, sizeof(request)))
		return -EFAULT;
	if (request.nr > RTG_TASK_ARRAY_MAX)
		return -EFAULT;
	for (i = 0; i < request.nr; i++) {
		if (!request.pid[i])
			continue;
		rcu_read_lock();
		task = find_task_by_vpid(request.pid[i]);
		if (task)
			ret = plat_sched_set_group_id(task, request.grp_id);
		else
			pr_err("task %d does not exist\n", request.pid[i]);
		rcu_read_unlock();
		if (ret)
			pr_err("set task %d to rtg %d failed: %d\n",
				request.pid[i], request.grp_id, ret);
	}
	return ret;
}

static int perf_actuator_set_rtg_cpus(void __user *arg)
{
	struct rtg_cpus_arg request;
	struct walt_related_thread_group *group;

	if (!arg)
		return -EINVAL;
	if (copy_from_user(&request, arg, sizeof(request)))
		return -EFAULT;
	group = get_related_thread_group(request.grp_id);
	if (!group)
		return -ENODEV;
	WRITE_ONCE(cpumask_bits(&group->rtg_prefer_cpus)[0],
		   (unsigned long)request.cpus);
	plat_core_ctl_update();
	return 0;
}

static int perf_actuator_set_rtg_util(void __user *arg)
{
	struct rtg_util_arg request;
	struct walt_related_thread_group *group;

	if (!arg)
		return -EINVAL;
	if (copy_from_user(&request, arg, sizeof(request)))
		return -EFAULT;
	group = get_related_thread_group(request.grp_id);
	if (!group)
		return -ENODEV;
	WRITE_ONCE(group->rtg_util, min_t(unsigned int, request.util, 1024));
	return 0;
}

static int perf_actuator_clear_rtg(void __user *arg)
{
	struct walt_related_thread_group *group;
	struct walt_task_struct *wts;
	struct task_struct *task;
	unsigned int id;
	unsigned long flags;
	int remaining = 200;

	if (!arg)
		return -EINVAL;
	if (copy_from_user(&id, arg, sizeof(id)))
		return -EFAULT;
	group = get_related_thread_group(id);
	if (!group)
		return -ENOENT;
	local_irq_save(flags);
	preempt_disable();
	do {
		raw_spin_lock(&group->lock);
		wts = list_first_entry_or_null(&group->tasks,
					      struct walt_task_struct, grp_list);
		if (!wts) {
			raw_spin_unlock(&group->lock);
			break;
		}
		task = wts_to_ts(wts);
		get_task_struct(task);
		raw_spin_unlock(&group->lock);
		plat_sched_set_group_id(task, 0);
		put_task_struct(task);
	} while (--remaining > 0);
	local_irq_restore(flags);
	preempt_enable();
	return remaining ? 0 : -EAGAIN;
}

static const struct {
	unsigned int command;
	PERF_ACTUATOR_FUNC handler;
} rtg_commands[] = {
	{ PERF_ACTUATOR_SET_TASK_RTG, perf_actuator_set_task_rtg },
	{ PERF_ACTUATOR_SET_TASK_ARRAY_RTG, perf_actuator_set_task_array_rtg },
	{ PERF_ACTUATOR_SET_RTG_CPUS, perf_actuator_set_rtg_cpus },
	{ PERF_ACTUATOR_SET_RTG_UTIL, perf_actuator_set_rtg_util },
	{ PERF_ACTUATOR_CLEAR_RTG, perf_actuator_clear_rtg },
};

static int __init rtg_init(void)
{
	unsigned int i;
	int ret;

	for (i = 0; i < ARRAY_SIZE(rtg_commands); i++) {
		ret = register_perf_actuator(rtg_commands[i].command,
					     rtg_commands[i].handler);
		if (ret)
			goto rollback;
	}
	return 0;

rollback:
	while (i--)
		unregister_perf_actuator(rtg_commands[i].command);
	return ret;
}

static void __exit rtg_exit(void)
{
	unsigned int i = ARRAY_SIZE(rtg_commands);

	while (i--)
		unregister_perf_actuator(rtg_commands[i].command);
}

module_init(rtg_init);
module_exit(rtg_exit);
MODULE_LICENSE("GPL v2");
