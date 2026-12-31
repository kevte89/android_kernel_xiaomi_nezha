// SPDX-License-Identifier: GPL-2.0
/* Derived from Xiaomi bixi-v-oss drivers/staging/mi_mem_engine/unfairmem.c. */
#define pr_fmt(fmt) "unfair_mem: " fmt

#include <linux/init.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/rcupdate.h>
#include <linux/sched.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/tracepoint.h>
#include <linux/uaccess.h>
#include <trace/hooks/mm.h>
#include <trace/hooks/vmscan.h>

#define MAX_PIDS 6
#define INPUT_SIZE 128

enum boost_scene {
	SCENE_NONE,
	APP_START_EXIT,
	APP_UX,
};

struct scene_state {
	struct rcu_head rcu;
	int scene;
	pid_t pids[MAX_PIDS];
};

static struct scene_state __rcu *scene_state;
static DEFINE_MUTEX(scene_lock);
static struct proc_dir_entry *mimem_rootdir;
static pid_t msf_pid;

static int matching_scene(void)
{
	const struct scene_state *state;
	int scene = SCENE_NONE;
	int i;

	rcu_read_lock();
	state = rcu_dereference(scene_state);
	if (!state || (state->scene != APP_START_EXIT && state->scene != APP_UX))
		goto out;

	for (i = 0; i < MAX_PIDS && state->pids[i]; i++) {
		if (state->pids[i] == current->pid) {
			scene = state->scene;
			break;
		}
	}
out:
	rcu_read_unlock();
	return scene;
}

static void mi_get_page_wmark_boost(void *unused, unsigned int alloc_flags,
				   unsigned long *page_wmark)
{
	int scene = matching_scene();

	if (scene == APP_START_EXIT)
		*page_wmark -= *page_wmark / 4;
	else if (scene == APP_UX)
		*page_wmark -= *page_wmark / 8;
	else
		*page_wmark += *page_wmark / 8;
}

static void try_shrink_skip(void *unused, gfp_t gfp_mask, int nid,
			    struct mem_cgroup *memcg, int priority, bool *bypass)
{
	if (matching_scene() != SCENE_NONE)
		*bypass = true;
}

static int mimem_scene_show(struct seq_file *m, void *v)
{
	struct scene_state snapshot;
	const struct scene_state *state;
	int i;

	rcu_read_lock();
	state = rcu_dereference(scene_state);
	snapshot.scene = state->scene;
	memcpy(snapshot.pids, state->pids, sizeof(snapshot.pids));
	rcu_read_unlock();

	seq_printf(m, "BOOST_SCENE: %d\n", snapshot.scene);
	seq_printf(m, "%lu PID Array:\n", ARRAY_SIZE(snapshot.pids));
	for (i = 0; i < MAX_PIDS && snapshot.pids[i]; i++)
		seq_printf(m, "%d ", snapshot.pids[i]);
	seq_putc(m, '\n');
	return 0;
}

static int mimem_scene_open(struct inode *inode, struct file *file)
{
	return single_open(file, mimem_scene_show, NULL);
}

static void publish_scene(struct scene_state *state)
{
	struct scene_state *old;

	old = rcu_replace_pointer(scene_state, state, lockdep_is_held(&scene_lock));
	kfree_rcu(old, rcu);
}

static ssize_t mimem_scene_write(struct file *file, const char __user *ubuf,
				size_t count, loff_t *ppos)
{
	struct scene_state *state;
	char buf[INPUT_SIZE];
	int values[MAX_PIDS] = { 0 };
	int scene, parsed, i, nr;
	ssize_t ret = count;

	if (count >= sizeof(buf) - 1)
		return -ENOSPC;
	if (copy_from_user(buf, ubuf, count))
		return -EFAULT;
	buf[count] = '\0';
	if (sscanf(buf, "%d", &scene) != 1)
		return -EINVAL;

	state = kzalloc(sizeof(*state), GFP_KERNEL);
	if (!state)
		return -ENOMEM;
	state->scene = scene;

	mutex_lock(&scene_lock);
	if (scene == APP_START_EXIT || scene == APP_UX) {
		parsed = sscanf(buf, "%d %d %d %d %d %d", &values[0],
				&values[1], &values[2], &values[3],
				&values[4], &values[5]);
		if (parsed < 2) {
			state->scene = SCENE_NONE;
			ret = -ENOSPC;
			goto publish;
		}

		/* Pack the list from slot zero: readers stop at its first zero. */
		nr = 0;
		if (msf_pid)
			state->pids[nr++] = msf_pid;
		for (i = 1; i < parsed && nr < MAX_PIDS; i++)
			if (values[i])
				state->pids[nr++] = values[i];
	} else {
		const struct scene_state *old;

		old = rcu_dereference_protected(scene_state,
						lockdep_is_held(&scene_lock));
		memcpy(state->pids, old->pids, sizeof(state->pids));
		if (msf_pid)
			state->pids[0] = msf_pid;
	}
publish:
	publish_scene(state);
	mutex_unlock(&scene_lock);
	return ret;
}

