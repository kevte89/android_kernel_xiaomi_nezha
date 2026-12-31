# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module', 'kernel_module_group')

package(default_visibility = ["//visibility:public"])

kernel_module_group(
    name = 'canoe_perf_mmrm_driver',
    srcs = ['canoe_perf_msm-mmrm'],
)

ddk_module(
    name = 'canoe_perf_msm-mmrm',
    srcs = ['driver/src/mmrm_clk_rsrc_mgr.c', 'driver/src/mmrm_clk_rsrc_mgr_sw.c', 'driver/src/mmrm_debug.c', 'driver/src/mmrm_internal.c', 'driver/src/mmrm_res_parse.c', 'driver/src/msm_mmrm.c'],
    out = 'msm-mmrm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/clk/qcom/clk-qcom', ':mmrm_driver_headers'],
    local_defines = ['CONFIG_MSM_MMRM'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    includes = ['.'],
)

ddk_headers(
    name = 'driver_headers',
    hdrs = ['driver/src/mmrm_clk_rsrc_mgr.h', 'driver/src/mmrm_debug.h', 'driver/src/mmrm_fixedpoint.h', 'driver/src/mmrm_internal.h', 'driver/src/mmrm_resources.h'],
    includes = ['driver/src'],
)

ddk_headers(
    name = 'mmrm_driver_headers',
    hdrs = [':mmrm_drivers_configs', 'driver_headers'],
)

ddk_headers(
    name = 'mmrm_drivers_configs',
    hdrs = ['config/waipiommrmconf.h'],
    includes = ['config'],
)
