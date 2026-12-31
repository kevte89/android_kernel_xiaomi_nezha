// SPDX-License-Identifier: GPL-2.0
#include "plat_common.h"

#include <linux/jiffies.h>
#include <linux/workqueue.h>
#include <trace/hooks/sched.h>

static unsigned long hook_retry_delay = HZ;

static int plat_register_wakeup_hook(void)
{
	return register_trace_android_rvh_try_to_wake_up_begin(
		plat_try_to_wake_up_begin, NULL);
}

static void plat_retry_wakeup_hook(struct work_struct *work);
static DECLARE_DELAYED_WORK(plat_hook_work, plat_retry_wakeup_hook);

static void plat_retry_wakeup_hook(struct work_struct *work)
{
	int ret = plat_register_wakeup_hook();

	if (!ret) {
		pr_info("plat_common: scheduler policy hooks registered\n");
		return;
	}
	pr_err_ratelimited("plat_common: wakeup hook registration failed: %d\n", ret);
	hook_retry_delay = min(hook_retry_delay * 2, 60UL * HZ);
	schedule_delayed_work(&plat_hook_work, hook_retry_delay);
}

static int __init plat_common_init(void)
{
	int ret;

	ret = register_trace_android_rvh_finish_prio_fork(
		plat_fix_timer_slack_fork, NULL);
	if (ret)
		return ret;

	ret = plat_register_wakeup_hook();
	if (ret) {
		/* The first restricted hook already owns permanent module text. */
		pr_err("plat_common: wakeup hook registration deferred: %d\n", ret);
		schedule_delayed_work(&plat_hook_work, hook_retry_delay);
	}
	return 0;
}

/* Restricted hooks cannot unregister; this module has no unload entry. */
module_init(plat_common_init);
MODULE_DESCRIPTION("Nezha OS-CPU platform dispatch");
