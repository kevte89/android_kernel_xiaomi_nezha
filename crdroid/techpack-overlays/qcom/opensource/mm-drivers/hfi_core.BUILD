# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_msm_hfi_core',
    srcs = ['src/hfi_transport/hfi_queue.c', 'src/hfi_transport/hfi_ipc.c', 'src/hfi_transport/hfi_smmu.c', 'src/hfi_transport/hfi_swi.c', 'src/hfi_transport/hfi_queue_controller.c', 'src/hfi_transport/hfi_if_abstraction.c', 'src/hfi_base/hfi_core.c', 'src/hfi_base/hfi_core_irq.c', 'src/hfi_base/hfi_core_firmware.c', 'src/hfi_base/hfi_core_ssr.c', 'src/hfi_dbg_packet.c', 'src/hfi_core_debug.c', 'src/hfi_core_probe.c'],
    out = 'msm_hfi_core.ko',
    defconfig = 'defconfig',
    kconfig = 'Kconfig',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/soc/qcom/mdt_loader', '@nezha_soc//:drivers/soc/qcom/smem', '@nezha_techpacks//qcom/opensource/mm-drivers:mm_drivers_headers'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    includes = ['.'],
)

ddk_headers(
    name = 'hfi_core_headers',
    hdrs = ['inc/hfi_core.h', 'inc/hfi_core_debug.h', 'inc/hfi_core_firmware.h', 'inc/hfi_core_irq.h', 'inc/hfi_core_probe.h', 'inc/hfi_core_ssr.h', 'inc/hfi_dbg_packet.h', 'inc/hfi_if_abstraction.h', 'inc/hfi_interface.h', 'inc/hfi_ipc.h', 'inc/hfi_queue.h', 'inc/hfi_queue_controller.h', 'inc/hfi_smmu.h', 'inc/hfi_swi.h'],
    includes = ['inc'],
)
