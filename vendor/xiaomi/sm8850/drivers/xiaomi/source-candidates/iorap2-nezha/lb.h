/* SPDX-License-Identifier: GPL-2.0 */
/* Reconstructed from the stock lb.ko (Xiaomi 15 "dada", "iorap"/launch booster) by reverse engineering; not original source. */
#ifndef LB_H
#define LB_H

#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/file.h>
#include <linux/mm.h>
#include <linux/mmap_lock.h>
#include <linux/pagewalk.h>
#include <linux/pid.h>
#include <linux/sched/mm.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/kthread.h>
#include <linux/uaccess.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/list.h>
#include <linux/xarray.h>
#include <linux/swap.h>
#include <linux/rcupdate.h>
#include <linux/ktime.h>
#include <linux/jiffies.h>
#include <linux/bitmap.h>
#include <linux/string.h>
#include <linux/device.h>
#include <linux/cdev.h>
#include <linux/vmalloc.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/workqueue.h>
#include <linux/atomic.h>
#include <linux/overflow.h>
#include <linux/tracepoint.h>
#include <linux/mman.h>
#include <linux/fadvise.h>
#include <trace/hooks/vendor_hooks.h>
#include <trace/hooks/mm.h>
#include <trace/hooks/sched.h>
#include <linux/list_sort.h>
#include <linux/cgroup.h>
#include <linux/kernfs.h>
#include <linux/pagemap.h>
#include <linux/dcache.h>
#include <linux/path.h>


/* ---- logging ---- */
#define LB_E(line, fmt, ...) do { if (g_lb_msg_level >= 0) printk(KERN_NOTICE "[LB E]:%s %d: " fmt, __func__, line, ##__VA_ARGS__); } while (0)
#define LB_D(line, fmt, ...) do { if (g_lb_msg_level >= 3) printk(KERN_NOTICE "[LB D]:%s %d: " fmt, __func__, line, ##__VA_ARGS__); } while (0)
#define LB_I(line, fmt, ...) do { if (g_lb_msg_level >= 2) printk(KERN_NOTICE "[LB I]:%s %d: " fmt, __func__, line, ##__VA_ARGS__); } while (0)

/* ---- ABI structs (user visible) ---- */
struct lb_owner {
	unsigned int uid;
	int pid;
	char package_name[256];
};

/* the ioctl argument: a mode byte (is_real_timing) in front of the owner */
struct cmd_app_info {
	bool is_real_timing;
	struct lb_owner owner;
};

enum APP_LAUNCH_CMD {
	APP_LAUNCH_NONE = 0,
	APP_COLLECT_START,
	APP_PREREAD_START,
	APP_LAUNCH_FINISH,
	APP_LAUNCH_ABORT,
	APP_LAUNCH_MAX,
};

struct lb_file_sequential_file_info {
	struct timespec64 mtime;
	unsigned long ino;
	loff_t nr_pages;
	char path[256];
	unsigned int bitmap_longs;
	unsigned long bitmaps[];
};

struct lb_file_sequential_preread_info {
	unsigned int file_num;
	struct lb_file_sequential_file_info file_infos[];
};

struct real_timing_readahead_range {
	unsigned short file_index;
	unsigned int start;
	unsigned int end;
};

struct lb_real_timing_preread_info {
	unsigned int file_nums;
	unsigned int paths_buffer_size;
	unsigned int i_mtimes_buffer_size;
	unsigned int range_nums;
	unsigned int ranges_buffer_size;
};

struct lb_app_preread_info {
	struct cmd_app_info app_info;
	size_t preread_info_buf_size;
	union {
		struct lb_file_sequential_preread_info file_sequential;
		struct lb_real_timing_preread_info real_timing;
	} __attribute__((aligned(8)));
};

struct lb_app_preread_info_size {
	struct cmd_app_info app_info;
	size_t info_size;
};

/* ---- internal structs ---- */
struct real_timing_file_info {
	unsigned int file_nums;
	unsigned int i_mtime_buffer_size;
	unsigned int paths_buffer_size;
	unsigned int *i_mtime_buffer;
	char *file_paths;
};

struct reclaimed_file {
	unsigned int bitmap_longs;
	unsigned long *bitmaps;
};

