# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_rmnet_core',
    out = 'rmnet_core.ko',
    srcs = ['core/rmnet_config.c', 'core/rmnet_descriptor.c', 'core/rmnet_genl.c', 'core/rmnet_handlers.c', 'core/rmnet_map_command.c', 'core/rmnet_map_data.c', 'core/rmnet_module.c', 'core/rmnet_vnd.c', 'core/dfc_qmap.c', 'core/dfc_qmi.c', 'core/qmi_rmnet.c', 'core/wda_qmi.c', 'core/rmnet_qmap.c', 'core/rmnet_ll.c', 'core/rmnet_ll_ipa.c', 'core/rmnet_ll_qmap.c'],
    local_defines = ['RMNET_TRACE_INCLUDE_PATH=core'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/qmi_helpers', ':rmnet_core_headers', '@nezha_techpacks//qcom/opensource/datarmnet-ext/mem:canoe_perf_rmnet_mem', '@nezha_techpacks//qcom/opensource/datarmnet-ext/mem:rmnet_mem_uapi_headers', ':canoe_perf_rmnet_ctl', '@nezha_techpacks//qcom/opensource/dataipa:canoe_perf_ipam', '@nezha_techpacks//qcom/opensource/dataipa:include_headers'],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_rmnet_ctl',
    out = 'rmnet_ctl.ko',
    srcs = ['core/rmnet_ctl_ipa.c', 'core/rmnet_ctl.h', 'core/rmnet_ctl_client.h'],
    kconfig = 'core/Kconfig',
    conditional_srcs = {'CONFIG_ARCH_SUN': {True: ['core/rmnet_ctl_client.c']}, 'CONFIG_ARCH_CANOE': {True: ['core/rmnet_ctl_client.c']}, 'CONFIG_ARCH_VIENNA': {True: ['core/rmnet_ctl_client.c']}, 'CONFIG_ARCH_MONACO': {True: ['core/rmnet_ctl_client.c']}, 'CONFIG_ARCH_YUPIK': {True: ['core/rmnet_ctl_client.c']}, 'CONFIG_ARCH_BENGAL': {True: ['core/rmnet_ctl_client.c']}, 'CONFIG_ARCH_CHORA': {True: ['core/rmnet_ctl_client.c']}, 'CONFIG_ARCH_MALABAR': {True: ['core/rmnet_ctl_client.c']}, 'CONFIG_ARCH_WAIPIO': {True: ['core/rmnet_ctl_client.c']}},
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/qmi_helpers', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_techpacks//qcom/opensource/dataipa:canoe_perf_ipam', '@nezha_techpacks//qcom/opensource/dataipa:include_headers'],
    includes = ['.'],
)

ddk_headers(
    name = 'rmnet_core_headers',
    hdrs = ['core/dfc.h', 'core/dfc_defs.h', 'core/qmi_rmnet.h', 'core/qmi_rmnet_i.h', 'core/rmnet_config.h', 'core/rmnet_ctl.h', 'core/rmnet_ctl_client.h', 'core/rmnet_descriptor.h', 'core/rmnet_genl.h', 'core/rmnet_handlers.h', 'core/rmnet_hook.h', 'core/rmnet_ll.h', 'core/rmnet_ll_core.h', 'core/rmnet_map.h', 'core/rmnet_module.h', 'core/rmnet_private.h', 'core/rmnet_qmap.h', 'core/rmnet_qmi.h', 'core/rmnet_trace.h', 'core/rmnet_vnd.h', 'core/wda.h'],
    includes = ['core'],
)
