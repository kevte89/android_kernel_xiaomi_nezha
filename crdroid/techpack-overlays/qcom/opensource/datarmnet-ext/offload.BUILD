# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_offload',
    out = 'rmnet_offload.ko',
    srcs = ['rmnet_offload_engine.c', 'rmnet_offload_engine.h', 'rmnet_offload_knob.c', 'rmnet_offload_knob.h', 'rmnet_offload_main.c', 'rmnet_offload_main.h', 'rmnet_offload_state.c', 'rmnet_offload_state.h', 'rmnet_offload_stats.c', 'rmnet_offload_stats.h', 'rmnet_offload_tcp.c', 'rmnet_offload_tcp.h', 'rmnet_offload_udp.c', 'rmnet_offload_udp.h'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_techpacks//qcom/opensource/datarmnet:canoe_perf_rmnet_core', '@nezha_techpacks//qcom/opensource/datarmnet:rmnet_core_headers'],
    copts = ['-Wno-misleading-indentation'],
    visibility = ['@nezha_soc//:__pkg__', '//:__pkg__'],
    includes = ['.'],
)
