# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_shs',
    out = 'rmnet_shs.ko',
    srcs = ['rmnet_shs.h', 'rmnet_shs_common.c', 'rmnet_shs_common.h', 'rmnet_shs_config.c', 'rmnet_shs_config.h', 'rmnet_shs_freq.c', 'rmnet_shs_freq.h', 'rmnet_shs_ll.c', 'rmnet_shs_ll.h', 'rmnet_shs_main.c', 'rmnet_shs_modules.c', 'rmnet_shs_modules.h', 'rmnet_shs_wq.c', 'rmnet_shs_wq.h', 'rmnet_shs_wq_genl.c', 'rmnet_shs_wq_genl.h', 'rmnet_shs_wq_mem.c', 'rmnet_shs_wq_mem.h'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:techpack_ref/kernel/sched/walt/sched-walt', ':include_headers', '@nezha_techpacks//qcom/opensource/datarmnet:canoe_perf_rmnet_core', '@nezha_techpacks//qcom/opensource/datarmnet:rmnet_core_headers'],
    copts = ['-Wno-misleading-indentation'],
    visibility = ['@nezha_soc//:__pkg__', '//:__pkg__'],
    includes = ['.'],
)

ddk_headers(
    name = 'include_headers',
    hdrs = [':rmnet_shs_include_headers', ':rmnet_shs_uapi_include_headers'],
)

ddk_headers(
    name = 'rmnet_shs_include_headers',
    hdrs = [],
    includes = ['include', 'include/linux'],
)

ddk_headers(
    name = 'rmnet_shs_uapi_include_headers',
    hdrs = ['include/uapi/linux/rmnet_shs.h'],
    includes = ['include/uapi'],
)
