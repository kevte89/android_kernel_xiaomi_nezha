// SPDX-License-Identifier: GPL-2.0
/*
 * CPQ IO scheduler, Nezha source candidate.
 *
 * Deadline tree, merge and request-lifetime helpers follow mq-deadline:
 * Copyright (C) 2016 Jens Axboe <axboe@kernel.dk>
 *
 * The five-level policy follows the GPL CPQ reconstruction referenced in
 * provenance.json and the original Nezha CPQ module by wangshuai12@xiaomi.com.
 */
#include <linux/bio.h>
#include <linux/blkdev.h>
#include <linux/init.h>
#include <linux/ioprio.h>
#include <linux/jiffies.h>
#include <linux/module.h>
#include <linux/sbitmap.h>
#include <linux/sched.h>
#include <linux/slab.h>

#include <trace/events/block.h>

#include "blk.h"
#include "blk-mq-sched.h"
#include "elevator.h"
#include "cpq.h"

/* Required OEM provider. Do not replace missing task QoS with a fixed level. */
extern int get_task_qos_lvl(struct task_struct *task);

static unsigned int cpq_classify(struct request *rq)
{
	u32 level;
	int qos = get_task_qos_lvl(current);

	if (qos == 1)
		return 0;
	if (qos == 2)
		return 1;
	if (rq && rq->bio) {
		u16 class = IOPRIO_PRIO_CLASS(rq->bio->bi_ioprio);

		if (class == IOPRIO_CLASS_RT)
			return 0;
		if (class == IOPRIO_CLASS_IDLE && cpq_current_background())
			return 4;
		level = cpq_bio_level(rq->bio);
		if (level < CPQ_LEVELS)
			return level;
	}
	return cpq_current_background() ? 3 : 2;
}

static struct cpq_level *cpq_rq_level(struct request *rq)
{
	return rq->elv.priv[0];
}

static unsigned int cpq_rq_index(struct request *rq)
{
	return (unsigned long)rq->elv.priv[1];
}

static struct request *cpq_fifo_first(struct cpq_level *level, int dir)
{
	return list_first_entry_or_null(&level->fifo[dir], struct request, queuelist);
}

static struct request *cpq_next_sector(struct cpq_level *level, int dir)
{
	struct rb_node *node = level->sort[dir].rb_node;
	struct request *next = NULL;

	while (node) {
		struct request *rq = rb_entry(node, struct request, rb_node);

		if (blk_rq_pos(rq) >= level->last_pos[dir]) {
			next = rq;
			node = node->rb_left;
		} else {
			node = node->rb_right;
		}
	}
	return next;
}

static void cpq_remove_request(struct cpq_data *cpq, struct cpq_level *level,
			       struct request *rq)
{
	list_del_init(&rq->queuelist);
	if (!RB_EMPTY_NODE(&rq->rb_node))
		elv_rb_del(&level->sort[rq_data_dir(rq)], rq);
	elv_rqhash_del(cpq->queue, rq);
	if (cpq->queue->last_merge == rq)
		cpq->queue->last_merge = NULL;
}

static void cpq_start_request(struct cpq_level *level, struct request *rq)
{
	level->last_pos[rq_data_dir(rq)] = blk_rq_pos(rq);
	level->dispatched++;
	rq->rq_flags |= RQF_STARTED;
}

static bool cpq_eligible(struct cpq_data *cpq, struct request *rq,
			 unsigned long cutoff)
{
	unsigned long enqueued = rq->fifo_time -
		READ_ONCE(cpq->fifo_expire[rq_data_dir(rq)]);

	return time_after_eq(cutoff, enqueued);
}

static bool cpq_expired(struct request *rq)
{
	return rq && time_after_eq(jiffies, (unsigned long)rq->fifo_time);
}

