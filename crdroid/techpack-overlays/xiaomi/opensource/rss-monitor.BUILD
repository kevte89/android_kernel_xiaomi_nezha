# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_config', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_rss_monitor',
    out = 'rss_monitor.ko',
    srcs = ['rss_monitor.c'],
    config = ':rss_monitor_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@kleaf//common:all_headers'],
    includes = ['.'],
)

ddk_config(
    name = 'rss_monitor_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    kconfigs = ['Kconfig'],
    defconfig = 'rss_monitor.config',
)
