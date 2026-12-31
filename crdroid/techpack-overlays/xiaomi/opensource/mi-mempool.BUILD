# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_config', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_mi_mempool',
    out = 'mi_mempool.ko',
    srcs = ['mi_mempool.c', 'mi_mempool.h'],
    config = ':mi_mempool_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@kleaf//common:all_headers'],
    includes = ['.'],
)

ddk_config(
    name = 'mi_mempool_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    kconfigs = ['Kconfig'],
    defconfig = 'mi_mempool.config',
)