static int mimem_sf_pid_show(struct seq_file *m, void *v)
{
	seq_puts(m, "surfaceflinger PID :\n");
	seq_printf(m, "%d \n", READ_ONCE(msf_pid));
	return 0;
}

static int mimem_sf_pid_open(struct inode *inode, struct file *file)
{
	return single_open(file, mimem_sf_pid_show, NULL);
}

static ssize_t mimem_sf_pid_write(struct file *file, const char __user *ubuf,
				 size_t count, loff_t *ppos)
{
	char buf[INPUT_SIZE];
	int pid;

	if (count >= sizeof(buf) - 1)
		return -ENOSPC;
	if (copy_from_user(buf, ubuf, count))
		return -EFAULT;
	buf[count] = '\0';
	if (sscanf(buf, "%d ", &pid) != 1)
		return -EINVAL;

	mutex_lock(&scene_lock);
	WRITE_ONCE(msf_pid, pid);
	mutex_unlock(&scene_lock);
	return count;
}

static const struct proc_ops scene_tid_proc_fops = {
	.proc_open = mimem_scene_open,
	.proc_read = seq_read,
	.proc_write = mimem_scene_write,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static const struct proc_ops sf_pid_proc_fops = {
	.proc_open = mimem_sf_pid_open,
	.proc_read = seq_read,
	.proc_write = mimem_sf_pid_write,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static int __init unfair_mem_init(void)
{
	struct scene_state *state;
	int ret;

	state = kzalloc(sizeof(*state), GFP_KERNEL);
	if (!state)
		return -ENOMEM;
	rcu_assign_pointer(scene_state, state);
	mimem_rootdir = proc_mkdir("mi_mem_engine", NULL);
	if (!mimem_rootdir)
		goto err_state;
	if (!proc_create("scene_tid", 0664, mimem_rootdir, &scene_tid_proc_fops) ||
	    !proc_create("sf_pid", 0664, mimem_rootdir, &sf_pid_proc_fops))
		goto err_proc;

	ret = register_trace_android_vh_get_page_wmark(mi_get_page_wmark_boost, NULL);
	if (ret)
		goto err_hooks;
	ret = register_trace_android_vh_shrink_slab_bypass(try_shrink_skip, NULL);
	if (!ret)
		return 0;
	unregister_trace_android_vh_get_page_wmark(mi_get_page_wmark_boost, NULL);
	tracepoint_synchronize_unregister();
err_hooks:
	proc_remove(mimem_rootdir);
	kfree(rcu_dereference_protected(scene_state, 1));
	return ret;
err_proc:
	proc_remove(mimem_rootdir);
err_state:
	kfree(rcu_dereference_protected(scene_state, 1));
	return -ENOMEM;
}

static void __exit unfair_mem_exit(void)
{
	proc_remove(mimem_rootdir);
	unregister_trace_android_vh_get_page_wmark(mi_get_page_wmark_boost, NULL);
	unregister_trace_android_vh_shrink_slab_bypass(try_shrink_skip, NULL);
	tracepoint_synchronize_unregister();
	kfree(rcu_dereference_protected(scene_state, 1));
}

module_init(unfair_mem_init);
module_exit(unfair_mem_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("huzhongyang");
MODULE_DESCRIPTION("Xiaomi scene memory watermark policy");