/* Caller holds cpq->lock, including on an unsuccessful aging pass. */
static struct request *cpq_select(struct cpq_data *cpq, struct cpq_level *level,
				  unsigned long cutoff)
{
	struct request *rq, *head;
	int dir;

	lockdep_assert_held(&cpq->lock);
	rq = list_first_entry_or_null(&level->dispatch, struct request, queuelist);
	if (rq) {
		if (!cpq_eligible(cpq, rq, cutoff))
			return NULL;
		list_del_init(&rq->queuelist);
		cpq_start_request(level, rq);
		return rq;
	}
	dir = cpq->last_dir;
	head = cpq_fifo_first(level, dir);
	rq = cpq_expired(head) ? head : cpq_next_sector(level, dir);
	if (!rq || cpq->batching >= (u32)READ_ONCE(cpq->fifo_batch)) {
		if (!list_empty(&level->fifo[READ])) {
			dir = READ;
			if (!list_empty(&level->fifo[WRITE]) &&
			    cpq->starved++ >= (u32)READ_ONCE(cpq->writes_starved))
				dir = WRITE;
		} else if (!list_empty(&level->fifo[WRITE])) {
			dir = WRITE;
		} else {
			return NULL;
		}
		if (dir == WRITE)
			cpq->starved = 0;
		head = cpq_fifo_first(level, dir);
		rq = cpq_next_sector(level, dir);
		if (cpq_expired(head) || !rq)
			rq = head;
		if (!rq)
			return NULL;
		cpq->last_dir = dir;
		cpq->batching = 0;
	}
	if (!cpq_eligible(cpq, rq, cutoff))
		return NULL;
	cpq->batching++;
	cpq_remove_request(cpq, level, rq);
	cpq_start_request(level, rq);
	return rq;
}

static bool cpq_level_active(struct cpq_level *level)
{
	return level->inserted != (u32)atomic_read(&level->completed);
}

static struct request *cpq_dispatch_request(struct blk_mq_hw_ctx *hctx)
{
	struct cpq_data *cpq = hctx->queue->elevator->elevator_data;
	struct request *rq = NULL;
	unsigned long now = jiffies, flags;
	int index, retry = -1;

	spin_lock_irqsave(&cpq->lock, flags);
	for (index = 0; index < CPQ_LEVELS; index++) {
		struct cpq_level *level = &cpq->levels[index];

		if (!cpq_level_active(level))
			continue;
		rq = cpq_select(cpq, level, now - READ_ONCE(cpq->aging[index]));
		if (rq)
			goto out;
	}
	for (index = 0; index < CPQ_LEVELS; index++) {
		struct cpq_level *level = &cpq->levels[index];

		if (!cpq_level_active(level))
			continue;
		if (!index || level->used_budget < cpq->budget[index]) {
			rq = cpq_select(cpq, level, now);
			if (rq)
				goto out;
		} else if (retry < 0) {
			retry = index;
		}
	}
	if (retry >= 0) {
		for (index = 0; index < CPQ_LEVELS; index++)
			cpq->levels[index].used_budget = 0;
		rq = cpq_select(cpq, &cpq->levels[retry], now);
	}
out:
	if (rq)
		cpq_rq_level(rq)->used_budget++;
	spin_unlock_irqrestore(&cpq->lock, flags);
	return rq;
}

static bool cpq_has_work(struct blk_mq_hw_ctx *hctx)
{
	struct cpq_data *cpq = hctx->queue->elevator->elevator_data;
	unsigned long flags;
	bool found = false;
	int index;

	spin_lock_irqsave(&cpq->lock, flags);
	for (index = 0; index < CPQ_LEVELS; index++) {
		struct cpq_level *level = &cpq->levels[index];

		if (!list_empty(&level->dispatch) || !list_empty(&level->fifo[READ]) ||
		    !list_empty(&level->fifo[WRITE])) {
			found = true;
			break;
		}
	}
	spin_unlock_irqrestore(&cpq->lock, flags);
	return found;
}

static bool cpq_bio_merge(struct request_queue *q, struct bio *bio,
			   unsigned int nr_segs)
{
	struct cpq_data *cpq = q->elevator->elevator_data;
	struct request *free = NULL;
	unsigned long flags;
	bool merged;

	spin_lock_irqsave(&cpq->lock, flags);
	merged = blk_mq_sched_try_merge(q, bio, nr_segs, &free);
	spin_unlock_irqrestore(&cpq->lock, flags);
	if (free)
		blk_mq_free_request(free);
	return merged;
}

