/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _NEZHA_MI_MEMORY_SYSFS_H_
#define _NEZHA_MI_MEMORY_SYSFS_H_

#include <linux/device.h>
#include <linux/types.h>

#define MI_MEMORY_MODULE "mi_memory_module"
#define MI_MEMORY_DEVICE "mi_memory_device"
#define MI_MEMORY_CLASS "mi_memory"
#define MEMORYDEV_MINOR 1

struct memory_info {
	struct class *mem_class;
	struct device *mem_dev;
	int major;
};

extern const struct attribute_group dram_sysfs_group;
extern const struct attribute_group ufshcd_sysfs_group;
extern struct attribute *mi_ufs_descriptor_attrs[];

struct mi_ufs_identity {
	u16 manufacturer;
	u64 capacity_sectors;
	char product[18];
	char revision[6];
};

int mi_memory_read_identity(struct mi_ufs_identity *identity);
u16 get_ufs_id(void);

u8 get_ddr_id(void);
u8 get_ddr_size(void);
int get_ddr_type(void);
u8 get_ddr_mfg_info(void);
u8 get_ddr_mr8(void);

#endif
