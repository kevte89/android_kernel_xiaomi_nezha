# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:hermetic_tools.bzl', 'hermetic_genrule')
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_config', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_mi_wq_dynamic_priority',
    out = 'mi_wq_dynamic_priority.ko',
    srcs = ['mi_wq_dynamic_priority.c', 'mi_wq_dynamic_priority.h', ':workqueue_layout'],
    config = ':mi_wq_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@kleaf//common:all_headers'],
    includes = ['.'],
)

ddk_config(
    name = 'mi_wq_config',
    kernel_build = '@kleaf//common:kernel_aarch64',
    kconfigs = ['Kconfig'],
    defconfig = 'mi_wq.config',
)

hermetic_genrule(
    name = 'workqueue_layout',
    srcs = ['@kleaf//common:kernel/workqueue.c', '@kleaf//common:include/linux/workqueue.h'],
    tools = ['generate_layout.py'],
    outs = ['workqueue-layout.h'],
    cmd = 'python3 $(location generate_layout.py) $(location @kleaf//common:kernel/workqueue.c) $(location @kleaf//common:include/linux/workqueue.h) > $@',
)