/* Merge callbacks run under cpq->lock from the elevator merge helpers. */
static int cpq_request_merge(struct request_queue *q, struct request **merged,
			      struct bio *bio)
{
	struct cpq_data *cpq = q->elevator->elevator_data;
	int index, dir = bio_data_dir(bio);

	if (!READ_ONCE(cpq->front_merges))
		return ELEVATOR_NO_MERGE;
	for (index = 0; index < CPQ_LEVELS; index++) {
		struct request *rq = elv_rb_find(&cpq->levels[index].sort[dir],
						bio_end_sector(bio));

		if (!rq || !elv_bio_merge_ok(rq, bio))
			continue;
		if (req_op(rq) == REQ_OP_DISCARD) {
			if (!blk_discard_mergable(rq))
				continue;
			*merged = rq;
			return ELEVATOR_DISCARD_MERGE;
		}
		*merged = rq;
		return ELEVATOR_FRONT_MERGE;
	}
	return ELEVATOR_NO_MERGE;
}

static void cpq_request_merged(struct request_queue *q, struct request *rq,
			       enum elv_merge type)
{
	struct cpq_level *level = cpq_rq_level(rq);

	if (type == ELEVATOR_FRONT_MERGE) {
		elv_rb_del(&level->sort[rq_data_dir(rq)], rq);
		elv_rb_add(&level->sort[rq_data_dir(rq)], rq);
	}
}

static void cpq_requests_merged(struct request_queue *q, struct request *rq,
				struct request *next)
{
	struct cpq_data *cpq = q->elevator->elevator_data;
	struct cpq_level *level = cpq_rq_level(next);

	level->merged++;
	if (cpq_rq_index(rq) == cpq_rq_index(next) &&
	    !list_empty(&rq->queuelist) && !list_empty(&next->queuelist) &&
	    time_before((unsigned long)next->fifo_time,
			(unsigned long)rq->fifo_time)) {
		list_move(&rq->queuelist, &next->queuelist);
		rq->fifo_time = next->fifo_time;
	}
	cpq_remove_request(cpq, level, next);
}

static void cpq_insert_requests(struct blk_mq_hw_ctx *hctx, struct list_head *list,
				blk_insert_t insert_flags)
{
	struct request_queue *q = hctx->queue;
	struct cpq_data *cpq = q->elevator->elevator_data;
	struct request *rq, *next;
	unsigned long flags;
	LIST_HEAD(free);

	spin_lock_irqsave(&cpq->lock, flags);
	while (!list_empty(list)) {
		struct cpq_level *level, *old;
		unsigned int index;
		int dir;

		rq = list_first_entry(list, struct request, queuelist);
		list_del_init(&rq->queuelist);
		index = cpq_classify(rq);
		level = &cpq->levels[index];
		old = cpq_rq_level(rq);
		if (old != level) {
			if (old)
				old->inserted--;
			level->inserted++;
			rq->elv.priv[0] = level;
		}
		rq->elv.priv[1] = (void *)(unsigned long)index;
		if (blk_mq_sched_try_insert_merge(q, rq, &free))
			continue;
		trace_block_rq_insert(rq);
		if (insert_flags & BLK_MQ_INSERT_AT_HEAD) {
			list_add(&rq->queuelist, &level->dispatch);
			rq->fifo_time = jiffies;
			continue;
		}
		dir = rq_data_dir(rq);
		elv_rb_add(&level->sort[dir], rq);
		if (rq_mergeable(rq)) {
			elv_rqhash_add(q, rq);
			if (!q->last_merge)
				q->last_merge = rq;
		}
		rq->fifo_time = jiffies + READ_ONCE(cpq->fifo_expire[dir]);
		list_add_tail(&rq->queuelist, &level->fifo[dir]);
	}
	spin_unlock_irqrestore(&cpq->lock, flags);
	list_for_each_entry_safe(rq, next, &free, queuelist) {
		list_del_init(&rq->queuelist);
		blk_mq_free_request(rq);
	}
}

