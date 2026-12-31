// SPDX-License-Identifier: GPL-2.0
/*
 * Nezha platform dispatch, adapted from the GPL reconstruction documented
 * in README.md and the retained OS4.0.5.0 module.
 */
#include "plat_common.h"

#include <linux/rcupdate.h>

struct plat_hook_entry {
	unsigned int command;
	void __rcu *function;
};

static struct plat_hook_entry plat_hooks[PLAT_HOOK_MAX_NR];
static DECLARE_RWSEM(plat_registry_lock);

int register_plat_func(unsigned int cmd, void *func)
{
	unsigned int slot = cmd & 0xff;
	void *old;

	if (slot >= ARRAY_SIZE(plat_hooks) || !func)
		return -EINVAL;
	down_write(&plat_registry_lock);
	old = rcu_access_pointer(plat_hooks[slot].function);
	if (old)
		pr_err("register %u conflict\n", cmd);
	plat_hooks[slot].command = cmd;
	rcu_assign_pointer(plat_hooks[slot].function, func);
	up_write(&plat_registry_lock);
	if (old && old != func)
		synchronize_rcu();
	return 0;
}
EXPORT_SYMBOL_GPL(register_plat_func);

int unregister_plat_func(unsigned int cmd)
{
	unsigned int slot = cmd & 0xff;

	if (slot >= ARRAY_SIZE(plat_hooks))
		return -EINVAL;
	down_write(&plat_registry_lock);
	if (!rcu_access_pointer(plat_hooks[slot].function) ||
	    plat_hooks[slot].command != cmd)
		pr_err("unregister %u conflict\n", cmd);
	plat_hooks[slot].command = 0;
	RCU_INIT_POINTER(plat_hooks[slot].function, NULL);
	up_write(&plat_registry_lock);
	synchronize_rcu();
	return 0;
}
EXPORT_SYMBOL_GPL(unregister_plat_func);

