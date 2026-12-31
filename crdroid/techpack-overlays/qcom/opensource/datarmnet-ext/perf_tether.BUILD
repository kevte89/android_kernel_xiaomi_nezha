# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_perf_tether',
    out = 'rmnet_perf_tether.ko',
    srcs = ['rmnet_perf_tether_main.c'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_techpacks//qcom/opensource/datarmnet:canoe_perf_rmnet_core', '@nezha_techpacks//qcom/opensource/datarmnet:rmnet_core_headers'],
    copts = ['-Wno-misleading-indentation'],
    visibility = ['@nezha_soc//:__pkg__', '//:__pkg__'],
    includes = ['.'],
)
