/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _NEZHA_ZGROUP_EVENTS_H_
#define _NEZHA_ZGROUP_EVENTS_H_

#include <linux/atomic.h>
#include <linux/seq_file.h>

/* Preserve the original seven-value ordering and userspace labels. */
enum zgroup_event_kind {
	ZGROUP_FAULT_BIO1_MAX,
	ZGROUP_FAULT_BIO2_MAX,
	ZGROUP_FAULT_BIO3_MAX,
	ZGROUP_FAULT_BIO4_MAX,
	ZGROUP_XSWAPD_MEMFAIL,
	ZGROUP_XSWAPD_WRITEFAIL,
	ZGROUP_XSWAPD_READFAIL,
	ZGROUP_NR_EVENT_STATS,
};

extern atomic64_t zgroup_event_stats[ZGROUP_NR_EVENT_STATS];

void zgroup_xswapd_memfail_count(void);
void zgroup_xswapd_writefail_count(void);
void zgroup_xswapd_readfail_count(void);
void zgroup_event_stats_reset(void);
void zgroup_event_stats_show(struct seq_file *m);

#endif