int plat_sched_set_group_id(struct task_struct *p, unsigned int grp_id)
{
	int (*fn)(struct task_struct *, unsigned int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[1].function);
	if (fn) {
		int result = fn(p, grp_id);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return 0;
}
EXPORT_SYMBOL_GPL(plat_sched_set_group_id);

unsigned int plat_sched_get_group_id(struct task_struct *p)
{
	unsigned int (*fn)(struct task_struct *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[2].function);
	if (fn) {
		unsigned int result = fn(p);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return 0;
}
EXPORT_SYMBOL_GPL(plat_sched_get_group_id);

unsigned long plat_task_util(struct task_struct *p)
{
	unsigned long (*fn)(struct task_struct *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[3].function);
	if (fn) {
		unsigned long result = fn(p);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return 0;
}
EXPORT_SYMBOL_GPL(plat_task_util);

bool plat_cpu_halted(int cpu)
{
	bool (*fn)(int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[4].function);
	if (fn) {
		bool result = fn(cpu);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return false;
}
EXPORT_SYMBOL_GPL(plat_cpu_halted);

struct cpumask * plat_cpu_halt_mask(void)
{
	static struct cpumask empty_mask;
	struct cpumask * (*fn)(void);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[5].function);
	if (fn) {
		struct cpumask * result = fn();

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return &empty_mask;
}
EXPORT_SYMBOL_GPL(plat_cpu_halt_mask);

unsigned long plat_capacity_orig_of(int cpu)
{
	unsigned long (*fn)(int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[6].function);
	if (fn) {
		unsigned long result = fn(cpu);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return 0;
}
EXPORT_SYMBOL_GPL(plat_capacity_orig_of);

bool plat_is_max_possible_cluster_cpu(int cpu)
{
	bool (*fn)(int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[7].function);
	if (fn) {
		bool result = fn(cpu);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return false;
}
EXPORT_SYMBOL_GPL(plat_is_max_possible_cluster_cpu);

int plat_find_idle_cpu_in_freq_domain(int cpu)
{
	int (*fn)(int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[8].function);
	if (fn) {
		int result = fn(cpu);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return -1;
}
EXPORT_SYMBOL_GPL(plat_find_idle_cpu_in_freq_domain);

void plat_get_group_prefer_cpus(struct task_struct *p, struct cpumask *prefer_cpus)
{
	void (*fn)(struct task_struct *, struct cpumask *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[9].function);
	if (fn) {
		fn(p, prefer_cpus);
		rcu_read_unlock();
		return;
	}
	rcu_read_unlock();
	cpumask_setall(prefer_cpus);
}
EXPORT_SYMBOL_GPL(plat_get_group_prefer_cpus);

unsigned long plat_get_group_prefer_util(struct task_struct *p)
{
	unsigned long (*fn)(struct task_struct *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[10].function);
	if (fn) {
		unsigned long result = fn(p);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return 0;
}
EXPORT_SYMBOL_GPL(plat_get_group_prefer_util);

void plat_core_ctl_update(void)
{
	void (*fn)(void);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[11].function);
	if (fn)
		fn();
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_core_ctl_update);

struct walt_related_thread_group * plat_lookup_related_thread_group(unsigned int grp_id)
{
	struct walt_related_thread_group * (*fn)(unsigned int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[12].function);
	if (fn) {
		struct walt_related_thread_group * result = fn(grp_id);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return NULL;
}
EXPORT_SYMBOL_GPL(plat_lookup_related_thread_group);

void plat_mi_game_task_fork(struct task_struct *p)
{
	void (*fn)(struct task_struct *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[18].function);
	if (fn)
		fn(p);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_mi_game_task_fork);

void plat_free_mi_task_struct(struct task_struct *p)
{
	void (*fn)(struct task_struct *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[21].function);
	if (fn)
		fn(p);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_free_mi_task_struct);

void plat_mi_game_scheduler_tick(struct rq *rq)
{
	void (*fn)(struct rq *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[19].function);
	if (fn)
		fn(rq);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_mi_game_scheduler_tick);

void plat_mi_game_find_energy_hook(struct task_struct *p, bool *need_idle)
{
	void (*fn)(struct task_struct *, bool *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[13].function);
	if (fn)
		fn(p, need_idle);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_mi_game_find_energy_hook);

void plat_update_pkg_load(struct task_struct *p, int a, int b, u64 wallclock, u64 c)
{
	void (*fn)(struct task_struct *, int, int, u64, u64);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[14].function);
	if (fn)
		fn(p, a, b, wallclock, c);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_update_pkg_load);

void plat_mi_game_walt_get_indicies(struct task_struct *p, int *order_index, int *end_index, int num_sched_clusters, bool *skip_walt_indicies, bool *energy_eval_needed)
{
	void (*fn)(struct task_struct *, int *, int *, int, bool *, bool *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[15].function);
	if (fn)
		fn(p, order_index, end_index, num_sched_clusters, skip_walt_indicies, energy_eval_needed);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_mi_game_walt_get_indicies);

void plat_game_get_ravg_window(unsigned int old_ravg_window)
{
	void (*fn)(unsigned int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[16].function);
	if (fn)
		fn(old_ravg_window);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_game_get_ravg_window);

void plat_mi_set_next_freq(void *nouse, unsigned long a, unsigned long b, unsigned long c, unsigned long *d, struct cpufreq_policy *policy, bool *e, unsigned int adaptive_low_freq, unsigned int adaptive_high_freq, unsigned int f)
{
	void (*fn)(void *, unsigned long, unsigned long, unsigned long, unsigned long *, struct cpufreq_policy *, bool *, unsigned int, unsigned int, unsigned int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[17].function);
	if (fn)
		fn(nouse, a, b, c, d, policy, e, adaptive_low_freq, adaptive_high_freq, f);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_mi_set_next_freq);

int plat_game_choose_cpu_fastpath(struct task_struct *p, struct metis_choose_cpu_args *metis_args, bool *should_skip)
{
	int (*fn)(struct task_struct *, struct metis_choose_cpu_args *, bool *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[20].function);
	if (fn) {
		int result = fn(p, metis_args, should_skip);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return 0;
}
EXPORT_SYMBOL_GPL(plat_game_choose_cpu_fastpath);

void plat_update_frame_load(struct task_struct *p, struct rq *rq, unsigned int fstat, u64 wallclock, u64 b, int c)
{
	void (*fn)(struct task_struct *, struct rq *, unsigned int, u64, u64, int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[35].function);
	if (fn)
		fn(p, rq, fstat, wallclock, b, c);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_update_frame_load);

int plat_flt_enable(void)
{
	int (*fn)(void);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[36].function);
	if (fn) {
		int result = fn();

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return 0;
}
EXPORT_SYMBOL_GPL(plat_flt_enable);

void plat_get_wakeup_info(struct task_struct *p)
{
	void (*fn)(struct task_struct *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[37].function);
	if (fn)
		fn(p);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_get_wakeup_info);

void plat_mi_game_schedule(struct task_struct *prev, struct task_struct *next, struct rq *rq)
{
	void (*fn)(struct task_struct *, struct task_struct *, struct rq *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[40].function);
	if (fn)
		fn(prev, next, rq);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_mi_game_schedule);

int plat_game_choose_exclusive_cpus(struct task_struct *p)
{
	int (*fn)(struct task_struct *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[22].function);
	if (fn) {
		int result = fn(p);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return -1;
}
EXPORT_SYMBOL_GPL(plat_game_choose_exclusive_cpus);

int plat_game_choose_cpu(struct task_struct *p)
{
	int (*fn)(struct task_struct *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[23].function);
	if (fn) {
		int result = fn(p);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return -1;
}
EXPORT_SYMBOL_GPL(plat_game_choose_cpu);

bool plat_game_skip_cpus(struct cpumask *mi_game_reserve_cpus)
{
	bool (*fn)(struct cpumask *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[24].function);
	if (fn) {
		bool result = fn(mi_game_reserve_cpus);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return false;
}
EXPORT_SYMBOL_GPL(plat_game_skip_cpus);

bool plat_game_skip_cpus_rt(struct task_struct *p, struct cpumask *mi_game_reserve_cpus)
{
	bool (*fn)(struct task_struct *, struct cpumask *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[25].function);
	if (fn) {
		bool result = fn(p, mi_game_reserve_cpus);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return false;
}
EXPORT_SYMBOL_GPL(plat_game_skip_cpus_rt);

bool plat_game_should_skip_cpu_rt(struct task_struct *p, int cpu)
{
	bool (*fn)(struct task_struct *, int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[26].function);
	if (fn) {
		bool result = fn(p, cpu);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return false;
}
EXPORT_SYMBOL_GPL(plat_game_should_skip_cpu_rt);

bool plat_game_should_skip_migrate(struct task_struct *p, int cpu)
{
	bool (*fn)(struct task_struct *, int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[27].function);
	if (fn) {
		bool result = fn(p, cpu);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return false;
}
EXPORT_SYMBOL_GPL(plat_game_should_skip_migrate);

void plat_mi_force_update_freq(unsigned int freq)
{
	void (*fn)(unsigned int);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[38].function);
	if (fn)
		fn(freq);
	rcu_read_unlock();
}
EXPORT_SYMBOL_GPL(plat_mi_force_update_freq);

bool plat_enable_gpsync(void)
{
	bool (*fn)(void);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[39].function);
	if (fn) {
		bool result = fn();

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return false;
}
EXPORT_SYMBOL_GPL(plat_enable_gpsync);

bool plat_game_check_rt(struct task_struct *p)
{
	bool (*fn)(struct task_struct *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[28].function);
	if (fn) {
		bool result = fn(p);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return false;
}
EXPORT_SYMBOL_GPL(plat_game_check_rt);

bool plat_game_vip_check(struct task_struct *p)
{
	bool (*fn)(struct task_struct *);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[29].function);
	if (fn) {
		bool result = fn(p);

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return false;
}
EXPORT_SYMBOL_GPL(plat_game_vip_check);

int plat_migt_enable(void)
{
	int (*fn)(void);

	rcu_read_lock();
	fn = rcu_dereference(plat_hooks[30].function);
	if (fn) {
		int result = fn();

		rcu_read_unlock();
		return result;
	}
	rcu_read_unlock();
	return 0;
}
EXPORT_SYMBOL_GPL(plat_migt_enable);
