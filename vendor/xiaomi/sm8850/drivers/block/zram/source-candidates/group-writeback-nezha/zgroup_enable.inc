/* SPDX-License-Identifier: GPL-2.0 */
/* Include in the paired zram_drv.c after dev_to_zram() and init_done(). */
static ssize_t zgroup_enable_show(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	struct zram *zram = dev_to_zram(dev);
	bool enabled;

	down_read(&zram->init_lock);
	enabled = zram->zgroup_enable;
	up_read(&zram->init_lock);
	return scnprintf(buf, PAGE_SIZE, "%d\n", enabled);
}

static ssize_t zgroup_enable_store(struct device *dev,
				  struct device_attribute *attr,
				  const char *buf, size_t count)
{
	struct zram *zram = dev_to_zram(dev);
	unsigned long long value;

	if (kstrtoull(buf, 10, &value))
		return -EINVAL;
	down_write(&zram->init_lock);
	if (init_done(zram)) {
		up_write(&zram->init_lock);
		pr_info("Can't enable zgroup for initialized device\n");
		return -EBUSY;
	}
	zram->zgroup_enable = value != 0;
	up_write(&zram->init_lock);
	return count;
}
