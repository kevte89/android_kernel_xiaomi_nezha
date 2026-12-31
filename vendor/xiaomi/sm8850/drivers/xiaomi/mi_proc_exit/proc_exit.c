// SPDX-License-Identifier: GPL-2.0-only
/* Based on Xiaomi bixi-v-oss proc_exit; see README.md for provenance. */

#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <linux/tracepoint.h>
#include <trace/hooks/sched.h>

static unsigned int debug;
module_param(debug, uint, 0644);

static const char camera_name[] = ".android.camera";

static void extend_mmput_handler(void *unused, struct mm_struct *mm)
{
	struct task_struct *leader = current->group_leader;
	int prev_nice = task_nice(current);
	int nice;

	if (!(READ_ONCE(leader->flags) & PF_EXITING) || prev_nice <= 0)
		return;

	nice = strncmp(leader->comm, camera_name, sizeof(camera_name) - 1) ?
		0 : MIN_NICE;
	set_user_nice(current, nice);

	if (unlikely(READ_ONCE(debug)))
		pr_info("proc_exit: set %d's from %d to %d\n",
			current->pid, prev_nice, task_nice(current));
}

static int __init proc_exit_init(void)
{
	int ret;

	ret = register_trace_android_vh_mmput(extend_mmput_handler, NULL);
	if (ret)
		return ret;

	pr_info("proc_exit: module init!\n");
	return 0;
}

static void __exit proc_exit_exit(void)
{
	unregister_trace_android_vh_mmput(extend_mmput_handler, NULL);
	tracepoint_synchronize_unregister();
	pr_info("proc_exit: module exit!\n");
}

module_init(proc_exit_init);
module_exit(proc_exit_exit);
MODULE_LICENSE("GPL");
