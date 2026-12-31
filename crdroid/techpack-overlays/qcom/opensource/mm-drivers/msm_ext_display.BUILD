# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_msm_ext_display',
    srcs = ['src/msm_ext_display.c'],
    out = 'msm_ext_display.ko',
    defconfig = 'defconfig',
    kconfig = 'Kconfig',
    deps = ['@nezha_soc//:soc_headers', '@nezha_techpacks//qcom/opensource/mm-drivers:mm_drivers_headers'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    includes = ['.'],
)

ddk_headers(
    name = 'msm_ext_display_headers',
    hdrs = ['include/msm_ext_display.h'],
    includes = ['include'],
)
