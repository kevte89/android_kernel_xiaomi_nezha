# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_stm_st54se_gpio',
    out = 'stm_st54se_gpio.ko',
    srcs = ['st54spi_gpio.c'],
    includes = ['.', 'linux'],
    deps = ['@nezha_soc//:soc_headers'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    visibility = ['//visibility:public', '//:__pkg__'],
)
