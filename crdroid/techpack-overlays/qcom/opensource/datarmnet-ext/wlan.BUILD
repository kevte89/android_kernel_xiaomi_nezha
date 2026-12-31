# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_wlan',
    out = 'rmnet_wlan.ko',
    srcs = ['rmnet_wlan.h', 'rmnet_wlan_connection.c', 'rmnet_wlan_connection.h', 'rmnet_wlan_fragment.c', 'rmnet_wlan_fragment.h', 'rmnet_wlan_genl.c', 'rmnet_wlan_main.c', 'rmnet_wlan_stats.c', 'rmnet_wlan_stats.h'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', ':include_headers', '@nezha_techpacks//qcom/opensource/datarmnet:canoe_perf_rmnet_core', '@nezha_techpacks//qcom/opensource/datarmnet:rmnet_core_headers'],
    copts = ['-Wno-misleading-indentation'],
    visibility = ['@nezha_soc//:__pkg__', '//:__pkg__'],
    includes = ['.'],
)

ddk_headers(
    name = 'include_headers',
    hdrs = [':rmnet_wlan_include_headers', ':rmnet_wlan_uapi_include_headers'],
)

ddk_headers(
    name = 'rmnet_wlan_include_headers',
    hdrs = [],
    includes = ['include', 'include/linux'],
)

ddk_headers(
    name = 'rmnet_wlan_uapi_include_headers',
    hdrs = ['include/uapi/linux/rmnet_wlan.h'],
    includes = ['include/uapi'],
)
