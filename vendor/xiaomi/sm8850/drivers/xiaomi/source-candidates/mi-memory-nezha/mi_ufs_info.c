// SPDX-License-Identifier: GPL-2.0
/* Based on MiCode erhu-w-oss mi-memory/mi_ufs_info.c. */
#include <linux/device.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/unaligned.h>
#include <scsi/scsi_host.h>

#include "mem_interface.h"
#include "mi_memory_sysfs.h"

struct mi_ufs_host_ref {
	struct Scsi_Host *host;
	struct ufs_hba *hba;
};

/* Host zero is the Nezha UFS host. A host reference alone does not pin bind. */
static int mi_memory_host_get(struct mi_ufs_host_ref *ref)
{
	struct Scsi_Host *host = scsi_host_lookup(0);
	struct ufs_hba *hba;

	if (!host)
		return -ENODEV;
	if (!host->hostt->proc_name || strcmp(host->hostt->proc_name, UFSHCD))
		goto put_host;
	hba = shost_priv(host);
	if (!hba->dev)
		goto put_host;
	device_lock(hba->dev);
	if (!hba->dev->driver || dev_get_drvdata(hba->dev) != hba) {
		device_unlock(hba->dev);
		goto put_host;
	}
	ref->host = host;
	ref->hba = hba;
	return 0;
put_host:
	scsi_host_put(host);
	return -ENODEV;
}

static void mi_memory_host_put(struct mi_ufs_host_ref *ref)
{
	device_unlock(ref->hba->dev);
	scsi_host_put(ref->host);
}

int mi_memory_read_identity(struct mi_ufs_identity *identity)
{
	struct mi_ufs_identity value = { };
	struct mi_ufs_host_ref ref;
	int ret;

	if (!identity)
		return -EINVAL;
	ret = mi_memory_host_get(&ref);
	if (ret)
		return ret;
	ret = ufs_read_desc_param(ref.hba, QUERY_DESC_IDN_DEVICE, 0,
				 DEVICE_DESC_PARAM_MANF_ID, &value.manufacturer,
				 sizeof(value.manufacturer));
	if (ret)
		goto out;
	ret = ufs_read_desc_param(ref.hba, QUERY_DESC_IDN_GEOMETRY, 0,
				 GEOMETRY_DESC_PARAM_DEV_CAP, &value.capacity_sectors,
				 sizeof(value.capacity_sectors));
	if (ret)
		goto out;
	ret = ufs_get_string_desc(ref.hba, value.product, sizeof(value.product),
				 DEVICE_DESC_PARAM_PRDCT_NAME, SD_ASCII_STD);
	if (ret)
		goto out;
	ret = ufs_get_string_desc(ref.hba, value.revision, sizeof(value.revision),
				 DEVICE_DESC_PARAM_PRDCT_REV, SD_ASCII_STD);
	if (!ret)
		*identity = value;
out:
	mi_memory_host_put(&ref);
	return ret;
}

u16 get_ufs_id(void)
{
	struct mi_ufs_host_ref ref;
	u16 manufacturer = 0;

	if (mi_memory_host_get(&ref))
		return 0;
	if (ufs_read_desc_param(ref.hba, QUERY_DESC_IDN_DEVICE, 0,
				DEVICE_DESC_PARAM_MANF_ID, &manufacturer,
				sizeof(manufacturer)))
		manufacturer = 0;
	mi_memory_host_put(&ref);
	return manufacturer;
}

struct mi_desc_field {
	const char *name;
	u8 offset;
	u8 size;
};

#define MI_FIELD(_name, _offset, _size) \
	{ .name = _name, .offset = _offset, .size = _size }

