// SPDX-License-Identifier: GPL-2.0
/* Nezha battery SMEM interface. Original author: Xiaomi. */
#include <linux/err.h>
#include <linux/module.h>
#include <linux/soc/qcom/smem.h>
#include <linux/types.h>
#include <mca/common/mca_log.h>
#include <mca/common/mca_smem.h>

#define MCA_LOG_TAG "mca_smem"
#define SMEM_ID_VENDOR_BATTERY_INFO 0x51

/* Native Nezha item: 32 opaque bytes followed by a 32-bit boot mode. */
struct mca_smem_battery_info {
	u8 opaque[32];
	u32 zero_speed_start_mode;
};

static_assert(sizeof(struct mca_smem_battery_info) == 36);

static struct mca_smem_battery_info *batt_info;

int mca_qcom_smem_is_zero_speed(void)
{
	return READ_ONCE(batt_info->zero_speed_start_mode);
}
EXPORT_SYMBOL(mca_qcom_smem_is_zero_speed);

int get_smem_battery_info(int *is_zero_speed)
{
	if (!is_zero_speed)
		return -EINVAL;
	*is_zero_speed = mca_qcom_smem_is_zero_speed();
	return 0;
}
EXPORT_SYMBOL(get_smem_battery_info);

static int __init mca_qcom_smem_init(void)
{
	struct mca_smem_battery_info *info;
	size_t size;
	int ret;

	ret = qcom_smem_alloc(QCOM_SMEM_HOST_ANY, SMEM_ID_VENDOR_BATTERY_INFO,
						 sizeof(*info));
	if (ret < 0 && ret != -EEXIST) {
		mca_log_err("cannot allocate battery SMEM item: %d\n", ret);
		return -EPROBE_DEFER;
	}
	info = qcom_smem_get(QCOM_SMEM_HOST_ANY, SMEM_ID_VENDOR_BATTERY_INFO, &size);
	if (IS_ERR_OR_NULL(info)) {
		mca_log_err("cannot acquire battery SMEM item\n");
		return -EPROBE_DEFER;
	}
	if (size < sizeof(*info)) {
		mca_log_err("battery SMEM item is too short: %zu\n", size);
		return -EINVAL;
	}
	batt_info = info;
	mca_log_info("zero_speed_start_mode: %u\n", info->zero_speed_start_mode);
	return 0;
}
module_init(mca_qcom_smem_init);

MODULE_DESCRIPTION("mca get smem info");
MODULE_AUTHOR("liuliang10@xiaomi.com");
MODULE_LICENSE("GPL v2");
