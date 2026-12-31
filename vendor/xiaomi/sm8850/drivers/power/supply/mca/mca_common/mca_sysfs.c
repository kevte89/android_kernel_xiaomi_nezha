// SPDX-License-Identifier: GPL-2.0
/*
 * mca_sysfs.c
 *
 * mca sysfs driver
 *
 * Copyright (c) 2023-2023 Xiaomi Technologies Co., Ltd.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 */
#include <mca/common/mca_sysfs.h>
#include <linux/err.h>
#include <linux/version.h>

#define MCA_SYSFS_DEFAULT_DEV_NUM 5

#define MCA_DBG_ROOT_DIR "charger_debug"

static LIST_HEAD(g_mca_sysfs_list_header);
static DEFINE_MUTEX(g_mca_sysfs_class_lock);

const char *g_mca_sysfs_dev_name_list[MCA_SYSFS_DEFAULT_DEV_NUM] = {
	"charger", "fuelgauge", "typec", "battery", "hw_monitor",
};

static struct mca_sysfs_class_node *
mca_sysfs_get_class_node(const char *cls_name)
{
	struct list_head *header = &g_mca_sysfs_list_header;
	struct mca_sysfs_class_node *l_node = NULL;

	if (list_empty(header))
		return NULL;

	list_for_each_entry(l_node, header, node) {
		if (!strcmp(l_node->class_name, cls_name))
			return l_node;
	}

	return NULL;
}

static struct mca_sysfs_class_node *
mca_sysfs_get_or_create_class(const char *cls_name)
{
	struct list_head *header = &g_mca_sysfs_list_header;
	struct mca_sysfs_class_node *l_node = NULL;

	mutex_lock(&g_mca_sysfs_class_lock);
	l_node = mca_sysfs_get_class_node(cls_name);
	if (l_node)
		goto find_node;

	l_node = kmalloc(sizeof(*l_node), GFP_KERNEL);
	if (!l_node)
		goto failed;

	l_node->class_name = cls_name;
#if 0
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 6, 9))
	l_node->mca_class = class_create(cls_name);
#else
	l_node->mca_class = class_create(THIS_MODULE, cls_name);
#endif
#endif

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 6, 0)
	l_node->mca_class = class_create(THIS_MODULE, cls_name);
#else
	l_node->mca_class = class_create(cls_name);
#endif

	if (IS_ERR(l_node->mca_class)) {
		kfree(l_node);
		goto failed;
	}
	INIT_LIST_HEAD(&l_node->dev_list_header);
	list_add_tail(&l_node->node, header);

find_node:
	mutex_unlock(&g_mca_sysfs_class_lock);
	return l_node;
failed:
	mutex_unlock(&g_mca_sysfs_class_lock);
	return NULL;
}

static struct device *
mca_sysfs_get_device(struct mca_sysfs_class_node *class_node, const char *name)
{
	struct mca_sysfs_dev_node *dev_node = NULL;

	if (list_empty(&class_node->dev_list_header))
		return NULL;

	list_for_each_entry(dev_node, &class_node->dev_list_header, node) {
		if (!strcmp(dev_node->name, name))
			return dev_node->dev;
	}

	return NULL;
}

struct device *mca_sysfs_create_group(const char *cls_name,
				      const char *dev_name,
				      const struct attribute_group *group)
{
	struct device *l_device = NULL;
	struct mca_sysfs_class_node *class_node = NULL;
	struct mca_sysfs_dev_node *dev_node = NULL;

	if (!cls_name || !dev_name || !group)
		return NULL;

	class_node = mca_sysfs_get_or_create_class(cls_name);
	if (!class_node) {
		pr_err("can not find class %s", cls_name);
		return NULL;
	}

	l_device = device_create(class_node->mca_class, NULL, 0, NULL, "%s",
				 dev_name);
	if (IS_ERR(l_device)) {
		pr_err("create device %s fai\n", dev_name);
		return NULL;
	}

	if (sysfs_create_group(&l_device->kobj, group)) {
		pr_err("%s creat sys group fail\n", dev_name);
		goto error;
	}

	dev_node = kmalloc(sizeof(*dev_node), GFP_KERNEL);
	if (!dev_node) {
		sysfs_remove_group(&l_device->kobj, group);
		goto error;
	}
	dev_node->name = dev_name;
	dev_node->dev = l_device;
	mutex_lock(&g_mca_sysfs_class_lock);
	list_add_tail(&dev_node->node, &class_node->dev_list_header);
	mutex_unlock(&g_mca_sysfs_class_lock);
	pr_info("group %s/%s create succ\n", cls_name, dev_name);
	return l_device;

error:
	device_unregister(l_device);
	return NULL;
}
EXPORT_SYMBOL(mca_sysfs_create_group);

