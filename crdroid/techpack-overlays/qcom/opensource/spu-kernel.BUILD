# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_spcom',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['drivers/spcom.c'],
    out = 'spcom.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:drivers/remoteproc/qcom_spss', ':spu_headers'],
    local_defines = ['CONFIG_MSM_SPCOM', 'CONFIG_MSM_SPSS_UTILS'],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_spss_utils',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['drivers/spss_utils.c'],
    out = 'spss_utils.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:drivers/remoteproc/qcom_spss', ':spu_headers'],
    local_defines = ['CONFIG_MSM_SPCOM', 'CONFIG_MSM_SPSS_UTILS'],
    includes = ['.'],
)

ddk_headers(
    name = 'spu_headers',
    hdrs = [':spu_src_headers', ':spu_uapi_headers', ':spu_kernel_configs'],
)

ddk_headers(
    name = 'spu_kernel_configs',
    hdrs = ['config/gki_spuconf.h'],
    includes = ['config'],
)

ddk_headers(
    name = 'spu_src_headers',
    hdrs = ['include/uapi/linux/spcom.h', 'include/uapi/linux/spss_utils.h'],
    includes = ['include', 'include/uapi/linux', '.'],
)

ddk_headers(
    name = 'spu_uapi_headers',
    hdrs = ['include/uapi/linux/spcom.h', 'include/uapi/linux/spss_utils.h'],
    includes = ['include/uapi/linux', 'include/uapi'],
)