static const struct mi_desc_field mi_device_fields[] = {
	MI_FIELD("bLength", DEVICE_DESC_PARAM_LEN, 1),
	MI_FIELD("bDescriptorType", DEVICE_DESC_PARAM_TYPE, 1),
	MI_FIELD("bDevice", DEVICE_DESC_PARAM_DEVICE_TYPE, 1),
	MI_FIELD("bDeviceClass", DEVICE_DESC_PARAM_DEVICE_CLASS, 1),
	MI_FIELD("bDeviceSubClass", DEVICE_DESC_PARAM_DEVICE_SUB_CLASS, 1),
	MI_FIELD("bProtocol", DEVICE_DESC_PARAM_PRTCL, 1),
	MI_FIELD("bNumberLU", DEVICE_DESC_PARAM_NUM_LU, 1),
	MI_FIELD("bNumberWLU", DEVICE_DESC_PARAM_NUM_WLU, 1),
	MI_FIELD("bBootEnable", DEVICE_DESC_PARAM_BOOT_ENBL, 1),
	MI_FIELD("bDescrAccessEn", DEVICE_DESC_PARAM_DESC_ACCSS_ENBL, 1),
	MI_FIELD("bInitPowerMode", DEVICE_DESC_PARAM_INIT_PWR_MODE, 1),
	MI_FIELD("bHighPriorityLUN", DEVICE_DESC_PARAM_HIGH_PR_LUN, 1),
	MI_FIELD("bSecureRemovalType", DEVICE_DESC_PARAM_SEC_RMV_TYPE, 1),
	MI_FIELD("bSecurityLU", DEVICE_DESC_PARAM_SEC_LU, 1),
	MI_FIELD("Reserved", DEVICE_DESC_PARAM_BKOP_TERM_LT, 1),
	MI_FIELD("bInitActiveICCLevel", DEVICE_DESC_PARAM_ACTVE_ICC_LVL, 1),
	MI_FIELD("wSpecVersion", DEVICE_DESC_PARAM_SPEC_VER, 2),
	MI_FIELD("wManufactureDate", DEVICE_DESC_PARAM_MANF_DATE, 2),
	MI_FIELD("iManufactureName", DEVICE_DESC_PARAM_MANF_NAME, 1),
	MI_FIELD("iProductName", DEVICE_DESC_PARAM_PRDCT_NAME, 1),
	MI_FIELD("iSerialNumber", DEVICE_DESC_PARAM_SN, 1),
	MI_FIELD("iOemID", DEVICE_DESC_PARAM_OEM_ID, 1),
	MI_FIELD("wManufactureID", DEVICE_DESC_PARAM_MANF_ID, 2),
	MI_FIELD("bUD0BaseOffset", DEVICE_DESC_PARAM_UD_OFFSET, 1),
	MI_FIELD("bUDConfigPLength", DEVICE_DESC_PARAM_UD_LEN, 1),
	MI_FIELD("bDeviceRTTCap", DEVICE_DESC_PARAM_RTT_CAP, 1),
	MI_FIELD("wPeriodicRTCUpdate", DEVICE_DESC_PARAM_FRQ_RTC, 2),
	MI_FIELD("bUFSFeaturesSupport", DEVICE_DESC_PARAM_UFS_FEAT, 1),
	MI_FIELD("bFFUTimeout", DEVICE_DESC_PARAM_FFU_TMT, 1),
	MI_FIELD("bQueueDepth", DEVICE_DESC_PARAM_Q_DPTH, 1),
	MI_FIELD("wDeviceVersion", DEVICE_DESC_PARAM_DEV_VER, 2),
	MI_FIELD("bNumSecureWpArea", DEVICE_DESC_PARAM_NUM_SEC_WPA, 1),
	MI_FIELD("dPSAMaxDataSize", DEVICE_DESC_PARAM_PSA_MAX_DATA, 4),
	MI_FIELD("bPSAStateTimeout", DEVICE_DESC_PARAM_PSA_TMT, 1),
	MI_FIELD("iProductRevisionLevel", DEVICE_DESC_PARAM_PRDCT_REV, 1),
};

static const struct mi_desc_field mi_health_fields[] = {
	MI_FIELD("bLength", HEALTH_DESC_PARAM_LEN, 1),
	MI_FIELD("bDescriptorType", HEALTH_DESC_PARAM_TYPE, 1),
	MI_FIELD("bPreEOLInfo", HEALTH_DESC_PARAM_EOL_INFO, 1),
	MI_FIELD("bDeviceLifeTimeEstA", HEALTH_DESC_PARAM_LIFE_TIME_EST_A, 1),
	MI_FIELD("bDeviceLifeTimeEstB", HEALTH_DESC_PARAM_LIFE_TIME_EST_B, 1),
};

static ssize_t mi_memory_dump_descriptor(enum desc_idn id,
					 const struct mi_desc_field *fields,
					 unsigned int nr_fields, char *buf)
{
	struct mi_ufs_host_ref ref;
	u8 *descriptor;
	int length = QUERY_DESC_MAX_SIZE, ret, index, count = 0;

	descriptor = kmalloc(length, GFP_KERNEL);
	if (!descriptor)
		return -ENOMEM;
	ret = mi_memory_host_get(&ref);
	if (ret)
		goto out_free;
	ret = mi_memory_read_descriptor(ref.hba, id, 0, descriptor, &length);
	mi_memory_host_put(&ref);
	if (ret)
		goto out_free;
	for (index = 0; index < nr_fields; index++) {
		const struct mi_desc_field *field = &fields[index];
		u32 value;

		if (field->offset + field->size > length) {
			ret = -EPROTO;
			goto out_free;
		}
		if (field->size == 4)
			value = get_unaligned_be32(descriptor + field->offset);
		else if (field->size == 2)
			value = get_unaligned_be16(descriptor + field->offset);
		else
			value = descriptor[field->offset];
		count += sysfs_emit_at(buf, count,
			"Device Descriptor[Byte offset 0x%x]: %s = 0x%x\n",
			field->offset, field->name, value);
	}
	ret = count;
out_free:
	kfree(descriptor);
	return ret;
}

static ssize_t dump_device_desc_show(struct device *dev,
				     struct device_attribute *attr, char *buf)
{
	return mi_memory_dump_descriptor(QUERY_DESC_IDN_DEVICE, mi_device_fields,
					 ARRAY_SIZE(mi_device_fields), buf);
}
static DEVICE_ATTR_RO(dump_device_desc);

static ssize_t dump_health_desc_show(struct device *dev,
				     struct device_attribute *attr, char *buf)
{
	return mi_memory_dump_descriptor(QUERY_DESC_IDN_HEALTH, mi_health_fields,
					 ARRAY_SIZE(mi_health_fields), buf);
}
static DEVICE_ATTR_RO(dump_health_desc);

static ssize_t dump_string_desc_serial_show(struct device *dev,
					    struct device_attribute *attr, char *buf)
{
	struct mi_ufs_host_ref ref;
	int ret = mi_memory_host_get(&ref);

	if (ret)
		return ret;
	ret = ufs_get_string_desc(ref.hba, buf, PAGE_SIZE, DEVICE_DESC_PARAM_SN, SD_RAW);
	mi_memory_host_put(&ref);
	return ret;
}
static DEVICE_ATTR_RO(dump_string_desc_serial);

/* To be joined with the complete Nezha error/health owner before registration. */
struct attribute *mi_ufs_descriptor_attrs[] = {
	&dev_attr_dump_device_desc.attr,
	&dev_attr_dump_health_desc.attr,
	&dev_attr_dump_string_desc_serial.attr,
	NULL,
};
