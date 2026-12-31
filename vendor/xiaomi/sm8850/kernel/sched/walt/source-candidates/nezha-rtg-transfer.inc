/* SPDX-License-Identifier: GPL-2.0-only */
/* Included after the paired WALT group, runqueue and accounting helpers. */
int __sched_set_group_id_rtg(struct task_struct *p, unsigned int group_id)
{
	struct walt_task_struct *wts = (void *)android_task_vendor_data(p);
	struct walt_related_thread_group *src, *dst;
	struct rq_flags rf;
	struct rq *rq;
	unsigned long flags;
	u64 wallclock;
	int ret = 0;

	if (group_id >= MAX_NUM_CGROUP_COLOC_ID ||
	    unlikely(!walt_flag_test(p, WALT_INIT_BIT)))
		return -EINVAL;

	raw_spin_lock_irqsave(&p->pi_lock, flags);
	if (p->flags & PF_EXITING) {
		ret = -EINVAL;
		goto unlock_task;
	}
	write_lock(&related_thread_group_lock);
	src = task_related_thread_group(p);
	if (src && !group_id) {
		if (src->id != DEFAULT_CGROUP_COLOC_ID && uclamp_task_colocated(p))
			group_id = DEFAULT_CGROUP_COLOC_ID;
		else {
			remove_task_from_group(p);
			goto unlock_groups;
		}
	}
	dst = group_id ? lookup_related_thread_group(group_id) : NULL;
	if (group_id && !dst) {
		ret = -EINVAL;
		goto unlock_groups;
	}
	if (src == dst)
		goto unlock_groups;
	if (!src) {
		if (list_empty(&dst->list))
			list_add(&dst->list, &active_related_thread_groups);
		ret = add_task_to_group(p, dst);
		goto unlock_groups;
	}
	if (!dst) {
		remove_task_from_group(p);
		goto unlock_groups;
	}

	/* The group write lock serializes both directions of a direct transfer. */
	raw_spin_lock(&src->lock);
	raw_spin_lock_nested(&dst->lock, SINGLE_DEPTH_NESTING);
	rq = __task_rq_lock(p, &rf);
	wallclock = walt_sched_clock();
	transfer_busy_time(rq, src, p, REM_TASK, wallclock);
	list_del_init(&wts->grp_list);
	rcu_assign_pointer(wts->grp, NULL);
	if (!list_empty(&src->tasks))
		_set_preferred_cluster(src, wallclock);
	else if (src->id != DEFAULT_CGROUP_COLOC_ID)
		list_del_init(&src->list);

	if (list_empty(&dst->list))
		list_add(&dst->list, &active_related_thread_groups);
	wallclock = walt_sched_clock();
	transfer_busy_time(rq, dst, p, ADD_TASK, wallclock);
	list_add(&wts->grp_list, &dst->tasks);
	rcu_assign_pointer(wts->grp, dst);
	_set_preferred_cluster(dst, wallclock);
	__task_rq_unlock(rq, &rf);
	raw_spin_unlock(&dst->lock);
	raw_spin_unlock(&src->lock);

unlock_groups:
	write_unlock(&related_thread_group_lock);
unlock_task:
	raw_spin_unlock_irqrestore(&p->pi_lock, flags);
	return ret;
}

static int plat_sched_set_group_id_wrap(struct task_struct *p,
				       unsigned int group_id)
{
	if (group_id == DEFAULT_CGROUP_COLOC_ID)
		return -EINVAL;
	return __sched_set_group_id_rtg(p, group_id);
}

static bool cpu_halted_func(int cpu)
{
	return cpu_halted(cpu);
}

static struct cpumask *get_cpu_halt_mask(void)
{
	return cpu_halt_mask;
}

static int find_idle_cpu_in_freq_domain(int cpu)
{
	struct walt_rq *wrq = &per_cpu(walt_rq, cpu);
	int candidate;

	for_each_cpu(candidate, &wrq->freq_domain_cpumask) {
		if (available_idle_cpu(candidate))
			return candidate;
	}
	return -1;
}

static int walt_register_nezha_platform(void)
{
	static const struct {
		unsigned int command;
		void *function;
	} functions[] = {
		{ FUNC_SCHED_SET_GROUP_ID, plat_sched_set_group_id_wrap },
		{ FUNC_SCHED_GET_GROUP_ID, sched_get_group_id },
		{ FUNC_TASK_UTIL, task_util },
		{ FUNC_CPU_HALTED, cpu_halted_func },
		{ FUNC_CPU_HALT_MASK, get_cpu_halt_mask },
		{ FUNC_CAPACITY_ORIG_OF, capacity_orig_of },
		{ FUNC_IS_MAX_POSSIBLE_CLUSTER_CPU, is_max_possible_cluster_cpu },
		{ FUNC_FIND_IDLE_CPU_IN_FREQ_DOMAIN, find_idle_cpu_in_freq_domain },
		{ FUNC_LOOKUP_RELATED_THREAD_GROUP, lookup_related_thread_group },
	};
	unsigned int i;
	int ret;

	for (i = 0; i < ARRAY_SIZE(functions); i++) {
		ret = register_plat_func(functions[i].command, functions[i].function);
		if (ret)
			goto rollback;
	}
	return 0;

rollback:
	while (i--)
		unregister_plat_func(functions[i].command);
	return ret;
}
