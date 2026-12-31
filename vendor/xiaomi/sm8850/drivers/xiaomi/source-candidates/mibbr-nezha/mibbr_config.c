// SPDX-License-Identifier: (BSD-2-Clause OR GPL-2.0)
/* Nezha MIBBR UID policy, derived from the public Dada reconstruction. */
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/rcupdate.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "mibbr_internal.h"

#define MIBBR_UID_MAX 30
#define MIBBR_CONFIG_SIZE 256

struct mibbr_uid_policy {
	struct rcu_head rcu;
	unsigned int count;
	int uid[MIBBR_UID_MAX];
	char text[MIBBR_CONFIG_SIZE];
};

static DEFINE_MUTEX(mibbr_policy_lock);
static struct mibbr_uid_policy __rcu *mibbr_policy;
static struct proc_dir_entry *mibbr_dir;

bool is_mibbr_white_app(int uid)
{
	struct mibbr_uid_policy *policy;
	unsigned int index;
	bool found = false;

	rcu_read_lock();
	policy = rcu_dereference(mibbr_policy);
	if (policy) {
		for (index = 0; index < policy->count; index++) {
			if (policy->uid[index] == uid) {
				found = true;
				break;
			}
		}
	}
	rcu_read_unlock();
	return found;
}

static void mibbr_parse_policy(struct mibbr_uid_policy *policy)
{
	char buffer[MIBBR_CONFIG_SIZE], *cursor, *token;
	int uid;

	strscpy(buffer, policy->text, sizeof(buffer));
	cursor = strim(buffer);
	if (!strcmp(cursor, "clear"))
		return;
	while ((token = strsep(&cursor, ",")) && policy->count < MIBBR_UID_MAX) {
		if (kstrtoint(token, 10, &uid)) {
			pr_warn("mibbr: invalid UID: %s\n", token);
			continue;
		}
		policy->uid[policy->count++] = uid;
	}
}

static ssize_t mibbr_file_read(struct file *file, char __user *buffer,
			       size_t count, loff_t *position)
{
	struct mibbr_uid_policy *policy;
	char text[MIBBR_CONFIG_SIZE];

	rcu_read_lock();
	policy = rcu_dereference(mibbr_policy);
	strscpy(text, policy ? policy->text : "clear\n", sizeof(text));
	rcu_read_unlock();
	return simple_read_from_buffer(buffer, count, position, text, strlen(text));
}

static ssize_t mibbr_file_write(struct file *file, const char __user *buffer,
				size_t count, loff_t *position)
{
	struct mibbr_uid_policy *policy, *old;

	if (count >= MIBBR_CONFIG_SIZE)
		return -EINVAL;
	policy = kzalloc(sizeof(*policy), GFP_KERNEL);
	if (!policy)
		return -ENOMEM;
	if (copy_from_user(policy->text, buffer, count)) {
		kfree(policy);
		return -EFAULT;
	}
	policy->text[count] = '\0';
	mibbr_parse_policy(policy);
	mutex_lock(&mibbr_policy_lock);
	old = rcu_replace_pointer(mibbr_policy, policy,
				 lockdep_is_held(&mibbr_policy_lock));
	mutex_unlock(&mibbr_policy_lock);
	if (old)
		kfree_rcu(old, rcu);
	return count;
}

static const struct proc_ops mibbr_proc_ops = {
	.proc_read = mibbr_file_read,
	.proc_write = mibbr_file_write,
	.proc_lseek = default_llseek,
};

int bbr_config_init(void)
{
	mibbr_dir = proc_mkdir("mibbr", NULL);
	if (!mibbr_dir)
		return -ENOMEM;
	if (!proc_create("config", 0666, mibbr_dir, &mibbr_proc_ops)) {
		proc_remove(mibbr_dir);
		mibbr_dir = NULL;
		return -ENOMEM;
	}
	return 0;
}

void mibbr_config_exit(void)
{
	struct mibbr_uid_policy *old;

	proc_remove(mibbr_dir);
	mibbr_dir = NULL;
	mutex_lock(&mibbr_policy_lock);
	old = rcu_replace_pointer(mibbr_policy, NULL,
				 lockdep_is_held(&mibbr_policy_lock));
	mutex_unlock(&mibbr_policy_lock);
	if (old)
		kfree_rcu(old, rcu);
}
