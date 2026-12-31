# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_smem_mailbox',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/smem'],
    srcs = ['smem-mailbox.c'],
    hdrs = ['include/smem-mailbox.h'],
    includes = ['include', '.'],
    out = 'smem-mailbox.ko',
    visibility = ['//visibility:public', '//:__pkg__'],
)
