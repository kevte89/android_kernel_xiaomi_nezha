// SPDX-License-Identifier: GPL-2.0
/* CPQ block-cgroup policy. See provenance.json for the source references. */
#include <linux/cgroup.h>
#include <linux/cpuset.h>
#include <linux/rcupdate.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>

#include "cpq.h"

static struct cpq_cgroup *cpq_cgroup(struct blkcg *blkcg)
{
	struct blkcg_policy_data *cpd = blkcg_to_cpd(blkcg, &cpq_policy);

	return cpd ? container_of(cpd, struct cpq_cgroup, cpd) : NULL;
}

static struct cpq_group *cpq_group(struct blkcg_gq *blkg)
{
	struct blkg_policy_data *pd = blkg_to_pd(blkg, &cpq_policy);

	return pd ? container_of(pd, struct cpq_group, pd) : NULL;
}

static const char *cpq_basename(struct kernfs_node *kn, char *path, size_t size)
{
	char *slash;

	if (!kn || kernfs_path_from_node(kn, NULL, path, size) < 0)
		return NULL;
	slash = strrchr(path, '/');
	return slash ? slash + 1 : path;
}

bool cpq_current_background(void)
{
	struct cgroup_subsys_state *css;
	char path[256];
	const char *name = NULL;
	bool background;

	rcu_read_lock();
	css = task_css(current, cpuset_cgrp_id);
	if (css && css->cgroup)
		name = cpq_basename(css->cgroup->kn, path, sizeof(path));
	background = !name || !strcmp(name, "background");
	rcu_read_unlock();
	return background;
}

u32 cpq_bio_level(struct bio *bio)
{
	struct cpq_group *group = cpq_group(bio->bi_blkg);

	return group ? READ_ONCE(group->effective_level) : CPQ_DEFAULT_LEVEL;
}

static struct blkcg_policy_data *cpq_cpd_alloc(gfp_t gfp)
{
	struct cpq_cgroup *cpd = kzalloc(sizeof(*cpd), gfp);

	if (!cpd)
		return NULL;
	cpd->level = CPQ_DEFAULT_LEVEL;
	return &cpd->cpd;
}

static void cpq_cpd_free(struct blkcg_policy_data *cpd)
{
	kfree(container_of(cpd, struct cpq_cgroup, cpd));
}

static struct blkg_policy_data *cpq_pd_alloc(struct gendisk *disk,
					 struct blkcg *blkcg, gfp_t gfp)
{
	struct cpq_group *group = kzalloc_node(sizeof(*group), gfp, disk->node_id);

	if (!group)
		return NULL;
	group->device_level = CPQ_DEFAULT_LEVEL;
	group->effective_level = CPQ_DEFAULT_LEVEL;
	return &group->pd;
}

static void cpq_pd_init(struct blkg_policy_data *pd)
{
	struct cpq_group *group = container_of(pd, struct cpq_group, pd);
	struct blkcg *blkcg = pd->blkg->blkcg;
	struct cpq_cgroup *cpd = cpq_cgroup(blkcg);
	char path[256];
	const char *name = cpq_basename(blkcg->css.cgroup->kn, path, sizeof(path));
	u32 level = CPQ_DEFAULT_LEVEL;

	if (name) {
		if (!strcmp(name, "vip"))
			level = 0;
		else if (!strcmp(name, "hipri"))
			level = 1;
		else if (!strcmp(name, "lowpri"))
			level = 3;
		else if (!strcmp(name, "limit"))
			level = 4;
		if (cpd)
			WRITE_ONCE(cpd->level, level);
	} else if (cpd) {
		level = READ_ONCE(cpd->level);
	}
	WRITE_ONCE(group->effective_level, level);
	WRITE_ONCE(group->device_level, CPQ_DEFAULT_LEVEL);
}

static void cpq_pd_free(struct blkg_policy_data *pd)
{
	kfree(container_of(pd, struct cpq_group, pd));
}

static int cpq_set_default(struct blkcg *blkcg, u64 value)
{
	struct cpq_cgroup *cpd = cpq_cgroup(blkcg);
	struct blkcg_gq *blkg;
	unsigned long flags;

	if (!cpd)
		return -ENODEV;
	if (value >= CPQ_LEVELS)
		return -ERANGE;
	spin_lock_irqsave(&blkcg->lock, flags);
	WRITE_ONCE(cpd->level, value);
	hlist_for_each_entry(blkg, &blkcg->blkg_list, blkcg_node) {
		struct cpq_group *group = cpq_group(blkg);

		if (group) {
			WRITE_ONCE(group->effective_level, value);
			WRITE_ONCE(group->device_level, CPQ_DEFAULT_LEVEL);
		}
	}
	spin_unlock_irqrestore(&blkcg->lock, flags);
	return 0;
}

