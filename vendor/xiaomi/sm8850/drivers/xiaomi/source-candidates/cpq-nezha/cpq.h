/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _NEZHA_CPQ_H
#define _NEZHA_CPQ_H

#include <linux/blk-mq.h>
#include <linux/cgroup.h>
#include <linux/kernfs.h>
#include <linux/list.h>
#include <linux/rbtree.h>
#include <linux/spinlock.h>

#include "blk-cgroup.h"

#define CPQ_LEVELS 5
#define CPQ_DEFAULT_LEVEL CPQ_LEVELS

struct cpq_level {
	struct list_head dispatch;
	struct list_head fifo[2];
	struct rb_root sort[2];
	sector_t last_pos[2];
	u32 inserted;
	u32 merged;
	u32 dispatched;
	atomic_t completed;
	u32 used_budget;
};

struct cpq_data {
	struct cpq_level levels[CPQ_LEVELS];
	u32 last_dir;
	u32 batching;
	u32 starved;
	int fifo_expire[2];
	int fifo_batch;
	int writes_starved;
	int front_merges;
	u32 async_depth;
	unsigned long aging[CPQ_LEVELS];
	u32 budget[CPQ_LEVELS];
	u32 depth_pct[CPQ_LEVELS];
	int log;
	spinlock_t lock;
	struct request_queue *queue;
};

struct cpq_cgroup {
	struct blkcg_policy_data cpd;
	u32 level;
};

struct cpq_group {
	struct blkg_policy_data pd;
	u32 device_level;
	u32 effective_level;
};

extern struct blkcg_policy cpq_policy;

u32 cpq_bio_level(struct bio *bio);
bool cpq_current_background(void);

#endif
