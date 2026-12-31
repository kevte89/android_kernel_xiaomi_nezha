/*
 * Copyright (c) 2020 xiaomi inc.
 * Copyright (C) 2021 XiaoMi, Inc.
 *               2022 The LineageOS Project
 *
 * SPDX-License-Identifier: GPL-2.0
 */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/sysfs.h>
#include <soc/qcom/socinfo.h>

#include "hwid.h"

#define HW_MAJOR_VERSION_SHIFT      16
#define HW_MINOR_VERSION_SHIFT      0
#define HW_COUNTRY_VERSION_SHIFT    20
#define HW_BUILD_VERSION_SHIFT      16
#define HW_MAJOR_VERSION_MASK       0xFFFF0000
#define HW_MINOR_VERSION_MASK       0x0000FFFF
#define HW_COUNTRY_VERSION_MASK     0xFFF00000
#define HW_BUILD_VERSION_MASK       0x000F0000

static uint project;
module_param(project, uint, 0444);

static uint hwid_value;
module_param(hwid_value, uint, 0444);

static uint build_adc;
module_param(build_adc, uint, 0444);
MODULE_PARM_DESC(build_adc, "xiaomi adc value of build resistance");

static uint project_adc;
module_param(project_adc, uint, 0444);
MODULE_PARM_DESC(project_adc, "xiaomi adc value of project resistance");

static struct kobject *hwid_kobj;

/* Project numbers are interpreted in the namespace of the actual SoC. */
static const char * const sm8450_projects[] = {
	"zeus", "cupid", "katyusha", "ingres", "zizhan", "thor",
	"loki", "unicorn", "ziyi", "diting", "caiwei", "mayfly",
};
static const char * const sm8550_projects[] = {
	"nuwa", "fuxi", "wangshu", "socrates", "ishtar", "babylon",
};
static const char * const sm8650_projects[] = {
	"shennong", "houji", "manet", "aurora", "suiren", "ruyi", "goku",
};
static const char * const sm8750_projects[] = {
	"haotian", "dada", "miro", "xuanyuan", "bixi", "nirvana", "onyx", "luming",
};
static const char * const sm8850_projects[] = {
	"popsicle", "pudding", "pandora", "myron", "nezha", "pecan",
	"pixiu", "byron", "athens", "shuntian", "songyuan",
};

static const char *hwid_project_name(const char * const *names, size_t count)
{
	if (!project || project > count)
		return "unknown";

	return names[project - 1];
}

const char *product_name_get(void)
{
	switch (socinfo_get_id()) {
	case 0x1c9:
		return hwid_project_name(sm8450_projects, ARRAY_SIZE(sm8450_projects));
	case 0x207:
		return hwid_project_name(sm8550_projects, ARRAY_SIZE(sm8550_projects));
	case 0x22d:
		return hwid_project_name(sm8650_projects, ARRAY_SIZE(sm8650_projects));
	case 0x266:
		if (project == 8)
			return "peridot";
		if (project == 9)
			return "chenfeng";
		return "unknown";
	case 0x26a:
		return hwid_project_name(sm8750_projects, ARRAY_SIZE(sm8750_projects));
	case 0x294:
		return hwid_project_name(sm8850_projects, ARRAY_SIZE(sm8850_projects));
	default:
		return "unknown";
	}
}
EXPORT_SYMBOL(product_name_get);

uint32_t get_hw_version_platform(void)
{
	return project;
}
EXPORT_SYMBOL(get_hw_version_platform);

uint32_t get_hw_project_adc(void)
{
	return project_adc;
}
EXPORT_SYMBOL(get_hw_project_adc);

uint32_t get_hw_build_adc(void)
{
	return build_adc;
}
EXPORT_SYMBOL(get_hw_build_adc);

uint32_t get_hw_id_value(void)
{
	return hwid_value;
}
EXPORT_SYMBOL(get_hw_id_value);

uint32_t get_hw_country_version(void)
{
	return (hwid_value & HW_COUNTRY_VERSION_MASK) >> HW_COUNTRY_VERSION_SHIFT;
}
EXPORT_SYMBOL(get_hw_country_version);

uint32_t get_hw_version_major(void)
{
	return (hwid_value & HW_MAJOR_VERSION_MASK) >> HW_MAJOR_VERSION_SHIFT;
}
EXPORT_SYMBOL(get_hw_version_major);

uint32_t get_hw_version_minor(void)
{
	return (hwid_value & HW_MINOR_VERSION_MASK) >> HW_MINOR_VERSION_SHIFT;
}
EXPORT_SYMBOL(get_hw_version_minor);

uint32_t get_hw_version_build(void)
{
	return (hwid_value & HW_BUILD_VERSION_MASK) >> HW_BUILD_VERSION_SHIFT;
}
EXPORT_SYMBOL(get_hw_version_build);

static ssize_t hwid_project_show(struct kobject *kobj,
				 struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "0x%x\n", project);
}

static ssize_t hwid_value_show(struct kobject *kobj,
			      struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "0x%x\n", hwid_value);
}

static ssize_t hwid_project_adc_show(struct kobject *kobj,
				     struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", project_adc);
}

static ssize_t hwid_build_adc_show(struct kobject *kobj,
				   struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", build_adc);
}

static struct kobj_attribute hwid_project_attr = __ATTR_RO(hwid_project);
static struct kobj_attribute hwid_value_attr = __ATTR_RO(hwid_value);
static struct kobj_attribute hwid_project_adc_attr = __ATTR_RO(hwid_project_adc);
static struct kobj_attribute hwid_build_adc_attr = __ATTR_RO(hwid_build_adc);

static struct attribute *hwid_attrs[] = {
	&hwid_project_attr.attr,
	&hwid_value_attr.attr,
	&hwid_project_adc_attr.attr,
	&hwid_build_adc_attr.attr,
	NULL,
};

static const struct attribute_group hwid_attr_group = {
	.attrs = hwid_attrs,
};

static int __init hwid_module_init(void)
{
	int ret;

	hwid_kobj = kobject_create_and_add("hwid", NULL);
	if (!hwid_kobj)
		return -ENOMEM;

	ret = sysfs_create_group(hwid_kobj, &hwid_attr_group);
	if (ret) {
		kobject_put(hwid_kobj);
		hwid_kobj = NULL;
	}

	return ret;
}

static void __exit hwid_module_exit(void)
{
	if (hwid_kobj) {
		sysfs_remove_group(hwid_kobj, &hwid_attr_group);
		kobject_put(hwid_kobj);
	}
}

subsys_initcall(hwid_module_init);
module_exit(hwid_module_exit);

MODULE_AUTHOR("weixiaotian1@xiaomi.com");
MODULE_LICENSE("GPL v2");