struct package_info {
	struct list_head app_list;
	union {
		struct {
			struct list_head file_infos;
			unsigned int file_num;
		};
		struct {
			struct real_timing_file_info file_info;
			unsigned int range_nums;
			unsigned int ranges_buffer_size;
			struct real_timing_readahead_range *ranges;
			struct reclaimed_file reclaimed_files[3];
		};
	};
	struct lb_owner owner;
	unsigned int mm_size;
	bool is_cleared;
	bool is_real_timing;
	bool is_file_page_reclaimed;
	atomic_t refcount;
};

struct file_info {
	struct list_head list;
	int ref;
	unsigned long ino;
	unsigned int dev;
	char *path;
	struct timespec64 mtime;
	unsigned long collect_num;
	loff_t nr_pages;
	bool is_moved;
	bool is_collected;
	unsigned int mm_size;
	unsigned int bitmap_longs;
	unsigned long *bitmaps;
};

struct real_timing_file_node {
	struct list_head file_head;
	bool is_dex_file;
	unsigned int i_mtime;
	unsigned long ino;
	unsigned int dev;
	unsigned int path_len;
	char *path;
};

struct real_timing_range_node {
	struct list_head list;
	struct list_head all_list;
	unsigned short seq;
	bool valid;
	unsigned short file_index;
	unsigned int start;
	unsigned int end;
};

struct lb_file_key {
	unsigned long ino;
	unsigned int dev;
	struct file *file;
};

struct collect_info {
	struct file *file;
	unsigned long index;
	unsigned int nr;
};

struct lb_manager {
	spinlock_t lock;
	struct mutex file_sequential_list_lock;
	struct mutex real_timing_list_lock;
	struct task_struct *compiler_thread;
	char path_buf[4096];
	struct list_head file_sequential_list;
	struct list_head real_timing_list;
	struct lb_file_key files[2048];
	unsigned short nr_files;
	struct collect_info *records;
	unsigned int nr_records;
	struct collect_info *extra_records;
	unsigned int nr_extra_records;
	wait_queue_head_t compiler_wait;
	atomic_t compile_pending;
	struct mutex compiler_lock;
	struct mutex clear_lock;
	struct delayed_work compiler_work;
	unsigned long total_memory;
	unsigned long last_jiffies;
	unsigned char nr_real_timing_apps;
	unsigned char nr_file_sequential_apps;
};

struct pte_segment {
	unsigned long pagemap[8];
};

struct lb_hot_stat {
	s64 max_swapin_time;
	char longest_app[256];
	s64 min_swapin_time;
	char shortest_app[256];
	atomic64_t total_rlock_time;
	atomic64_t total_swapin_time;
	atomic64_t total_fadvise_time;
	atomic64_t total_preread_time;
	atomic64_t total_swapin_count;
	atomic64_t interrupt_count[3];
};

struct lb_hot_mps {
	spinlock_t lock;
	unsigned int nr_mps_recs;
	unsigned int max_records;
	unsigned int mps_flags;
	struct kmem_cache *seg_cachep;
	struct list_head rec_list;
	struct xarray rec_tree;
	atomic_t nr_alloc_segs;
	atomic_t nr_alloc_mps_recs;
	unsigned int nr_snapshot;
	unsigned int nr_prepage;
	unsigned int nr_start_fra;
	unsigned int nr_error;
	u64 total_anon;
	u64 total_pre_anon;
	u64 total_file;
	u64 total_pre_file;
	char pad70[128];
	struct lb_hot_stat stat;
};

struct mps_rec {
	unsigned int tgid;
	unsigned int uid;
	struct mm_struct *mm;
	struct xarray seg_tree[2];
	struct rcu_head rcu;
	struct mutex rec_lock;
	struct pte_segment *cur_seg;
	unsigned long cur_idx;
	unsigned int cur_type;
	atomic_t refcount;
	struct lb_hot_mps *hot;
	struct list_head list;
	unsigned long last_jiffies;
	unsigned int nr_segs;
	unsigned int snap_anon;
	unsigned int snap_file;
	unsigned int f_b4;
	unsigned int f_b8;
	unsigned int f_bc;
	unsigned int f_c0;
	unsigned int pre_anon;
	unsigned int pre_file;
	char padcc[0xd8 - 0xcc];
	unsigned int f_d8;
	unsigned int f_dc;
	int interrupted;
	char pade4[4];
	s64 rlock_start;
	s64 rlock_total;
	s64 swapin_start;
	s64 swapin_total;
	s64 fadvise_start;
	s64 fadvise_total;
	s64 total_start;
	s64 total_time;
};

