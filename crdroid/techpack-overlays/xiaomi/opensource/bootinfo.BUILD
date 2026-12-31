# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_config', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_config(
    name = 'bootinfo_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    kconfigs = ['Kconfig'],
    defconfig = 'bootinfo.config',
)

ddk_module(
    name = 'canoe_perf_bootinfo',
    out = 'bootinfo.ko',
    srcs = ['bootinfo.c', 'bootinfo.h'],
    config = ':bootinfo_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@kleaf//common:all_headers'],
    includes = ['.'],
)
