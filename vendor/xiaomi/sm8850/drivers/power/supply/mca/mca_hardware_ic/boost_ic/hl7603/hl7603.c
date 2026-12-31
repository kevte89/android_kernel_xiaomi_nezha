// SPDX-License-Identifier: GPL-2.0
/*
 * hl7603.c
 *
 * boost bypass ic driver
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
#include <mca/common/mca_log.h>
#include <mca/common/mca_event.h>
#include <mca/common/mca_parse_dts.h>
#include <mca/common/mca_sysfs.h>
#include <mca/common/mca_panel.h>
#include <mca/common/mca_workqueue.h>
#include <linux/string.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/i2c.h>
#include "inc/hl7603.h"

#ifndef MCA_LOG_TAG
#define MCA_LOG_TAG "boost_hl7603"
#endif

#define VOUT_THRSHOLD_DEFAULT 3400

/* OS4.0.5.0 panel notifications; the shared XRING enum uses other IDs. */
#define HL7603_PANEL_SCREEN_STATE 0x41
#define HL7603_PANEL_HBM_STATE 0x42

static int hl7603_set_voltage_threshold(struct boost_bypass_dev *info,
					u32 vout_threshold);

#ifdef CONFIG_DEBUG_FS
enum boost_attr_list {
	BOOST_PROP_VOUT_THRESHOLD,
	BOOST_PROP_CHIP_ID,
	BOOST_PROP_ADDRESS,
	BOOST_PROP_COUNT,
	BOOST_PROP_DATA,
	BOOST_PROP_MAX,
};

static ssize_t boost_debugfs_show(void *priv_data, char *buf)
{
	struct mca_debugfs_attr_data *attr_data =
		(struct mca_debugfs_attr_data *)priv_data;
	struct mca_debugfs_attr_info *attr_info = attr_data->attr_info;
	struct boost_bypass_dev *dev_data =
		(struct boost_bypass_dev *)attr_data->private;
	int val;
	unsigned int i, nr, address;
	ssize_t count = 0;

	if (!dev_data || !attr_info) {
		mca_log_err("null pointer show\n");
		return count;
	}
	switch (attr_info->debugfs_attr_name) {
	case BOOST_PROP_VOUT_THRESHOLD:
		val = i2c_smbus_read_byte_data(dev_data->client, VOUT_REG);
		if (val < 0)
			return val;
		count = scnprintf(buf, PAGE_SIZE, "%02x", val);
		break;
	case BOOST_PROP_CHIP_ID:
		val = i2c_smbus_read_byte_data(dev_data->client, HL7603_DEVICE_ID);
		if (val < 0)
			return val;
		count = scnprintf(buf, PAGE_SIZE, "%02x", val);
		break;
	case BOOST_PROP_ADDRESS:
		count = scnprintf(buf, PAGE_SIZE, "%02x", READ_ONCE(dev_data->debug_address));
		break;
	case BOOST_PROP_COUNT:
		count = scnprintf(buf, PAGE_SIZE, "%d", READ_ONCE(dev_data->debug_count));
		break;
	case BOOST_PROP_DATA:
		address = READ_ONCE(dev_data->debug_address);
		nr = min(READ_ONCE(dev_data->debug_count), 0x100U - address);
		for (i = 0; i < nr; i++) {
			val = i2c_smbus_read_byte_data(dev_data->client,
					address + i);
			if (val < 0)
				return val;
			count += scnprintf(buf + count, PAGE_SIZE - count,
					"%02x: %02x\n", address + i, val);
		}
		break;
	default:
		break;
	}
	return count;
}

static ssize_t boost_debugfs_store(void *priv_data, const char *buf,
				   size_t count)
{
	struct mca_debugfs_attr_data *attr_data =
		(struct mca_debugfs_attr_data *)priv_data;
	struct mca_debugfs_attr_info *attr_info = attr_data->attr_info;
	struct boost_bypass_dev *dev_data =
		(struct boost_bypass_dev *)attr_data->private;
	int val = 0;
	int ret = 0;

	if (!dev_data || !attr_info) {
		mca_log_err("null pointer store\n");
		return count;
	}

	if (kstrtoint(buf, 0, &val))
		return -EINVAL;

	switch (attr_info->debugfs_attr_name) {
	case BOOST_PROP_VOUT_THRESHOLD:
		ret = hl7603_set_voltage_threshold(dev_data, val);
		if (ret < 0)
			mca_log_err("BOOST_PROP_VOUT_THRESHOLD store fail\n");
		break;
	case BOOST_PROP_ADDRESS:
		if (val < 0 || val > U8_MAX)
			return -EINVAL;
		WRITE_ONCE(dev_data->debug_address, val);
		break;
	case BOOST_PROP_COUNT:
		if (val < 0 || val > 0x100)
			return -EINVAL;
		WRITE_ONCE(dev_data->debug_count, val);
		break;
	case BOOST_PROP_DATA:
		if (val < 0 || val > U8_MAX)
			return -EINVAL;
		ret = i2c_smbus_write_byte_data(dev_data->client,
				READ_ONCE(dev_data->debug_address), val);
		if (ret < 0)
			return ret;
		break;
	default:
		break;
	}

	return count;
}

