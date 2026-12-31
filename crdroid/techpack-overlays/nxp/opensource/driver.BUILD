# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_nxp-nci',
    out = 'nxp-nci.ko',
    srcs = ['nfc/common.c', 'nfc/common_nxp.c', 'nfc/common_qcom.c', 'nfc/ese_cold_reset.c', 'nfc/i2c_drv.c', 'nfc/common.h', 'nfc/common_nxp.h', 'nfc/ese_cold_reset.h', 'nfc/i2c_drv.h'],
    hdrs = ['include/uapi/linux/nfc/nfcinfo.h', 'include/uapi/linux/nfc/sn_uapi.h'],
    includes = ['.', 'linux', 'nfc', 'include/uapi/linux/nfc'],
    copts = ['-DCONFIG_NFC_BOB1', '-DNFC_SECURE_PERIPHERAL_ENABLED'],
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_techpacks//qcom/opensource/securemsm-kernel:smcinvoke_kernel_headers', '@nezha_techpacks//qcom/opensource/securemsm-kernel:canoe_perf_smcinvoke_dlkm'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    visibility = ['//visibility:public', '//:__pkg__'],
)
