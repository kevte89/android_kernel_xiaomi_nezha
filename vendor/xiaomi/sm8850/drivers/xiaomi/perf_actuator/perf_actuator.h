/* SPDX-License-Identifier: GPL-2.0 */
#ifndef NEZHA_PERF_ACTUATOR_H
#define NEZHA_PERF_ACTUATOR_H

#include <linux/types.h>

typedef int (*PERF_ACTUATOR_FUNC)(void __user *);
typedef int (*XR_FBT_FUNC)(void __user *);

int register_perf_actuator(unsigned int cmd, PERF_ACTUATOR_FUNC func);
int unregister_perf_actuator(unsigned int cmd);
int register_xr_fbt(unsigned int cmd, XR_FBT_FUNC func);
int unregister_xr_fbt(unsigned int cmd);

#endif
