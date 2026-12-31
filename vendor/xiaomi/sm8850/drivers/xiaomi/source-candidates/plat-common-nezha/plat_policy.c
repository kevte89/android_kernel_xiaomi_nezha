// SPDX-License-Identifier: GPL-2.0
/* Nezha cgroup, audio wakeup and fork policies from the retained OEM module. */
#include "plat_common.h"

#include <linux/kernfs.h>
#include <linux/rcupdate.h>
#include <linux/string.h>

#include "kernel/sched/sched.h"

static int plat_cgroup_ta_id = -1;
static int plat_cgroup_fg_id = -1;
static int plat_cgroup_bg_id = -1;
static int plat_cgroup_au_id = -1;
static unsigned int plat_critical_rt_prio = 96;
static unsigned int plat_sched_relaxed;
static unsigned int plat_sched_sync;

static int plat_task_cgroup_id(struct task_struct *task)
{
	struct cgroup_subsys_state *css;
	int id = -1;

	rcu_read_lock();
	if (rcu_dereference(task->cgroups)) {
		css = task_css(task, cpu_cgrp_id);
		if (css)
			id = css->id;
	}
	rcu_read_unlock();
	return id;
}

void plat_init_sched_cgroup_id(struct cgroup_subsys_state *css)
{
	const char *name;

	if (!css || !css->cgroup || css->cgroup->level != 1)
		return;
	rcu_read_lock();
	name = rcu_dereference(css->cgroup->kn->name);
	if (!strcmp(name, "top-app"))
		WRITE_ONCE(plat_cgroup_ta_id, css->id);
	else if (!strcmp(name, "foreground"))
		WRITE_ONCE(plat_cgroup_fg_id, css->id);
	else if (!strcmp(name, "background"))
		WRITE_ONCE(plat_cgroup_bg_id, css->id);
	else if (!strcmp(name, "audio"))
		WRITE_ONCE(plat_cgroup_au_id, css->id);
	pr_info("Identified sched cgroup: name=%s, id=%d (ta=%d fg=%d bg=%d au=%d)\n",
		name, css->id, READ_ONCE(plat_cgroup_ta_id),
		READ_ONCE(plat_cgroup_fg_id), READ_ONCE(plat_cgroup_bg_id),
		READ_ONCE(plat_cgroup_au_id));
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_init_sched_cgroup_id);

bool plat_is_relaxed_rt(struct task_struct *task)
{
	unsigned int priority = READ_ONCE(task->prio);
	int id;

	if (!READ_ONCE(plat_sched_relaxed) || priority >= MAX_RT_PRIO ||
	    priority > READ_ONCE(plat_critical_rt_prio) ||
	    plist_node_empty(&task->pushable_tasks))
		return false;
	id = plat_task_cgroup_id(task);
	return id >= 0 && id == READ_ONCE(plat_cgroup_au_id);
}
EXPORT_SYMBOL_GPL(plat_is_relaxed_rt);

void plat_try_to_wake_up_begin(void *unused, struct task_struct *task,
			       unsigned int state, int *wake_flags)
{
	unsigned int critical = READ_ONCE(plat_critical_rt_prio);
	int id;

	if (!READ_ONCE(plat_sched_sync) ||
	    (unsigned int)READ_ONCE(current->prio) > critical ||
	    (unsigned int)READ_ONCE(task->prio) > critical)
		return;
	id = plat_task_cgroup_id(current);
	if (id < 0 || id != READ_ONCE(plat_cgroup_au_id))
		return;
	id = plat_task_cgroup_id(task);
	if (id >= 0 && id == READ_ONCE(plat_cgroup_au_id))
		*wake_flags |= WF_SYNC;
}

void plat_fix_timer_slack_fork(void *unused, struct task_struct *task)
{
	if (!task->default_timer_slack_ns)
		task->default_timer_slack_ns = 50000;
	if (!task->timer_slack_ns && task->policy != SCHED_FIFO &&
	    task->policy != SCHED_RR && task->policy != SCHED_DEADLINE)
		task->timer_slack_ns = task->default_timer_slack_ns;
}

module_param_named(sched_sync, plat_sched_sync, uint, 0644);
module_param_named(sched_relaxed, plat_sched_relaxed, uint, 0644);
module_param_named(critical_rt_prio, plat_critical_rt_prio, uint, 0644);
MODULE_LICENSE("GPL v2");