static void cpq_prepare_request(struct request *rq)
{
	rq->elv.priv[0] = NULL;
	rq->elv.priv[1] = NULL;
}

static void cpq_finish_request(struct request *rq)
{
	struct cpq_level *level = cpq_rq_level(rq);

	if (level)
		atomic_inc(&level->completed);
}

static void cpq_limit_depth(blk_opf_t opf, struct blk_mq_alloc_data *data)
{
	struct cpq_data *cpq = data->q->elevator->elevator_data;
	u32 depth = READ_ONCE(cpq->async_depth);
	u32 level;

	if (op_is_sync(opf) && !op_is_write(opf))
		return;
	level = cpq_classify(NULL);
	data->shallow_depth = depth * READ_ONCE(cpq->depth_pct[level]) / 100;
}

static void cpq_depth_updated(struct blk_mq_hw_ctx *hctx)
{
	struct cpq_data *cpq = hctx->queue->elevator->elevator_data;

	WRITE_ONCE(cpq->async_depth, hctx->queue->nr_requests);
	sbitmap_queue_min_shallow_depth(&hctx->sched_tags->bitmap_tags, 1);
}

static int cpq_init_hctx(struct blk_mq_hw_ctx *hctx, unsigned int hctx_idx)
{
	cpq_depth_updated(hctx);
	return 0;
}

static int cpq_init_sched(struct request_queue *q, struct elevator_type *type)
{
	static const u32 budgets[CPQ_LEVELS] = { 8, 4, 2, 1, 1 };
	static const u32 depth_pct[CPQ_LEVELS] = { 100, 100, 100, 75, 50 };
	struct elevator_queue *eq = elevator_alloc(q, type);
	struct cpq_data *cpq;
	int index, dir, ret;

	if (!eq)
		return -ENOMEM;
	cpq = kzalloc_node(sizeof(*cpq), GFP_KERNEL, q->node);
	if (!cpq) {
		ret = -ENOMEM;
		goto put_elevator;
	}
	for (index = 0; index < CPQ_LEVELS; index++) {
		struct cpq_level *level = &cpq->levels[index];

		INIT_LIST_HEAD(&level->dispatch);
		for (dir = 0; dir < 2; dir++) {
			INIT_LIST_HEAD(&level->fifo[dir]);
			level->sort[dir] = RB_ROOT;
		}
		atomic_set(&level->completed, 0);
		cpq->aging[index] = 1UL << index;
		cpq->budget[index] = budgets[index];
		cpq->depth_pct[index] = depth_pct[index];
	}
	cpq->last_dir = WRITE;
	cpq->fifo_expire[READ] = 1;
	cpq->fifo_expire[WRITE] = 2;
	cpq->fifo_batch = 16;
	cpq->writes_starved = 2;
	cpq->front_merges = 1;
	cpq->queue = q;
	spin_lock_init(&cpq->lock);
	eq->elevator_data = cpq;
	ret = blkcg_activate_policy(q->disk, &cpq_policy);
	if (ret)
		goto free_data;
	blk_queue_flag_set(QUEUE_FLAG_SQ_SCHED, q);
	q->elevator = eq;
	return 0;
free_data:
	kfree(cpq);
put_elevator:
	kobject_put(&eq->kobj);
	return ret;
}

static void cpq_exit_sched(struct elevator_queue *eq)
{
	struct cpq_data *cpq = eq->elevator_data;
	int index;

	for (index = 0; index < CPQ_LEVELS; index++) {
		struct cpq_level *level = &cpq->levels[index];

		WARN_ON_ONCE(!list_empty(&level->dispatch));
		WARN_ON_ONCE(!list_empty(&level->fifo[READ]));
		WARN_ON_ONCE(!list_empty(&level->fifo[WRITE]));
		WARN_ONCE(cpq_level_active(level),
			  "cpq: undrained level %d: i %u m %u d %u c %u\n",
			  index, level->inserted, level->merged, level->dispatched,
			  atomic_read(&level->completed));
	}
	blkcg_deactivate_policy(cpq->queue->disk, &cpq_policy);
	kfree(cpq);
}

