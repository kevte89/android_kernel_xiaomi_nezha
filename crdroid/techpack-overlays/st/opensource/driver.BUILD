# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_stm_nfc_i2c',
    out = 'stm_nfc_i2c.ko',
    srcs = ['nfc/st21nfc.c', 'nfc/st21nfc.h'],
    hdrs = ['include/uapi/linux/nfc/st_uapi.h'],
    includes = ['.', 'linux', 'nfc', 'include/uapi/linux/nfc'],
    copts = ['-DCONFIG_NFC_BOB1', '-DNFC_SECURE_PERIPHERAL_ENABLED'],
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', '@nezha_techpacks//qcom/opensource/securemsm-kernel:smcinvoke_kernel_headers', '@nezha_techpacks//qcom/opensource/securemsm-kernel:canoe_perf_smcinvoke_dlkm'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    visibility = ['//visibility:public', '//:__pkg__'],
)
