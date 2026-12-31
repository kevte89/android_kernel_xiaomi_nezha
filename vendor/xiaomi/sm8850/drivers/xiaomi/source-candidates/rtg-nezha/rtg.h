/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _NEZHA_RTG_H_
#define _NEZHA_RTG_H_

#include <linux/ioctl.h>
#include <linux/sched/walt.h>
#include <linux/types.h>

#include "../plat-common-nezha/plat_common.h"
#include "../../perf_actuator/perf_actuator.h"

#if !IS_ENABLED(CONFIG_NEZHA_OS_CPU_SOURCE)
#error "Nezha RTG requires the paired WALT source structures"
#endif
#if !IS_ENABLED(CONFIG_GKI_DYNAMIC_TASK_STRUCT_SIZE)
#error "Nezha RTG requires the paired dynamic WALT task allocation"
#endif

#define RTG_DEFAULT_COLOC_ID 1
#define RTG_GROUP_COUNT 20
#define RTG_TASK_ARRAY_MAX 15

struct rtg_task_arg {
	int pid;
	int grp_id;
};

struct rtg_task_array_arg {
	int grp_id;
	unsigned int nr;
	int pid[RTG_TASK_ARRAY_MAX];
};

struct rtg_cpus_arg {
	int grp_id;
	unsigned int cpus;
};

struct rtg_util_arg {
	int grp_id;
	unsigned int util;
};

#define PERF_ACTUATOR_SET_TASK_RTG _IOW('x', 2, struct rtg_task_arg)
#define PERF_ACTUATOR_SET_TASK_ARRAY_RTG _IOW('x', 0x25, struct rtg_task_array_arg)
#define PERF_ACTUATOR_SET_RTG_CPUS _IOW('x', 3, struct rtg_cpus_arg)
#define PERF_ACTUATOR_SET_RTG_UTIL _IOW('x', 4, struct rtg_util_arg)
#define PERF_ACTUATOR_CLEAR_RTG _IOW('x', 7, unsigned int)

struct walt_related_thread_group *get_related_thread_group(unsigned int id);
void os_cpu_get_group_prefer_cpus(struct task_struct *task, struct cpumask *mask);
unsigned long os_cpu_get_group_prefer_util(struct task_struct *task);
bool os_cpu_is_task_prefer_cpu(struct task_struct *task, unsigned int cpu);
bool os_cpu_can_migrate_task(struct task_struct *task, unsigned int src,
			     unsigned int dst);
void os_cpu_init_rtg_grp_prefer_cpus(u8 cpus);

#endif
