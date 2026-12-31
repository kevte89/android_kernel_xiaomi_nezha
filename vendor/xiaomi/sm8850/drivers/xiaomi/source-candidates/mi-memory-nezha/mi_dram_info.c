// SPDX-License-Identifier: GPL-2.0
/* Based on MiCode erhu-w-oss mi-memory/mi_dram_info.c. */
#include <linux/errno.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/sysfs.h>

#include "mi_memory_sysfs.h"

struct mi_ddr_info {
	u8 size;
	u8 manufacturer;
	u8 manufacturing_info;
	u8 mr8;
	u32 type;
};

enum mi_ddr_field {
	MI_DDR_SIZE,
	MI_DDR_MANUFACTURER,
	MI_DDR_TYPE,
	MI_DDR_MANUFACTURING_INFO,
	MI_DDR_MR8,
};

static DEFINE_MUTEX(ddr_info_lock);
static struct mi_ddr_info ddr_info;
static bool ddr_info_ready;
static int ddr_field_status[5];

static int mi_ddr_read_byte(struct device_node *node, const char *property,
			    u8 *value)
{
	u32 raw;
	int ret = of_property_read_u32(node, property, &raw);

	if (ret)
		return ret;
	if (raw > U8_MAX)
		return -ERANGE;
	*value = raw;
	return 0;
}

static int mi_ddr_init(void)
{
	struct device_node *node;
	const char *manufacturing_property;

	if (ddr_info_ready)
		return 0;
	node = of_find_node_by_path("/memory");
	if (!node)
		return -ENODEV;
	ddr_field_status[MI_DDR_SIZE] = mi_ddr_read_byte(node, "ddr_size",
						      &ddr_info.size);
	ddr_field_status[MI_DDR_MANUFACTURER] = mi_ddr_read_byte(node,
					"ddr_manufacturer_id", &ddr_info.manufacturer);
	ddr_field_status[MI_DDR_TYPE] = of_property_read_u32(node,
							 "ddr_device_type", &ddr_info.type);
	switch (ddr_info.manufacturer) {
	case 0x01:
	case 0x06:
	case 0xff:
		manufacturing_property = "ddr_mr6";
		break;
	case 0x13:
	case 0x8f:
		manufacturing_property = "ddr_mr7";
		break;
	default:
		manufacturing_property = NULL;
		break;
	}
	ddr_field_status[MI_DDR_MANUFACTURING_INFO] = manufacturing_property ?
		mi_ddr_read_byte(node, manufacturing_property, &ddr_info.manufacturing_info) :
		-ENODATA;
	ddr_field_status[MI_DDR_MR8] = mi_ddr_read_byte(node, "ddr_mr8", &ddr_info.mr8);
	of_node_put(node);
	ddr_info_ready = true;
	return 0;
}

static int mi_ddr_value(enum mi_ddr_field field, u32 *value)
{
	int ret;

	if (!value || field < MI_DDR_SIZE || field > MI_DDR_MR8)
		return -EINVAL;
	mutex_lock(&ddr_info_lock);
	ret = mi_ddr_init();
	if (ret)
		goto out;
	ret = ddr_field_status[field];
	if (ret)
		goto out;
	switch (field) {
	case MI_DDR_SIZE:
		*value = ddr_info.size;
		break;
	case MI_DDR_MANUFACTURER:
		*value = ddr_info.manufacturer;
		break;
	case MI_DDR_TYPE:
		*value = ddr_info.type;
		break;
	case MI_DDR_MANUFACTURING_INFO:
		*value = ddr_info.manufacturing_info;
		break;
	case MI_DDR_MR8:
		*value = ddr_info.mr8;
		break;
	}
out:
	mutex_unlock(&ddr_info_lock);
	return ret;
}

/* The byte-returning legacy getters use zero for an unknown DT field. */
#define MI_DDR_GETTER(name, field) \
u8 name(void) \
{ \
	u32 value; \
	return mi_ddr_value(field, &value) ? 0 : value; \
}

MI_DDR_GETTER(get_ddr_size, MI_DDR_SIZE)
MI_DDR_GETTER(get_ddr_id, MI_DDR_MANUFACTURER)
MI_DDR_GETTER(get_ddr_mfg_info, MI_DDR_MANUFACTURING_INFO)
MI_DDR_GETTER(get_ddr_mr8, MI_DDR_MR8)

int get_ddr_type(void)
{
	u32 value;
	int ret = mi_ddr_value(MI_DDR_TYPE, &value);

	return ret ? ret : (int)value;
}

static const char *mi_ddr_vendor(u32 id)
{
	switch (id) {
	case 0x01: return "SAMSUNG";
	case 0x03: return "ELPIDA";
	case 0x05: return "NANYA";
	case 0x06: return "SKHYNIX";
	case 0x0e: return "INTEL";
	case 0x13:
	case 0x8f: return "CXMT";
	case 0xff: return "MICRON";
	default: return "UNKNOWN";
	}
}

#define MI_DDR_ATTRIBUTE(name, field, fmt) \
static ssize_t name##_show(struct device *dev, struct device_attribute *attr, char *buf) \
{ \
	u32 value; \
	int ret = mi_ddr_value(field, &value); \
	return ret ? ret : sysfs_emit(buf, fmt, value); \
} \
static DEVICE_ATTR_RO(name)

MI_DDR_ATTRIBUTE(ddr_size, MI_DDR_SIZE, "%u\n");
MI_DDR_ATTRIBUTE(ddr_id, MI_DDR_MANUFACTURER, "0x%02x\n");
MI_DDR_ATTRIBUTE(ddr_type, MI_DDR_TYPE, "0x%x\n");
MI_DDR_ATTRIBUTE(ddr_mfg_info, MI_DDR_MANUFACTURING_INFO, "0x%02x\n");
MI_DDR_ATTRIBUTE(ddr_mr8, MI_DDR_MR8, "0x%02x\n");

static ssize_t ddr_vendor_show(struct device *dev, struct device_attribute *attr,
			      char *buf)
{
	u32 id;
	int ret = mi_ddr_value(MI_DDR_MANUFACTURER, &id);

	return ret ? ret : sysfs_emit(buf, "%s\n", mi_ddr_vendor(id));
}
static DEVICE_ATTR_RO(ddr_vendor);

static struct attribute *dram_sysfs[] = {
	&dev_attr_ddr_size.attr,
	&dev_attr_ddr_id.attr,
	&dev_attr_ddr_vendor.attr,
	&dev_attr_ddr_type.attr,
	&dev_attr_ddr_mr8.attr,
	&dev_attr_ddr_mfg_info.attr,
	NULL,
};

const struct attribute_group dram_sysfs_group = {
	.name = "ddr",
	.attrs = dram_sysfs,
};
