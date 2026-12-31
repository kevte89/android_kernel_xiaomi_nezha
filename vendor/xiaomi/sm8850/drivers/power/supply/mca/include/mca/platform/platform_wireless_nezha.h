/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MCA_PLATFORM_WIRELESS_NEZHA_H_
#define _MCA_PLATFORM_WIRELESS_NEZHA_H_

#include <linux/types.h>

/* Public status calls of the OS4.0.5.0 Nezha provider. */
enum mca_nezha_wireless_role {
	MCA_NEZHA_WIRELESS_MASTER = 0,
};

int platform_class_wireless_get_saved_fw_version(unsigned int role, char *buf);
int platform_class_wireless_get_hall_n_gpio_status(unsigned int role, bool *status);
int platform_class_wireless_get_hall_s_gpio_status(unsigned int role, bool *status);
int platform_class_wireless_get_phone_case_category(unsigned int role, int *category);
int platform_class_wireless_set_phone_case_category(unsigned int role, int category);
int platform_class_wireless_get_tx_adapter(unsigned int role, int *adapter);
int platform_class_wireless_get_vout(unsigned int role, int *vout);
int platform_class_wireless_get_vrect(unsigned int role, int *vrect);
int platform_class_wireless_get_iout(unsigned int role, int *iout);
int platform_class_wireless_get_ss_voltage(unsigned int role, int *voltage);

#endif
