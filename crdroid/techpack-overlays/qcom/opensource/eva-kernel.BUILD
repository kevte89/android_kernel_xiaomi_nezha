# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_msm-eva',
    srcs = ['msm/eva/cvp.c', 'msm/eva/cvp_core_hfi.c', 'msm/eva/cvp_dump.c', 'msm/eva/cvp_fw_load.c', 'msm/eva/cvp_hfi.c', 'msm/eva/cvp_power.c', 'msm/eva/cvp_presil.c', 'msm/eva/cvp_smem.c', 'msm/eva/hfi_packetization.c', 'msm/eva/hfi_response_handler.c', 'msm/eva/msm_cvp.c', 'msm/eva/msm_cvp_buf.c', 'msm/eva/msm_cvp_clocks.c', 'msm/eva/msm_cvp_common.c', 'msm/eva/msm_cvp_core.c', 'msm/eva/msm_cvp_debug.c', 'msm/eva/msm_cvp_dsp.c', 'msm/eva/msm_cvp_ioctl.c', 'msm/eva/msm_cvp_platform.c', 'msm/eva/msm_cvp_res_parse.c', 'msm/eva/msm_cvp_sw_dbg.c', 'msm/eva/msm_cvp_synx.c', 'msm/eva/target/cvp_hawi_hal.c', 'msm/eva/target/cvp_kaanapali_hal.c', 'msm/eva/target/cvp_pakala_hal.c', 'msm/eva/vm/cvp_vm_main.c', 'msm/eva/vm/cvp_vm_msgq.c', 'msm/eva/vm/cvp_vm_resource.c'],
    out = 'msm-eva.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    copts = ['-Wno-format', '-Wno-array-bounds'],
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/soc/qcom/mdt_loader', '@nezha_soc//:drivers/soc/qcom/llcc-qcom', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/virt/gunyah/gh_rm_drv', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_techpacks//qcom/opensource/synx-kernel:synx_headers', '@nezha_techpacks//qcom/opensource/synx-kernel:canoe_perf_modules', '@nezha_techpacks//qcom/opensource/dsp-kernel:canoe_perf_frpc-adsprpc', '@nezha_techpacks//qcom/opensource/mmrm-driver:canoe_perf_mmrm_driver', ':eva_drivers_headers'],
    local_defines = ['TARGET_SYNX_ENABLE', 'TARGET_DSP_ENABLE', 'TARGET_MMRM_ENABLE', 'CONFIG_EVA_CANOE', 'CONFIG_MSM_MMRM'],
    includes = ['.'],
)

ddk_headers(
    name = 'eva_drivers_configs',
    hdrs = ['config/waipioevaconf.h'],
    includes = ['config'],
)

ddk_headers(
    name = 'eva_drivers_headers',
    hdrs = [':eva_drivers_configs', ':uapi_headers', ':msm_headers'],
)

ddk_headers(
    name = 'msm_headers',
    hdrs = ['msm/eva/cvp_comm_def.h', 'msm/eva/cvp_core_hfi.h', 'msm/eva/cvp_dump.h', 'msm/eva/cvp_hfi.h', 'msm/eva/cvp_hfi_api.h', 'msm/eva/cvp_hfi_io.h', 'msm/eva/cvp_hfi_v1.h', 'msm/eva/cvp_hfi_v2.h', 'msm/eva/cvp_power.h', 'msm/eva/cvp_presil.h', 'msm/eva/cvp_private.h', 'msm/eva/eva_shared_def.h', 'msm/eva/hfi_packetization.h', 'msm/eva/msm_cvp.h', 'msm/eva/msm_cvp_buf.h', 'msm/eva/msm_cvp_clocks.h', 'msm/eva/msm_cvp_common.h', 'msm/eva/msm_cvp_core.h', 'msm/eva/msm_cvp_debug.h', 'msm/eva/msm_cvp_dsp.h', 'msm/eva/msm_cvp_events.h', 'msm/eva/msm_cvp_internal.h', 'msm/eva/msm_cvp_res_parse.h', 'msm/eva/msm_cvp_resources.h', 'msm/eva/msm_cvp_sw_dbg.h', 'msm/eva/msm_cvp_synx.h', 'msm/eva/target/cvp_hawi_hal.h', 'msm/eva/target/cvp_hawi_io.h', 'msm/eva/target/cvp_kaanapali_hal.h', 'msm/eva/target/cvp_kaanapali_io.h', 'msm/eva/target/cvp_lanai_io.h', 'msm/eva/target/cvp_pakala_hal.h', 'msm/eva/target/cvp_pakala_io.h', 'msm/eva/vm/cvp_vm.h', 'msm/eva/vm/cvp_vm_msgq.h', 'msm/eva/vm/cvp_vm_resource.h'],
    includes = ['msm', 'msm/eva'],
)

ddk_headers(
    name = 'uapi_headers',
    hdrs = ['include/uapi/eva/media/msm_eva_private.h'],
    includes = ['include/uapi/eva'],
)