enum cpq_attr {
	CPQ_READ_EXPIRE, CPQ_WRITE_EXPIRE, CPQ_WRITES_STARVED,
	CPQ_FRONT_MERGES, CPQ_ASYNC_DEPTH, CPQ_FIFO_BATCH,
	CPQ_AGING, CPQ_BUDGET, CPQ_DEPTH_PCT, CPQ_LOG,
};

static ssize_t cpq_attr_show(struct elevator_queue *eq, char *page,
			     enum cpq_attr attr)
{
	struct cpq_data *cpq = eq->elevator_data;
	u32 values[CPQ_LEVELS];
	int value, index;

	switch (attr) {
	case CPQ_READ_EXPIRE:
	case CPQ_WRITE_EXPIRE:
		value = jiffies_to_msecs(READ_ONCE(cpq->fifo_expire[attr]));
		break;
	case CPQ_WRITES_STARVED: value = READ_ONCE(cpq->writes_starved); break;
	case CPQ_FRONT_MERGES: value = READ_ONCE(cpq->front_merges); break;
	case CPQ_ASYNC_DEPTH: value = READ_ONCE(cpq->async_depth); break;
	case CPQ_FIFO_BATCH: value = READ_ONCE(cpq->fifo_batch); break;
	case CPQ_LOG: value = READ_ONCE(cpq->log); break;
	default:
		for (index = 0; index < CPQ_LEVELS; index++) {
			if (attr == CPQ_AGING)
				values[index] = jiffies_to_msecs(READ_ONCE(cpq->aging[index]));
			else if (attr == CPQ_BUDGET)
				values[index] = READ_ONCE(cpq->budget[index]);
			else
				values[index] = READ_ONCE(cpq->depth_pct[index]);
		}
		return sysfs_emit(page, "%u,%u,%u,%u,%u\n", values[0], values[1],
				  values[2], values[3], values[4]);
	}
	return sysfs_emit(page, "%d\n", value);
}

static ssize_t cpq_attr_store(struct elevator_queue *eq, const char *page,
			      size_t count, enum cpq_attr attr)
{
	struct cpq_data *cpq = eq->elevator_data;
	u32 values[CPQ_LEVELS];
	unsigned long flags;
	int value, index, ret;

	if (attr >= CPQ_AGING && attr <= CPQ_DEPTH_PCT) {
		ret = sscanf(page, "%u,%u,%u,%u,%u", &values[0], &values[1],
			     &values[2], &values[3], &values[4]);
		if (ret != CPQ_LEVELS)
			return -EINVAL;
		for (index = 0; index < CPQ_LEVELS; index++)
			if ((attr == CPQ_BUDGET && !values[index]) ||
			    (attr == CPQ_DEPTH_PCT && values[index] > 100))
				return -EINVAL;
		spin_lock_irqsave(&cpq->lock, flags);
		for (index = 0; index < CPQ_LEVELS; index++) {
			if (attr == CPQ_AGING)
				WRITE_ONCE(cpq->aging[index], msecs_to_jiffies(values[index]));
			else if (attr == CPQ_BUDGET)
				WRITE_ONCE(cpq->budget[index], values[index]);
			else
				WRITE_ONCE(cpq->depth_pct[index], values[index]);
		}
		spin_unlock_irqrestore(&cpq->lock, flags);
		return count;
	}
	ret = kstrtoint(page, 0, &value);
	if (ret)
		return ret;
	switch (attr) {
	case CPQ_READ_EXPIRE:
	case CPQ_WRITE_EXPIRE:
		WRITE_ONCE(cpq->fifo_expire[attr], msecs_to_jiffies(max(value, 0)));
		break;
	case CPQ_WRITES_STARVED: WRITE_ONCE(cpq->writes_starved, value); break;
	case CPQ_FRONT_MERGES: WRITE_ONCE(cpq->front_merges, value > 0); break;
	case CPQ_ASYNC_DEPTH: WRITE_ONCE(cpq->async_depth, max(value, 1)); break;
	case CPQ_FIFO_BATCH: WRITE_ONCE(cpq->fifo_batch, max(value, 0)); break;
	case CPQ_LOG: WRITE_ONCE(cpq->log, max(value, 0)); break;
	default: return -EINVAL;
	}
	return count;
}

