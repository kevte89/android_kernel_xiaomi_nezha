# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_rmnet_mem',
    out = 'rmnet_mem.ko',
    includes = ['.', 'include/uapi/linux'],
    hdrs = ['rmnet_mem.h'],
    srcs = ['rmnet_mem_main.c', 'rmnet_mem_nl.c', 'rmnet_mem_nl.h', 'rmnet_mem_pool.c', 'rmnet_mem_priv.h'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', ':rmnet_mem_uapi_headers'],
    copts = ['-Wno-misleading-indentation'],
)

ddk_headers(
    name = 'rmnet_mem_uapi_headers',
    hdrs = ['include/uapi/linux/rmnet_mem_uapi.h'],
    includes = ['.'],
)
