# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_frpc-adsprpc',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/soc/qcom/pdr_interface', '@nezha_soc//:drivers/rpmsg/qcom_glink'],
    srcs = ['dsp/fastrpc.c', 'dsp/fastrpc_rpmsg.c', 'dsp/fastrpc_shared.h', 'dsp/fastrpc_trace.h', 'dsp/fastrpc_sysfs.c'],
    local_defines = ['DSP_TRACE_INCLUDE_PATH=dsp'],
    out = 'frpc-adsprpc.ko',
    hdrs = ['include/uapi/misc/fastrpc.h', 'include/linux/fastrpc.h'],
    includes = ['include/linux', 'include/uapi', '.'],
)
