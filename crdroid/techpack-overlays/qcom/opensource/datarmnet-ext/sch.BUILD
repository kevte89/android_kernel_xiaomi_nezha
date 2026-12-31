# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_sch',
    out = 'rmnet_sch.ko',
    srcs = ['rmnet_sch_main.c'],
    deps = ['@nezha_soc//:soc_headers'],
    copts = ['-Wno-misleading-indentation'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    visibility = ['@nezha_soc//:__pkg__', '//:__pkg__'],
    includes = ['.'],
)