static int cpq_legacy_show(struct seq_file *sf, void *unused)
{
	struct blkcg *blkcg = css_to_blkcg(seq_css(sf));
	struct cpq_cgroup *cpd = cpq_cgroup(blkcg);

	seq_printf(sf, "%u\n", cpd ? READ_ONCE(cpd->level) : 0);
	return 0;
}

static int cpq_legacy_write(struct cgroup_subsys_state *css,
			    struct cftype *cft, u64 value)
{
	return cpq_set_default(css_to_blkcg(css), value);
}

static u64 cpq_prfill(struct seq_file *sf, struct blkg_policy_data *pd, int data)
{
	struct cpq_group *group = container_of(pd, struct cpq_group, pd);
	u32 value = READ_ONCE(group->device_level);

	if (value == CPQ_DEFAULT_LEVEL)
		return 0;
	return __blkg_prfill_u64(sf, pd, value);
}

static int cpq_level_show(struct seq_file *sf, void *unused)
{
	struct blkcg *blkcg = css_to_blkcg(seq_css(sf));
	struct cpq_cgroup *cpd = cpq_cgroup(blkcg);

	if (!cpd)
		return -ENODEV;
	seq_printf(sf, "default %u\n", READ_ONCE(cpd->level));
	blkcg_print_blkgs(sf, blkcg, cpq_prfill, &cpq_policy, 0, false);
	return 0;
}

static ssize_t cpq_level_write(struct kernfs_open_file *of, char *buf,
			       size_t count, loff_t off)
{
	struct blkcg *blkcg = css_to_blkcg(of_css(of));
	struct blkg_conf_ctx ctx;
	struct cpq_group *group;
	char *text = strim(buf), *end;
	u64 value = simple_strtoull(text, &end, 0);
	int ret;

	if (!*end || sscanf(text, "default %llu", &value) == 1) {
		ret = cpq_set_default(blkcg, value);
		return ret ? ret : count;
	}
	blkg_conf_init(&ctx, text);
	ret = blkg_conf_prep(blkcg, &cpq_policy, &ctx);
	if (ret)
		goto out;
	if (sscanf(ctx.body, "%llu", &value) != 1) {
		if (!strcmp(strim(ctx.body), "default"))
			value = CPQ_DEFAULT_LEVEL;
		else {
			ret = -EINVAL;
			goto out;
		}
	}
	if (value > CPQ_DEFAULT_LEVEL) {
		ret = -ERANGE;
		goto out;
	}
	group = cpq_group(ctx.blkg);
	if (!group) {
		ret = -ENODEV;
		goto out;
	}
	WRITE_ONCE(group->device_level, value);
	/* The native "default" device command retains the effective level. */
	if (value != CPQ_DEFAULT_LEVEL)
		WRITE_ONCE(group->effective_level, value);
out:
	blkg_conf_exit(&ctx);
	return ret ? ret : count;
}

static struct cftype cpq_legacy_files[] = {
	{
		.name = "cpq.level",
		.flags = CFTYPE_NOT_ON_ROOT,
		.seq_show = cpq_legacy_show,
		.write_u64 = cpq_legacy_write,
	}, {
		.name = "cpq.level_device",
		.flags = CFTYPE_NOT_ON_ROOT,
		.seq_show = cpq_level_show,
		.write = cpq_level_write,
	}, { }
};

static struct cftype cpq_files[] = {
	{
		.name = "cpq.level",
		.flags = CFTYPE_NOT_ON_ROOT,
		.seq_show = cpq_level_show,
		.write = cpq_level_write,
	}, { }
};

struct blkcg_policy cpq_policy = {
	.dfl_cftypes = cpq_files,
	.legacy_cftypes = cpq_legacy_files,
	.cpd_alloc_fn = cpq_cpd_alloc,
	.cpd_free_fn = cpq_cpd_free,
	.pd_alloc_fn = cpq_pd_alloc,
	.pd_init_fn = cpq_pd_init,
	.pd_free_fn = cpq_pd_free,
};
