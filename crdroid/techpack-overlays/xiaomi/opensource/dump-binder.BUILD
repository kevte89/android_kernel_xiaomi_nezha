# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_config', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_dump_binder',
    out = 'dump_binder.ko',
    srcs = ['dump_binder.c'],
    config = ':dump_binder_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@kleaf//common:all_headers', '@nezha_soc//:soc_headers'],
    includes = ['.'],
)

ddk_config(
    name = 'dump_binder_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    kconfigs = ['Kconfig'],
    defconfig = 'dump_binder.config',
)