struct mca_debugfs_attr_info boost_debugfs_field_tbl[] = {
	mca_debugfs_attr(boost_debugfs, 0664, BOOST_PROP_VOUT_THRESHOLD, vout),
	mca_debugfs_attr(boost_debugfs, 0444, BOOST_PROP_CHIP_ID, chip_id),
	mca_debugfs_attr(boost_debugfs, 0664, BOOST_PROP_ADDRESS, address),
	mca_debugfs_attr(boost_debugfs, 0664, BOOST_PROP_COUNT, count),
	mca_debugfs_attr(boost_debugfs, 0664, BOOST_PROP_DATA, data),
};

#define BOOST_DEBUGFS_ATTRS_SIZE ARRAY_SIZE(boost_debugfs_field_tbl)
#endif

static int hl7603_parse_dt(struct boost_bypass_dev *info)
{
	struct device_node *np = info->dev->of_node;

	if (!np) {
		mca_log_err("device tree info missing\n");
		return -1;
	}
	mca_parse_dts_u32(np, "vout_threshold", &(info->vout_threshold),
			  VOUT_THRSHOLD_DEFAULT);
	info->suport_hbm = of_property_read_bool(np, "support_hbm");
	info->support_get_sts = of_property_read_bool(np, "support_get_sts");
	if (info->suport_hbm)
		mca_parse_dts_u32(np, "hbm_vout_threshold",
				  &(info->hbm_vout_threshold),
				  VOUT_THRSHOLD_DEFAULT);

	return 0;
}

static int hl7603_set_voltage_threshold(struct boost_bypass_dev *info,
					u32 vout_threshold)
{
	u8 val;
	u32 base = info->chip_type == HL7603 ? VOUT_REG_BASE : HL7606_VOUT_REG_BASE;
	int ret;

	if ((vout_threshold > VOUT_REG_MAX) || vout_threshold < base) {
		mca_log_err("vout_threshold no valid %d", info->vout_threshold);
		return -1;
	}
	val = (vout_threshold - base) / VOUT_REG_STEP;

	ret = i2c_smbus_write_byte_data(info->client, VOUT_REG, val);
	if (ret < 0) {
		mca_log_err("i2c read reg 0x%02X faild\n", VOUT_REG);
		return ret;
	}
	ret = i2c_smbus_read_byte_data(info->client, VOUT_REG);
	if (ret < 0)
		return ret;
	mca_log_info("i2c read reg [0x%02X]=[%d]\n", VOUT_REG, ret);

	return 0;
}

static int hl7603_set_mode_switch_cfg(struct boost_bypass_dev *info, u8 mode)
{
	int ret, lock_ret;

	mutex_lock(&info->io_lock);
	ret = i2c_smbus_write_byte_data(info->client,
			HL7606_MODE_ACCESS_REG, HL7606_MODE_UNLOCK);
	if (!ret) {
		ret = i2c_smbus_write_byte_data(info->client, HL7606_MODE_REG, mode);
		lock_ret = i2c_smbus_write_byte_data(info->client,
				HL7606_MODE_ACCESS_REG, HL7606_MODE_LOCK);
		if (!ret)
			ret = lock_ret;
	}
	mutex_unlock(&info->io_lock);
	return ret;
}

static int hl7606_is_power_good(struct boost_bypass_dev *info)
{
	int i, val;

	for (i = 0; i < 3; i++) {
		val = i2c_smbus_read_byte_data(info->client, STATUS);
		if (val < 0)
			return val;
		if (val & HL7606_POWER_GOOD)
			return 1;
	}
	return 0;
}

static void hl7606_check_power_good_work(struct work_struct *work)
{
	struct boost_bypass_dev *info = container_of(to_delayed_work(work),
			struct boost_bypass_dev, power_good_work);
	int ret;

	if (info->chip_type != HL7606)
		return;
	ret = hl7606_is_power_good(info);
	if (!ret)
		ret = hl7603_set_mode_switch_cfg(info, HL7606_MODE_BYPASS);
	if (ret < 0)
		mca_log_err("power-good check failed: %d\n", ret);
}

