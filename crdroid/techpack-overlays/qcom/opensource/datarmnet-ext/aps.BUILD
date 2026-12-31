# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_aps',
    out = 'rmnet_aps.ko',
    srcs = ['rmnet_aps_genl.c', 'rmnet_aps_main.c', 'rmnet_aps.h', 'rmnet_aps_genl.h'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', ':include_headers', '@nezha_techpacks//qcom/opensource/datarmnet:canoe_perf_rmnet_core', '@nezha_techpacks//qcom/opensource/datarmnet:rmnet_core_headers'],
    copts = ['-Wno-misleading-indentation'],
    includes = ['include', '.'],
    visibility = ['@nezha_soc//:__pkg__', '//:__pkg__'],
)

ddk_headers(
    name = 'include_headers',
    hdrs = [':rmnet_aps_include_headers', ':rmnet_aps_uapi_include_headers'],
)

ddk_headers(
    name = 'rmnet_aps_include_headers',
    hdrs = [],
    includes = ['include', 'include/linux'],
)

ddk_headers(
    name = 'rmnet_aps_uapi_include_headers',
    hdrs = ['include/uapi/linux/rmnet_aps.h'],
    includes = ['include/uapi'],
)
