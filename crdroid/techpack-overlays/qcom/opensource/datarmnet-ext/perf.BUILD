# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_perf',
    out = 'rmnet_perf.ko',
    srcs = ['rmnet_perf_main.c', 'rmnet_perf.h', 'rmnet_perf_tcp.c', 'rmnet_perf_tcp.h', 'rmnet_perf_udp.c', 'rmnet_perf_udp.h'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', ':include_headers', '@nezha_techpacks//qcom/opensource/datarmnet:canoe_perf_rmnet_core', '@nezha_techpacks//qcom/opensource/datarmnet:rmnet_core_headers'],
    copts = ['-Wno-misleading-indentation'],
    visibility = ['@nezha_soc//:__pkg__', '//:__pkg__'],
    includes = ['.'],
)

ddk_headers(
    name = 'include_headers',
    hdrs = [':rmnet_perf_include_headers', ':rmnet_perf_uapi_include_headers'],
)

ddk_headers(
    name = 'rmnet_perf_include_headers',
    hdrs = [],
    includes = ['include', 'include/linux'],
)

ddk_headers(
    name = 'rmnet_perf_uapi_include_headers',
    hdrs = ['include/uapi/linux/rmnet_perf_stats.h'],
    includes = ['include/uapi'],
)