/* The userspace command carries a 264-byte owner on ARM64. */
static_assert(sizeof(struct lb_owner) == 264);
static_assert(offsetof(struct lb_app_preread_info, preread_info_buf_size) == 272);


/* ---- globals shared between the translation units ---- */
extern int g_lb_msg_level;
extern bool g_only_collect;
extern bool g_atrace_enable;
extern bool g_collect_specify_filetype;
extern bool g_collect_pinfile;
extern bool g_debug_verbose;
extern bool g_rlock_expire_interruput_enable;
extern bool g_swapin_expire_interruput_enable;
extern unsigned long long g_rlock_acquire_threshold;
extern unsigned long long g_swapin_total_time_threshold;
extern bool g_pte_mark_file_anon_enable;
extern bool g_pte_fadvise_enable;
extern bool g_pte_anon_swapin_enable;
extern unsigned int g_pte_max_active_apps;
extern unsigned int g_max_pte_segment_count;
extern bool g_file_page_reclaim_supported;
extern bool g_real_timing_supported;
extern unsigned int g_max_gap_range;
extern unsigned int g_max_merge_range;
extern unsigned int g_max_real_timing_apps;
extern unsigned int g_max_file_sequential_apps;
extern bool g_skip_background_readahead_enable;
extern bool g_background_faultaround_disable;
extern struct lb_manager *g_manager;
extern struct lb_owner debug_owner;
extern atomic_t collecting_;
extern struct lb_hot_mps g_hot_mps;

bool package_info_do_destroy(struct package_info *package);
bool package_info_put(struct package_info *package);
bool mi_lb_is_in_package_list(struct package_info *package);
int mi_lb_add_package_info(struct package_info *package);
bool mi_lb_remove_package_info_from_list(struct package_info *package);
struct package_info *mi_lb_get_package_info(struct cmd_app_info *app_info, bool move_to_head);
struct package_info *mi_lb_get_oldest_package_info(bool is_real_timing);
int mi_lb_dealwith_collect_cmd(enum APP_LAUNCH_CMD cmd, struct cmd_app_info *app_info);
int mi_lb_dealwith_preread_size_cmd(struct lb_app_preread_info_size *app_preread_info_size);
int mi_lb_dealwith_preread_info_cmd(struct lb_app_preread_info *app_preread_info);
int mi_lb_dealwith_clear_cmd(struct cmd_app_info *app_info);
int mi_lb_dealwith_pte_clean_cmd(struct lb_owner *owner);
int mi_lb_dealwith_pte_snapshot_cmd(struct lb_owner *owner);
int mi_lb_dealwith_pte_preread_cmd(struct lb_owner *owner);
int mi_lb_dealwith_pte_interrupt_cmd(struct lb_owner *owner);
int mi_lb_exit_manager(void);
int mi_lb_init_manager(void);
int mi_lb_dbg_init(void);
int lb_hot_init(void);
void lb_hot_exit(void);
void mi_lb_page_collect_on_readfile(void *data, struct file *file, loff_t pos, size_t size);
void mi_lb_page_collect_on_pagefault(void *data, struct file *file, pgoff_t orig_start_pgoff, pgoff_t first_pgoff, pgoff_t last_pgoff, vm_fault_t ret);
void adjust_readahead(void *data, struct readahead_control *ractl, unsigned long *max_page);
void adjust_readaround(void *data, unsigned int ra_pages, pgoff_t pgoff, pgoff_t *start, unsigned int *size, unsigned int *async_size);
void mi_lb_skip_async_mmap_readahead(void *data, struct vm_fault *vmf, struct folio *folio, bool *skip);
void should_skip_fault_around(void *data, struct vm_fault *vmf, bool *should_around);

#endif
