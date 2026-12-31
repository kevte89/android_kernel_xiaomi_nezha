/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _NEZHA_PLAT_COMMON_H_
#define _NEZHA_PLAT_COMMON_H_

#include <linux/cgroup.h>
#include <linux/cpumask.h>
#include <linux/module.h>
#include <linux/rwsem.h>
#include <linux/sched.h>

struct walt_related_thread_group;
struct metis_choose_cpu_args;
struct cpufreq_policy;
struct rq;

enum nezha_platform_function {
	FUNC_SCHED_SET_GROUP_ID = 1,
	FUNC_SCHED_GET_GROUP_ID = 2,
	FUNC_TASK_UTIL = 3,
	FUNC_CPU_HALTED = 4,
	FUNC_CPU_HALT_MASK = 5,
	FUNC_CAPACITY_ORIG_OF = 6,
	FUNC_IS_MAX_POSSIBLE_CLUSTER_CPU = 7,
	FUNC_FIND_IDLE_CPU_IN_FREQ_DOMAIN = 8,
	FUNC_GET_GROUP_PREFER_CPUS = 9,
	FUNC_GET_GROUP_PREFER_UTIL = 10,
	FUNC_CORE_CTL_UPDATE = 11,
	FUNC_LOOKUP_RELATED_THREAD_GROUP = 12,
	FUNC_MI_GAME_FIND_ENERGY_HOOK = 13,
	FUNC_MIGT_HOOK = 14,
	FUNC_MI_GAME_WALT_GET_INDICIES = 15,
	FUNC_GAME_GET_RAVG_WINDOW = 16,
	FUNC_MI_SET_NEXT_FREQ = 17,
	FUNC_MI_GAME_TASK_FORK = 18,
	FUNC_MI_GAME_SCHEDULER_TICK = 19,
	FUNC_MI_GAME_CHOOSE_CPU_FASTPATH = 20,
	FUNC_FREE_MI_TASK_STRUCT = 21,
	FUNC_MI_GAME_CHOOSE_EXCLUSIVE_CPUS = 22,
	FUNC_MI_GAME_CHOOSE_CPU = 23,
	FUNC_MI_GAME_SKIP_CPUS = 24,
	FUNC_MI_GAME_SKIP_CPUS_RT = 25,
	FUNC_MI_GAME_SHOULD_SKIP_CPU_RT = 26,
	FUNC_MI_GAME_SHOULD_SKIP_MIGRATE = 27,
	FUNC_MI_GAME_CHECK_RT = 28,
	FUNC_MI_GAME_VIP_CHECK = 29,
	FUNC_MIGT_ENABLE = 30,
	FUNC_UPDATE_FRAME_LOAD = 35,
	FUNC_FLT_ENABLE = 36,
	FUNC_GET_WAKEUP_INFO = 37,
	FUNC_MI_FORCE_UPDATE_FREQ = 38,
	FUNC_ENABLE_GPUSYNC = 39,
	FUNC_MI_GAME_SCHEDULE = 40,
	PLAT_HOOK_MAX_NR = 41,
};

int register_plat_func(unsigned int cmd, void *func);
int unregister_plat_func(unsigned int cmd);
int plat_sched_set_group_id(struct task_struct *p, unsigned int grp_id);
unsigned int plat_sched_get_group_id(struct task_struct *p);
unsigned long plat_task_util(struct task_struct *p);
bool plat_cpu_halted(int cpu);
struct cpumask * plat_cpu_halt_mask(void);
unsigned long plat_capacity_orig_of(int cpu);
bool plat_is_max_possible_cluster_cpu(int cpu);
int plat_find_idle_cpu_in_freq_domain(int cpu);
void plat_get_group_prefer_cpus(struct task_struct *p, struct cpumask *prefer_cpus);
unsigned long plat_get_group_prefer_util(struct task_struct *p);
void plat_core_ctl_update(void);
struct walt_related_thread_group * plat_lookup_related_thread_group(unsigned int grp_id);
void plat_mi_game_task_fork(struct task_struct *p);
void plat_free_mi_task_struct(struct task_struct *p);
void plat_mi_game_scheduler_tick(struct rq *rq);
void plat_mi_game_find_energy_hook(struct task_struct *p, bool *need_idle);
void plat_update_pkg_load(struct task_struct *p, int a, int b, u64 wallclock, u64 c);
void plat_mi_game_walt_get_indicies(struct task_struct *p, int *order_index, int *end_index, int num_sched_clusters, bool *skip_walt_indicies, bool *energy_eval_needed);
void plat_game_get_ravg_window(unsigned int old_ravg_window);
void plat_mi_set_next_freq(void *nouse, unsigned long a, unsigned long b, unsigned long c, unsigned long *d, struct cpufreq_policy *policy, bool *e, unsigned int adaptive_low_freq, unsigned int adaptive_high_freq, unsigned int f);
int plat_game_choose_cpu_fastpath(struct task_struct *p, struct metis_choose_cpu_args *metis_args, bool *should_skip);
void plat_update_frame_load(struct task_struct *p, struct rq *rq, unsigned int fstat, u64 wallclock, u64 b, int c);
int plat_flt_enable(void);
void plat_get_wakeup_info(struct task_struct *p);
void plat_mi_game_schedule(struct task_struct *prev, struct task_struct *next, struct rq *rq);
int plat_game_choose_exclusive_cpus(struct task_struct *p);
int plat_game_choose_cpu(struct task_struct *p);
bool plat_game_skip_cpus(struct cpumask *mi_game_reserve_cpus);
bool plat_game_skip_cpus_rt(struct task_struct *p, struct cpumask *mi_game_reserve_cpus);
bool plat_game_should_skip_cpu_rt(struct task_struct *p, int cpu);
bool plat_game_should_skip_migrate(struct task_struct *p, int cpu);
void plat_mi_force_update_freq(unsigned int freq);
bool plat_enable_gpsync(void);
bool plat_game_check_rt(struct task_struct *p);
bool plat_game_vip_check(struct task_struct *p);
int plat_migt_enable(void);
void plat_init_sched_cgroup_id(struct cgroup_subsys_state *css);
bool plat_is_relaxed_rt(struct task_struct *task);
void plat_try_to_wake_up_begin(void *unused, struct task_struct *task,
                               unsigned int state, int *wake_flags);
void plat_fix_timer_slack_fork(void *unused, struct task_struct *task);
#endif
