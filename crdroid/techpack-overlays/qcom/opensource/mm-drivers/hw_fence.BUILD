# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_msm_hw_fence',
    srcs = ['src/hw_fence_drv_debug.c', 'src/hw_fence_drv_ipc.c', 'src/hw_fence_drv_priv.c', 'src/hw_fence_drv_utils.c', 'src/msm_hw_fence.c'],
    out = 'msm_hw_fence.ko',
    defconfig = 'canoe_defconfig',
    kconfig = 'Kconfig',
    conditional_srcs = {'CONFIG_DEBUG_FS': {True: ['src/hw_fence_ioctl.c']}, 'CONFIG_QTI_HW_FENCE_USE_SYNX': {True: ['src/msm_hw_fence_synx_translation.c', 'src/hw_fence_drv_interop.c']}, 'CONFIG_MSM_HAB': {True: ['src/hw_fence_drv_virtio.c']}},
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:drivers/remoteproc/qcom_q6v5_pas', '@nezha_soc//:drivers/virt/gunyah/gh_dbl', '@nezha_soc//:drivers/virt/gunyah/gh_rm_drv', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_techpacks//qcom/opensource/synx-kernel:synx_headers', '@nezha_techpacks//qcom/opensource/mm-drivers:mm_drivers_headers'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    includes = ['.'],
)

ddk_headers(
    name = 'hw_fence_headers',
    hdrs = ['include/hw_fence_drv_debug.h', 'include/hw_fence_drv_fence.h', 'include/hw_fence_drv_interop.h', 'include/hw_fence_drv_ipc.h', 'include/hw_fence_drv_priv.h', 'include/hw_fence_drv_utils.h', 'include/hw_fence_drv_virtio.h', 'include/hw_fence_trace.h', 'include/msm_hw_fence.h'],
    includes = ['include'],
)
