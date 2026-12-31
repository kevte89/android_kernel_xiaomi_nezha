// SPDX-License-Identifier: GPL-2.0
/* Nezha OS4.0.5.0 group-writeback event accounting. */
#include "zgroup_events.h"

atomic64_t zgroup_event_stats[ZGROUP_NR_EVENT_STATS];

void zgroup_xswapd_memfail_count(void)
{
	atomic64_inc(&zgroup_event_stats[ZGROUP_XSWAPD_MEMFAIL]);
}

void zgroup_xswapd_writefail_count(void)
{
	atomic64_inc(&zgroup_event_stats[ZGROUP_XSWAPD_WRITEFAIL]);
}

void zgroup_xswapd_readfail_count(void)
{
	atomic64_inc(&zgroup_event_stats[ZGROUP_XSWAPD_READFAIL]);
}

void zgroup_event_stats_reset(void)
{
	unsigned int i;

	for (i = 0; i < ZGROUP_NR_EVENT_STATS; i++)
		atomic64_set(&zgroup_event_stats[i], 0);
}

void zgroup_event_stats_show(struct seq_file *m)
{
	static const char * const labels[ZGROUP_NR_EVENT_STATS] = {
		"fault_bio1_max        : ",
		"fault_bio2_max        : ",
		"fault_bio3_max        : ",
		"fault_bio4_max        : ",
		"xswapd_memfail_cnt    : ",
		"xswapd_writefail_cnt  : ",
		"xswapd_readfail_cnt   : ",
	};
	unsigned int i;

	for (i = 0; i < ZGROUP_NR_EVENT_STATS; i++)
		seq_printf(m, "%s%llu\n", labels[i],
			   (unsigned long long)atomic64_read(&zgroup_event_stats[i]));
}