void mca_sysfs_remove_group(const char *cls_name, struct device *dev,
			    const struct attribute_group *group)
{
	struct mca_sysfs_class_node *class_node = NULL;
	struct mca_sysfs_dev_node *dev_node, *temp_node;

	if (IS_ERR_OR_NULL(dev) || !group)
		return;

	sysfs_remove_group(&dev->kobj, group);
	class_node = mca_sysfs_get_class_node(cls_name);
	if (class_node) {
		mutex_lock(&g_mca_sysfs_class_lock);
		list_for_each_entry_safe(dev_node, temp_node,
					 &class_node->dev_list_header, node) {
			if (dev_node->dev == dev) {
				list_del(&dev_node->node);
				kfree(dev_node);
				break;
			}
		}
		mutex_unlock(&g_mca_sysfs_class_lock);
	}
	device_unregister(dev);
}
EXPORT_SYMBOL(mca_sysfs_remove_group);

int mca_sysfs_create_link_group(const char *dev_name, const char *link_name,
				struct device *target_dev,
				const struct attribute_group *group)
{
	struct device *dev;
	struct mca_sysfs_class_node *class_node = NULL;

	if (!dev_name || !link_name || !target_dev || !group)
		return -1;

	class_node = mca_sysfs_get_class_node("xm_power");
	if (!class_node || !class_node->mca_class)
		return -1;

	dev = mca_sysfs_get_device(class_node, dev_name);
	if (!dev)
		return -1;

	if (sysfs_create_group(&target_dev->kobj, group))
		return -1;

	if (sysfs_create_link(&dev->kobj, &target_dev->kobj, link_name))
		return -1;

	pr_info("creat %s/%s success\n", dev_name, link_name);
	return 0;
}
EXPORT_SYMBOL(mca_sysfs_create_link_group);

void mca_sysfs_remove_link_group(const char *dev_name, const char *link_name,
				 struct device *target_dev,
				 const struct attribute_group *group)
{
	struct device *dev;
	struct mca_sysfs_class_node *class_node = NULL;

	if (!dev_name || !link_name || !target_dev || !group)
		return;

	class_node = mca_sysfs_get_class_node("xm_power");
	if (!class_node || !class_node->mca_class)
		return;

	dev = mca_sysfs_get_device(class_node, dev_name);
	if (!dev)
		return;

	sysfs_remove_link(&dev->kobj, link_name);
	sysfs_remove_group(&target_dev->kobj, group);
}
EXPORT_SYMBOL(mca_sysfs_remove_link_group);

int mca_sysfs_create_files(const char *dev_name,
			   struct mca_sysfs_attr_info *attr,
			   const int attr_size)
{
	struct device *dev;
	struct mca_sysfs_class_node *class_node = NULL;
	int ret = 0;

	if (!dev_name || !attr)
		return -1;

	class_node = mca_sysfs_get_class_node("xm_power");
	if (!class_node || !class_node->mca_class)
		return -1;

	dev = mca_sysfs_get_device(class_node, dev_name);
	if (!dev)
		return -1;

	for (int i = 0; i < attr_size; i++) {
		ret = sysfs_create_file(&dev->kobj, &attr[i].attr.attr);
		if (ret) {
			pr_err("creat %s file failed\n",
			       attr[i].attr.attr.name);
			sysfs_remove_file(&dev->kobj, &attr[i].attr.attr);
		}
	}
	return ret;
}
EXPORT_SYMBOL(mca_sysfs_create_files);

void mca_sysfs_init_attrs(struct attribute **attrs,
			  struct mca_sysfs_attr_info *attr_info, int size)
{
	int i;

	if (!attrs || !attr_info)
		return;

	for (i = 0; i < size; i++)
		attrs[i] = &attr_info[i].attr.attr;

	attrs[size] = NULL;
}
EXPORT_SYMBOL(mca_sysfs_init_attrs);

struct mca_sysfs_attr_info *
mca_sysfs_lookup_attr(const char *name, struct mca_sysfs_attr_info *attr_info,
		      int size)
{
	int i;

	if (!name || !attr_info)
		return NULL;

	for (i = 0; i < size; i++) {
		if (!strcmp(name, attr_info[i].attr.attr.name))
			return &attr_info[i];
	}

	return NULL;
}
EXPORT_SYMBOL(mca_sysfs_lookup_attr);

