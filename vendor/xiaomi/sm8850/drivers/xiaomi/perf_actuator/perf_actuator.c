// SPDX-License-Identifier: GPL-2.0-only
/* Nezha adaptation of the performance registries documented in README.md. */

#define pr_fmt(fmt) "perf_actuator: " fmt

#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/ioctl.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/rwsem.h>

#include "perf_actuator.h"

#define PERF_COMMANDS 43
#define FBT_COMMANDS 12
#define PERF_MAGIC 0x78

struct perf_entry {
	unsigned int cmd;
	PERF_ACTUATOR_FUNC func;
};

static struct perf_entry perf_table[PERF_COMMANDS];
static struct perf_entry fbt_table[FBT_COMMANDS];
static DECLARE_RWSEM(perf_lock);
static DECLARE_RWSEM(fbt_lock);

static int register_handler(struct perf_entry *table, unsigned int count,
			    struct rw_semaphore *lock, unsigned int cmd,
			    PERF_ACTUATOR_FUNC func)
{
	unsigned int idx = _IOC_NR(cmd);

	if (idx >= count || !func)
		return -EINVAL;

	down_write(lock);
	if (table[idx].func)
		pr_err("register %u conflict\n", cmd);
	table[idx].cmd = cmd;
	table[idx].func = func;
	up_write(lock);

	return 0;
}

static int unregister_handler(struct perf_entry *table, unsigned int count,
			      struct rw_semaphore *lock, unsigned int cmd)
{
	unsigned int idx = _IOC_NR(cmd);

	if (idx >= count)
		return -EINVAL;

	down_write(lock);
	if (!table[idx].func || table[idx].cmd != cmd)
		pr_err("unregister %u conflict\n", cmd);
	table[idx].cmd = 0;
	table[idx].func = NULL;
	up_write(lock);

	return 0;
}

int register_perf_actuator(unsigned int cmd, PERF_ACTUATOR_FUNC func)
{
	return register_handler(perf_table, PERF_COMMANDS, &perf_lock, cmd, func);
}
EXPORT_SYMBOL_GPL(register_perf_actuator);

int unregister_perf_actuator(unsigned int cmd)
{
	return unregister_handler(perf_table, PERF_COMMANDS, &perf_lock, cmd);
}
EXPORT_SYMBOL_GPL(unregister_perf_actuator);

int register_xr_fbt(unsigned int cmd, XR_FBT_FUNC func)
{
	return register_handler(fbt_table, FBT_COMMANDS, &fbt_lock, cmd, func);
}
EXPORT_SYMBOL_GPL(register_xr_fbt);

int unregister_xr_fbt(unsigned int cmd)
{
	return unregister_handler(fbt_table, FBT_COMMANDS, &fbt_lock, cmd);
}
EXPORT_SYMBOL_GPL(unregister_xr_fbt);

static long dispatch_ioctl(struct perf_entry *table, unsigned int count,
			   struct rw_semaphore *lock, unsigned int cmd,
			   unsigned long arg)
{
	unsigned int idx = _IOC_NR(cmd);
	void __user *uarg = (void __user *)arg;
	long ret;

	if (!uarg) {
		pr_err("invalid user uarg\n");
		return -EINVAL;
	}
	if (_IOC_TYPE(cmd) != PERF_MAGIC) {
		pr_err("invalid magic %u\n", _IOC_TYPE(cmd));
		return -EINVAL;
	}
	if (idx >= count) {
		pr_err("invalid cmd, %u >= %u\n", idx, count);
		return -ERANGE;
	}

	down_read(lock);
	if (!table[idx].func || table[idx].cmd != cmd) {
		pr_err("idx %u, cmd %u not match or not registered\n", idx, cmd);
		ret = -ENOENT;
	} else {
		ret = table[idx].func(uarg);
	}
	up_read(lock);

	return ret;
}

static long perf_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	pr_info("perf_actuator_ioctl idx %u\n", _IOC_NR(cmd));
	return dispatch_ioctl(perf_table, PERF_COMMANDS, &perf_lock, cmd, arg);
}

static long fbt_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	return dispatch_ioctl(fbt_table, FBT_COMMANDS, &fbt_lock, cmd, arg);
}

static const struct file_operations perf_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = perf_ioctl,
};

static const struct file_operations fbt_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = fbt_ioctl,
};

static struct miscdevice perf_device = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "xr_perf_actuator",
	.fops = &perf_fops,
};

static struct miscdevice fbt_device = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "xr_fbt",
	.fops = &fbt_fops,
};

static int __init perf_actuator_init(void)
{
	int ret;

	ret = misc_register(&perf_device);
	if (ret)
		return ret;

	ret = misc_register(&fbt_device);
	if (ret) {
		misc_deregister(&perf_device);
		return ret;
	}

	pr_info("init success\n");
	return 0;
}

static void __exit perf_actuator_exit(void)
{
	misc_deregister(&fbt_device);
	misc_deregister(&perf_device);
}

module_init(perf_actuator_init);
module_exit(perf_actuator_exit);
MODULE_LICENSE("GPL");
