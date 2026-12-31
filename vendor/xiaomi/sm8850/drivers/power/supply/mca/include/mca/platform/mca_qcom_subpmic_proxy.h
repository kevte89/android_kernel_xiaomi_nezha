/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MCA_QCOM_SUBPMIC_PROXY_H_
#define _MCA_QCOM_SUBPMIC_PROXY_H_

#include <linux/types.h>

int mca_subpmic_proxy_get_otg_wls_mutex(void *data, bool *enabled);

#endif