static void mca_sysfs_release_classes(void)
{
	struct mca_sysfs_class_node *class_node, *next_class;
	struct mca_sysfs_dev_node *dev_node, *next_dev;
	LIST_HEAD(classes);

	mutex_lock(&g_mca_sysfs_class_lock);
	list_splice_init(&g_mca_sysfs_list_header, &classes);
	mutex_unlock(&g_mca_sysfs_class_lock);
	list_for_each_entry_safe(class_node, next_class, &classes, node) {
		list_for_each_entry_safe(dev_node, next_dev,
					 &class_node->dev_list_header, node) {
			list_del(&dev_node->node);
			device_unregister(dev_node->dev);
			kfree(dev_node);
		}
		list_del(&class_node->node);
		class_destroy(class_node->mca_class);
		kfree(class_node);
	}
}

static int mca_sysfs_init(void)
{
	struct mca_sysfs_dev_node *dev_node = NULL;
	struct mca_sysfs_class_node *class_node = NULL;
	int i, ret;

	class_node = mca_sysfs_get_or_create_class("xm_power");
	if (!class_node)
		return -ENOMEM;

	for (i = 0; i < MCA_SYSFS_DEFAULT_DEV_NUM; i++) {
		dev_node = kmalloc(sizeof(*dev_node), GFP_KERNEL);
		if (!dev_node) {
			ret = -ENOMEM;
			goto error;
		}
		dev_node->name = g_mca_sysfs_dev_name_list[i];
		dev_node->dev = device_create(class_node->mca_class, NULL, 0,
					      NULL, "%s", dev_node->name);
		if (IS_ERR(dev_node->dev)) {
			pr_err("create device %s fail\n", dev_node->name);
			ret = PTR_ERR(dev_node->dev);
			kfree(dev_node);
			goto error;
		}
		mutex_lock(&g_mca_sysfs_class_lock);
		list_add_tail(&dev_node->node, &class_node->dev_list_header);
		mutex_unlock(&g_mca_sysfs_class_lock);
		dev_node = NULL;
	}

	return 0;
error:
	mca_sysfs_release_classes();
	return ret;
}

static struct dentry *g_mca_dbg_dir;
static DEFINE_MUTEX(g_mca_debugfs_dir_lock);

#ifdef CONFIG_DEBUG_FS
struct mca_debugfs_group {
	struct list_head node;
	struct mca_debugfs_attr_data *attrs;
	struct dentry *files[];
};

static LIST_HEAD(g_mca_debugfs_groups);

