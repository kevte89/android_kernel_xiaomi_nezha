# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module', 'kernel_module_group')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_ipclite_synx',
    srcs = ['msm/synx/ipclite.c'],
    out = 'ipclite.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', ':synx_headers'],
    local_defines = ['TARGET_SYNX_ENABLE', 'CONFIG_QTI_HW_FENCE', 'CONFIG_EXTENSIBLE_GLCOREDATA'],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_ipclite_test_synx',
    srcs = ['msm/synx/test/ipclite_test.c'],
    out = 'ipclite_test.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', ':synx_headers', 'canoe_perf_ipclite_synx'],
    local_defines = ['TARGET_SYNX_ENABLE', 'CONFIG_QTI_HW_FENCE', 'CONFIG_EXTENSIBLE_GLCOREDATA'],
    includes = ['.'],
)

kernel_module_group(
    name = 'canoe_perf_modules',
    srcs = ['canoe_perf_synx-driver_synx', 'canoe_perf_ipclite_synx', 'canoe_perf_ipclite_test_synx'],
)

ddk_module(
    name = 'canoe_perf_synx-driver_synx',
    srcs = ['msm/synx/synx.c', 'msm/synx/synx_compat.c', 'msm/synx/synx_debugfs.c', 'msm/synx/synx_debugfs_util.c', 'msm/synx/synx_global.c', 'msm/synx/synx_ioctl.c', 'msm/synx/synx_test_ioctl.c', 'msm/synx/synx_util.c'],
    out = 'synx-driver.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', ':synx_headers', '@nezha_techpacks//qcom/opensource/mm-drivers/hw_fence:canoe_perf_msm_hw_fence', '@nezha_techpacks//qcom/opensource/mm-drivers/hw_fence:hw_fence_headers', 'canoe_perf_ipclite_synx'],
    local_defines = ['TARGET_SYNX_ENABLE', 'CONFIG_QTI_HW_FENCE', 'CONFIG_EXTENSIBLE_GLCOREDATA'],
    includes = ['.'],
)

ddk_headers(
    name = 'synx_headers',
    hdrs = ['include/uapi/synx/media/synx_header.h', 'msm/synx/ipclite.h', 'msm/synx/ipclite_client.h', 'msm/synx/synx_api.h', 'msm/synx/synx_debugfs.h', 'msm/synx/synx_debugfs_util.h', 'msm/synx/synx_err.h', 'msm/synx/synx_extension_api.h', 'msm/synx/synx_global.h', 'msm/synx/synx_hwfence.h', 'msm/synx/synx_interop.h', 'msm/synx/synx_ioctl.h', 'msm/synx/synx_private.h', 'msm/synx/synx_util.h', 'msm/synx/test/ipclite_test.h'],
    includes = ['include/uapi/synx', 'include/uapi/synx/media', 'msm/synx'],
)