static int hl7603_init_device(struct boost_bypass_dev *info)
{
	int val, ret;

	val = i2c_smbus_read_byte_data(info->client, HL7603_DEVICE_ID);
	if (val < 0)
		return val;
	if ((val & 0xf0) == 0xb0)
		info->chip_type = HL7603;
	else if ((val & 0xf0) == 0xd0)
		info->chip_type = HL7606;
	else if (val == 0x06)
		info->chip_type = HL7606_ID06;
	else
		return -ENODEV;

	if (info->chip_type != HL7603) {
		val = i2c_smbus_read_byte_data(info->client, HL7606_FSW_REG);
		if (val < 0)
			return val;
		ret = i2c_smbus_write_byte_data(info->client, HL7606_FSW_REG,
				val | HL7606_FSW_CFG);
		if (ret < 0)
			return ret;
		ret = i2c_smbus_write_byte_data(info->client, ILIMSET1, HL7606_OCP_CFG);
		if (ret < 0)
			return ret;
	}
	ret = hl7603_set_voltage_threshold(info, info->vout_threshold);
	if (ret < 0 || info->chip_type != HL7606)
		return ret;

	ret = hl7606_is_power_good(info);
	if (ret < 0)
		return ret;
	if (!ret)
		return hl7603_set_mode_switch_cfg(info, HL7606_MODE_BYPASS);
	val = i2c_smbus_read_byte_data(info->client, HL7606_MODE_REG);
	if (val < 0)
		return val;
	if (val == HL7606_MODE_BYPASS)
		return 0;
	return hl7603_set_mode_switch_cfg(info, HL7606_MODE_AUTO);
}

static int hl7603_panel_notifier_cb(struct notifier_block *nb,
				    unsigned long event, void *val)
{
	struct boost_bypass_dev *info =
		container_of(nb, struct boost_bypass_dev, panel_nb);

	switch (event) {
	case HL7603_PANEL_HBM_STATE:
		if (info->suport_hbm)
			hl7603_set_voltage_threshold(
				info, *(int *)val ? info->hbm_vout_threshold :
						    info->vout_threshold);
		break;
	case HL7603_PANEL_SCREEN_STATE:
		if (info->support_get_sts && READ_ONCE(info->screen_on) != !!*(int *)val) {
			WRITE_ONCE(info->screen_on, !!*(int *)val);
			if (!*(int *)val)
				mca_queue_delayed_work(&info->power_good_work, 0);
		}
		break;
	default:
		break;
	}

	return NOTIFY_DONE;
}

static int hl7603_probe(struct i2c_client *client)
{
	int ret;
	struct boost_bypass_dev *info;

	mca_log_info("%s start probe\n", __func__);
	info = devm_kzalloc(&client->dev, sizeof(*info), GFP_KERNEL);
	if (!info)
		return -ENOMEM;

	info->client = client;
	info->dev = &client->dev;
	info->screen_on = true;
	mutex_init(&info->io_lock);
	INIT_DELAYED_WORK(&info->power_good_work, hl7606_check_power_good_work);
	i2c_set_clientdata(client, info);
	ret = hl7603_parse_dt(info);
	if (!ret)
		ret = hl7603_init_device(info);
	if (ret) {
		mca_log_err("failed to init hl7603\n");
		return ret;
	}
	info->panel_nb.notifier_call = hl7603_panel_notifier_cb;
	ret = mca_event_block_notify_register(MCA_EVENT_TYPE_PANEL, &info->panel_nb);
	if (ret)
		return ret;

#ifdef CONFIG_DEBUG_FS
	ret = mca_debugfs_create_group("hl7603", boost_debugfs_field_tbl,
				     BOOST_DEBUGFS_ATTRS_SIZE, info);
	info->debugfs_registered = !ret;
	if (ret)
		mca_log_err("debugfs group failed: %d\n", ret);
#endif

	mca_log_err("probe success\n");
	return 0;
}

static void hl7603_remove(struct i2c_client *client)
{
	struct boost_bypass_dev *info = i2c_get_clientdata(client);

	mca_event_block_notify_unregister(MCA_EVENT_TYPE_PANEL,
					  &info->panel_nb);
	cancel_delayed_work_sync(&info->power_good_work);
#ifdef CONFIG_DEBUG_FS
	if (info->debugfs_registered) {
		struct dentry *root = debugfs_lookup("charger_debug", NULL);

		if (!IS_ERR_OR_NULL(root)) {
			debugfs_lookup_and_remove("hl7603", root);
			dput(root);
		}
	}
#endif
	devm_kfree(&client->dev, info);
}

static const struct of_device_id hl7603_of_match[] = {
	{ .compatible = "hl7603" },
	{ .compatible = "hl7606" },
	{},
};

MODULE_DEVICE_TABLE(of, hl7603_of_match);

static struct i2c_driver hl7603_driver = {
	.driver = {
		.name = "hl7603_boost_bypass",
		.of_match_table = hl7603_of_match,
	},
	.probe = hl7603_probe,
	.remove = hl7603_remove,
};
module_i2c_driver(hl7603_driver);

MODULE_AUTHOR("lvxiaofeng <lvxiaofeng@xiaomi.com>");
MODULE_DESCRIPTION("hl7603 boot_bypass driver");
MODULE_LICENSE("GPL v2");