static int mca_debugfs_template_show(struct seq_file *s, void *d)
{
	struct mca_debugfs_attr_data *pattr = s->private;
	char *buf = NULL;
	ssize_t ret;

	if (!pattr || !pattr->attr_info->show) {
		pr_err("invalid show\n");
		return -EINVAL;
	}

	buf = kzalloc(PAGE_SIZE, GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	ret = pattr->attr_info->show(pattr, buf);
	if (ret > PAGE_SIZE)
		ret = -EOVERFLOW;
	if (ret >= 0)
		ret = seq_write(s, buf, ret);
	kfree(buf);

	return ret;
}

static ssize_t mca_debugfs_template_write(struct file *file,
					  const char __user *data, size_t size,
					  loff_t *ppos)
{
	struct mca_debugfs_attr_data *pattr = NULL;
	char *buf = NULL;
	ssize_t ret;

	pattr = ((struct seq_file *)file->private_data)->private;
	if (!pattr || !pattr->attr_info->store) {
		pr_err("invalid store\n");
		return -EINVAL;
	}

	buf = kzalloc(PAGE_SIZE, GFP_KERNEL);
	if (!buf)
		return -ENOMEM;

	if (size >= PAGE_SIZE) {
		pr_err("input too long\n");
		kfree(buf);
		return -ENOMEM;
	}

	if (copy_from_user(buf, data, size)) {
		pr_err("can not copy data form user to kernel\n");
		kfree(buf);
		return -ENOSPC;
	}
	buf[size] = '\0';

	ret = pattr->attr_info->store(pattr, buf, size);
	kfree(buf);

	pr_err("store: %s ret=%zd\n", pattr->attr_info->file, ret);
	return ret;
}

static int mca_debugfs_template_open(struct inode *inode, struct file *file)
{
	return single_open(file, mca_debugfs_template_show, inode->i_private);
}

static const struct file_operations mca_debugfs_template_fops = {
	.owner = THIS_MODULE,
	.open = mca_debugfs_template_open,
	.read = seq_read,
	.write = mca_debugfs_template_write,
	.release = single_release,
};

static struct dentry *mca_debugfs_get_or_create_dir(const char *dir_name)
{
	struct dentry *dir;

	if (!g_mca_dbg_dir)
		return NULL;

	dir = debugfs_lookup(dir_name, g_mca_dbg_dir);
	if (IS_ERR_OR_NULL(dir)) {
		dir = debugfs_create_dir(dir_name, g_mca_dbg_dir);
		if (!IS_ERR_OR_NULL(dir))
			dget(dir);
	}
	if (IS_ERR_OR_NULL(dir)) {
		pr_err("%s dir create fail", dir_name);
		return NULL;
	}
	return dir;
}

int mca_debugfs_create_group(const char *dir_name,
			     struct mca_debugfs_attr_info *attr_info,
			     const int attr_size, void *dev_data)
{
	struct dentry *dir;
	struct mca_debugfs_group *group;
	int i, ret = -ENOMEM;

	if (!dir_name || !attr_info || attr_size <= 0)
		return -EINVAL;

	group = kzalloc(struct_size(group, files, attr_size), GFP_KERNEL);
	if (!group)
		return -ENOMEM;
	group->attrs = kcalloc(attr_size, sizeof(*group->attrs), GFP_KERNEL);
	if (!group->attrs) {
		kfree(group);
		return -ENOMEM;
	}

	mutex_lock(&g_mca_debugfs_dir_lock);
	dir = mca_debugfs_get_or_create_dir(dir_name);
	if (!dir)
		goto out_free;

	for (i = 0; i < attr_size; i++) {
		group->attrs[i].attr_info = &attr_info[i];
		group->attrs[i].private = dev_data;
		group->files[i] = debugfs_create_file(attr_info[i].file,
						    attr_info[i].mode, dir,
						    &group->attrs[i],
						    &mca_debugfs_template_fops);
		if (IS_ERR_OR_NULL(group->files[i])) {
			pr_err("%s file create fail", attr_info[i].file);
			ret = group->files[i] ? PTR_ERR(group->files[i]) : -ENOMEM;
			mutex_unlock(&g_mca_debugfs_dir_lock);
			while (i--)
				debugfs_remove(group->files[i]);
			dput(dir);
			goto free_group;
		}
	}
	list_add_tail(&group->node, &g_mca_debugfs_groups);
	dput(dir);
	mutex_unlock(&g_mca_debugfs_dir_lock);
	return 0;

out_free:
	mutex_unlock(&g_mca_debugfs_dir_lock);
free_group:
	kfree(group->attrs);
	kfree(group);
	return ret;
}
EXPORT_SYMBOL(mca_debugfs_create_group);

static void mca_debugfs_release_groups(void)
{
	struct mca_debugfs_group *group, *next;

	list_for_each_entry_safe(group, next, &g_mca_debugfs_groups, node) {
		list_del(&group->node);
		kfree(group->attrs);
		kfree(group);
	}
}

static int mca_debugfs_init(void)
{
	int rc = 0;

	g_mca_dbg_dir = debugfs_create_dir(MCA_DBG_ROOT_DIR, NULL);
	if (IS_ERR_OR_NULL(g_mca_dbg_dir)) {
		rc = PTR_ERR(g_mca_dbg_dir);
		if (!rc)
			rc = -ENOMEM;
		g_mca_dbg_dir = NULL;
		pr_err("Failed to create charger debugfs root directory: %d\n",
		       rc);
	}
	return rc;
}
#else
static void mca_debugfs_release_groups(void)
{
}

int mca_debugfs_create_group(const char *dir_name,
			     struct mca_debugfs_attr_info *attr_info,
			     const int attr_size, void *dev_data)
{
	return 0;
}
EXPORT_SYMBOL(mca_debugfs_create_group);

static int mca_debugfs_init(void)
{
	return 0;
}
#endif

static int __init mca_fs_init(void)
{
	int ret;

	ret = mca_sysfs_init();
	if (ret)
		return ret;
	ret = mca_debugfs_init();
	if (ret)
		pr_warn("MCA debugfs unavailable: %d\n", ret);
	return 0;
}

static void __exit mca_fs_exit(void)
{
	debugfs_remove_recursive(g_mca_dbg_dir);
	mca_debugfs_release_groups();
	mca_sysfs_release_classes();
}

module_init(mca_fs_init);
module_exit(mca_fs_exit);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("sysfs for xiaomi power driver");
MODULE_AUTHOR("liyuze1@xiaomi.com");