#define CPQ_ATTR(name, id) \
static ssize_t cpq_##name##_show(struct elevator_queue *eq, char *page) \
{ return cpq_attr_show(eq, page, id); } \
static ssize_t cpq_##name##_store(struct elevator_queue *eq, const char *page, size_t count) \
{ return cpq_attr_store(eq, page, count, id); }

CPQ_ATTR(read_expire, CPQ_READ_EXPIRE)
CPQ_ATTR(write_expire, CPQ_WRITE_EXPIRE)
CPQ_ATTR(writes_starved, CPQ_WRITES_STARVED)
CPQ_ATTR(front_merges, CPQ_FRONT_MERGES)
CPQ_ATTR(async_depth, CPQ_ASYNC_DEPTH)
CPQ_ATTR(fifo_batch, CPQ_FIFO_BATCH)
CPQ_ATTR(prio_aging_expire, CPQ_AGING)
CPQ_ATTR(level_budget, CPQ_BUDGET)
CPQ_ATTR(level_depth_pct, CPQ_DEPTH_PCT)
CPQ_ATTR(cpq_log, CPQ_LOG)

#define CPQ_ENTRY(_name) \
	{ .attr = { .name = __stringify(_name), .mode = 0644 }, \
	  .show = cpq_##_name##_show, .store = cpq_##_name##_store }

static struct elv_fs_entry cpq_attrs[] = {
	CPQ_ENTRY(read_expire), CPQ_ENTRY(write_expire),
	CPQ_ENTRY(writes_starved), CPQ_ENTRY(front_merges),
	CPQ_ENTRY(async_depth), CPQ_ENTRY(fifo_batch),
	CPQ_ENTRY(prio_aging_expire), CPQ_ENTRY(level_budget),
	CPQ_ENTRY(level_depth_pct), CPQ_ENTRY(cpq_log), { }
};

static struct elevator_type cpq_elevator = {
	.ops = {
		.init_sched = cpq_init_sched,
		.exit_sched = cpq_exit_sched,
		.init_hctx = cpq_init_hctx,
		.depth_updated = cpq_depth_updated,
		.limit_depth = cpq_limit_depth,
		.prepare_request = cpq_prepare_request,
		.finish_request = cpq_finish_request,
		.insert_requests = cpq_insert_requests,
		.dispatch_request = cpq_dispatch_request,
		.has_work = cpq_has_work,
		.bio_merge = cpq_bio_merge,
		.request_merge = cpq_request_merge,
		.request_merged = cpq_request_merged,
		.requests_merged = cpq_requests_merged,
		.former_request = elv_rb_former_request,
		.next_request = elv_rb_latter_request,
	},
	.elevator_name = "cpq",
	.elevator_alias = "cpq",
	.elevator_owner = THIS_MODULE,
	.elevator_attrs = cpq_attrs,
};

static int __init cpq_init(void)
{
	int ret = blkcg_policy_register(&cpq_policy);

	if (ret)
		return ret;
	ret = elv_register(&cpq_elevator);
	if (ret)
		blkcg_policy_unregister(&cpq_policy);
	return ret;
}

static void __exit cpq_exit(void)
{
	elv_unregister(&cpq_elevator);
	blkcg_policy_unregister(&cpq_policy);
}

module_init(cpq_init);
module_exit(cpq_exit);
MODULE_DESCRIPTION("CPQ IO scheduler");
MODULE_LICENSE("GPL");
MODULE_ALIAS("cpq-iosched");
