# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_sync_fence',
    srcs = ['src/qcom_sync_file.c'],
    out = 'sync_fence.ko',
    kconfig = 'Kconfig',
    defconfig = 'defconfig',
    deps = ['@nezha_soc//:soc_headers', '@nezha_techpacks//qcom/opensource/mm-drivers:mm_drivers_headers'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    includes = ['.'],
)

ddk_headers(
    name = 'sync_fence_headers',
    hdrs = ['include/qcom_sync_file.h'],
    includes = ['include'],
)

ddk_headers(
    name = 'sync_fence_uapi_headers',
    hdrs = ['include/uapi/sync_fence/qcom_sync_file.h'],
    includes = ['include'],
)
