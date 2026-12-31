# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_config', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_hardwareinfo',
    out = 'hardwareinfo.ko',
    srcs = ['hardwareinfo.c'],
    config = ':hardwareinfo_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@kleaf//common:all_headers', '@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/minidump'],
    includes = ['.'],
)

ddk_config(
    name = 'hardwareinfo_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    kconfigs = ['Kconfig'],
    defconfig = 'hardwareinfo.config',
    deps = ['@nezha_soc//:drivers/soc/qcom/minidump'],
)
