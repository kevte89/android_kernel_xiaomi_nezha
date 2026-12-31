# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_config', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_dynamic_readahead',
    out = 'dynamic_readahead.ko',
    srcs = ['dynamic_readahead.c'],
    config = ':dynamic_readahead_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@kleaf//common:all_headers'],
    includes = ['.'],
)

ddk_config(
    name = 'dynamic_readahead_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    kconfigs = ['Kconfig'],
    defconfig = 'dynamic_readahead.config',
)
