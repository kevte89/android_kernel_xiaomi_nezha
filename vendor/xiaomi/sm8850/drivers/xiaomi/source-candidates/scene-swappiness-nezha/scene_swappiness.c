// SPDX-License-Identifier: GPL-2.0
/* Based on Xiaomi's published scene_swappiness driver and Nezha OS4.0.5.0. */
#define pr_fmt(fmt) "scene_swappiness: " fmt

#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/rcupdate.h>
#include <linux/sched/signal.h>
#include <linux/swap.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/vmstat.h>
#include <trace/hooks/vmscan.h>

#define PARA_BUF_LEN 128

static int h_anon_swappiness = 160;
static int s_anon_swappiness = 60;
static int free_swap_threshold = 25600;
static struct proc_dir_entry *swappiness_entry;
static struct proc_dir_entry *swappiness_root;

static bool foreground_parent(struct task_struct *task)
{
	struct task_struct *parent;
	bool foreground;

	rcu_read_lock();
	parent = rcu_dereference(task->real_parent);
	foreground = !READ_ONCE(parent->signal->oom_score_adj) ||
		     !strcmp(parent->comm, "com.miui.home");
	rcu_read_unlock();
	return foreground;
}

static void to_set_swappiness(void *data, int *swappiness)
{
	if (get_nr_swap_pages() < READ_ONCE(free_swap_threshold)) {
		*swappiness = 0;
		return;
	}
	if (current_is_kswapd()) {
		*swappiness = READ_ONCE(h_anon_swappiness);
		return;
	}
	if (strcmp(current->comm, "swapon01") && foreground_parent(current) &&
	    global_node_page_state(NR_INACTIVE_FILE) > 51200) {
		*swappiness = 0;
		return;
	}
	*swappiness = READ_ONCE(s_anon_swappiness);
}

static int check_val(const char *buf, const char *token, unsigned long *value)
{
	const char *string = strstr(buf, token);

	if (!string || kstrtoul(string + strlen(token), 0, value))
		return -EINVAL;
	if (*value > 200)
		return -EINVAL;
	return 0;
}

static ssize_t swappiness_write(struct file *file, const char __user *buffer,
				size_t count, loff_t *offset)
{
	char buf[PARA_BUF_LEN];
	char *string;
	unsigned long value;

	if (count >= sizeof(buf))
		return -EINVAL;
	if (copy_from_user(buf, buffer, count))
		return -EFAULT;
	buf[count] = '\0';
	string = strim(buf);
	if (!check_val(string, "h_anon_swappiness=", &value))
		WRITE_ONCE(h_anon_swappiness, value);
	else if (!check_val(string, "s_anon_swappiness=", &value))
		WRITE_ONCE(s_anon_swappiness, value);
	else if (!check_val(string, "free_swap_threshold=", &value))
		WRITE_ONCE(free_swap_threshold, value * 2560);
	else
		return -EINVAL;
	return count;
}

static ssize_t swappiness_read(struct file *file, char __user *buffer,
			       size_t count, loff_t *offset)
{
	char buf[PARA_BUF_LEN];
	int length;

	length = scnprintf(buf, sizeof(buf),
		"Tend to recycle file pages,s_anon_swappiness: %d\n",
		READ_ONCE(s_anon_swappiness));
	length += scnprintf(buf + length, sizeof(buf) - length,
		"h_anon_swappiness: %d\n", READ_ONCE(h_anon_swappiness));
	length += scnprintf(buf + length, sizeof(buf) - length,
		"free_swap_threshold: %d\n", READ_ONCE(free_swap_threshold));
	return simple_read_from_buffer(buffer, count, offset, buf, length);
}

static const struct proc_ops proc_swappiness_ops = {
	.proc_write = swappiness_write,
	.proc_read = swappiness_read,
	.proc_lseek = default_llseek,
};

static void destroy_swappiness_proc(void)
{
	proc_remove(swappiness_entry);
	swappiness_entry = NULL;
	if (swappiness_root) {
		proc_remove(swappiness_root);
		swappiness_root = NULL;
	}
}

static int __init scene_swappiness_init(void)
{
	int ret;

	swappiness_root = proc_mkdir("mi_mem_swappiness", NULL);
	swappiness_entry = proc_create(swappiness_root ? "swappiness_para" :
		"mi_mem_swappiness/swappiness_para", 0666, swappiness_root,
		&proc_swappiness_ops);
	if (!swappiness_entry) {
		destroy_swappiness_proc();
		return -ENOMEM;
	}
	ret = register_trace_android_vh_tune_swappiness(to_set_swappiness, NULL);
	if (ret) {
		destroy_swappiness_proc();
		return ret;
	}
	return 0;
}

static void __exit scene_swappiness_exit(void)
{
	unregister_trace_android_vh_tune_swappiness(to_set_swappiness, NULL);
	tracepoint_synchronize_unregister();
	destroy_swappiness_proc();
}

module_init(scene_swappiness_init);
module_exit(scene_swappiness_exit);
module_param_named(kswapd_vm_swappiness, h_anon_swappiness, int, 0644);
module_param_named(vm_swappiness, s_anon_swappiness, int, 0644);
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Xiaomi Nezha scene swappiness source candidate");
