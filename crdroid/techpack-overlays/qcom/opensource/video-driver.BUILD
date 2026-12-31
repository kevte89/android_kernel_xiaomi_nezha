# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_headers(
    name = 'alor_headers',
    hdrs = ['driver/platform/alor/inc/msm_vidc_alor.h'],
    includes = ['driver/platform/alor/inc'],
)

ddk_headers(
    name = 'ar50lt_headers',
    hdrs = ['driver/variant/ar50lt/inc/hfi_buffer_ar50lt.h', 'driver/variant/ar50lt/inc/msm_vidc_ar50lt.h', 'driver/variant/ar50lt/inc/msm_vidc_buffer_ar50lt.h', 'driver/variant/ar50lt/inc/msm_vidc_power_ar50lt.h'],
    includes = ['driver/variant/ar50lt/inc'],
)

ddk_headers(
    name = 'bourtzi_headers',
    hdrs = ['driver/platform/bourtzi/inc/msm_vidc_bourtzi.h'],
    includes = ['driver/platform/bourtzi/inc'],
)

ddk_headers(
    name = 'canoe_headers',
    hdrs = ['driver/platform/canoe/inc/msm_vidc_canoe.h'],
    includes = ['driver/platform/canoe/inc'],
)

ddk_module(
    name = 'canoe_perf_msm_video',
    srcs = ['driver/platform/alor/src/msm_vidc_alor.c', 'driver/platform/bourtzi/src/msm_vidc_bourtzi.c', 'driver/platform/canoe/src/msm_vidc_canoe.c', 'driver/platform/chora/src/msm_vidc_chora.c', 'driver/platform/common/src/msm_vidc_platform.c', 'driver/platform/common/src/msm_vidc_platform_ext.c', 'driver/platform/ravelin/src/msm_vidc_ravelin.c', 'driver/variant/ar50lt/src/msm_vidc_ar50lt.c', 'driver/variant/ar50lt/src/msm_vidc_buffer_ar50lt.c', 'driver/variant/ar50lt/src/msm_vidc_power_ar50lt.c', 'driver/variant/common/src/msm_vidc_variant.c', 'driver/variant/iris2/src/msm_vidc_buffer_iris2.c', 'driver/variant/iris2/src/msm_vidc_iris2.c', 'driver/variant/iris2/src/msm_vidc_power_iris2.c', 'driver/variant/iris4/src/msm_vidc_buffer_iris4.c', 'driver/variant/iris4/src/msm_vidc_bus_iris4.c', 'driver/variant/iris4/src/msm_vidc_clock_iris4.c', 'driver/variant/iris4/src/msm_vidc_iris4.c', 'driver/variant/iris4/src/msm_vidc_power_iris4.c', 'driver/vidc/src/firmware.c', 'driver/vidc/src/hfi_packet.c', 'driver/vidc/src/msm_vdec.c', 'driver/vidc/src/msm_venc.c', 'driver/vidc/src/msm_vidc.c', 'driver/vidc/src/msm_vidc_buffer.c', 'driver/vidc/src/msm_vidc_control.c', 'driver/vidc/src/msm_vidc_debug.c', 'driver/vidc/src/msm_vidc_driver.c', 'driver/vidc/src/msm_vidc_fence.c', 'driver/vidc/src/msm_vidc_md.c', 'driver/vidc/src/msm_vidc_memory.c', 'driver/vidc/src/msm_vidc_memory_ext.c', 'driver/vidc/src/msm_vidc_power.c', 'driver/vidc/src/msm_vidc_probe.c', 'driver/vidc/src/msm_vidc_state.c', 'driver/vidc/src/msm_vidc_v4l2.c', 'driver/vidc/src/msm_vidc_vb2.c', 'driver/vidc/src/resources.c', 'driver/vidc/src/resources_ext.c', 'driver/vidc/src/venus_hfi.c', 'driver/vidc/src/venus_hfi_queue.c', 'driver/vidc/src/venus_hfi_response.c'],
    out = 'msm_video.ko',
    deps = [':video_driver_headers', ':canoe_headers', ':chora_headers', '@nezha_soc//:soc_headers', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/firmware/qcom/si_core/si_core_module', '@nezha_soc//:drivers/clk/qcom/clk-qcom', '@nezha_soc//:drivers/soc/qcom/mdt_loader', '@nezha_soc//:drivers/soc/qcom/llcc-qcom', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/soc/qcom/qcom_va_minidump', '@nezha_soc//:drivers/soc/qcom/minidump', '@nezha_soc//:drivers/soc/qcom/socinfo', '@nezha_soc//:drivers/iommu/msm_dma_iommu_mapping', '@nezha_techpacks//qcom/opensource/mmrm-driver:canoe_perf_mmrm_driver'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    local_defines = ['CONFIG_MSM_MMRM', 'CONFIG_MSM_VIDC_LLCC', 'CONFIG_MSM_VIDC_ANDROID', 'CONFIG_MSM_VIDC_MINIDUMP', 'CONFIG_MSM_VIDC_RAVELIN', 'CONFIG_MSM_VIDC_BOURTZI', 'CONFIG_MSM_VIDC_CANOE', 'CONFIG_MSM_VIDC_CHORA'],
    includes = ['.'],
)

ddk_headers(
    name = 'chora_headers',
    hdrs = ['driver/platform/chora/inc/msm_vidc_chora.h'],
    includes = ['driver/platform/chora/inc'],
)

ddk_headers(
    name = 'hamoa_headers',
    hdrs = ['driver/platform/hamoa/inc/msm_vidc_hamoa.h'],
    includes = ['driver/platform/hamoa/inc'],
)

ddk_headers(
    name = 'hamoa_la_headers',
    hdrs = ['driver/platform/hamoa/inc/msm_vidc_hamoa.h'],
    includes = ['driver/platform/hamoa/inc'],
)

ddk_headers(
    name = 'iris2_headers',
    hdrs = ['driver/variant/iris2/inc/hfi_buffer_iris2.h', 'driver/variant/iris2/inc/msm_vidc_buffer_iris2.h', 'driver/variant/iris2/inc/msm_vidc_iris2.h', 'driver/variant/iris2/inc/msm_vidc_power_iris2.h'],
    includes = ['driver/variant/iris2/inc'],
)

ddk_headers(
    name = 'iris33_headers',
    hdrs = ['driver/variant/iris33/inc/hfi_buffer_iris33.h', 'driver/variant/iris33/inc/msm_vidc_buffer_iris33.h', 'driver/variant/iris33/inc/msm_vidc_iris33.h', 'driver/variant/iris33/inc/msm_vidc_power_iris33.h'],
    includes = ['driver/variant/iris33/inc'],
)

ddk_headers(
    name = 'iris35_headers',
    hdrs = ['driver/variant/iris35/inc/hfi_buffer_iris35.h', 'driver/variant/iris35/inc/msm_vidc_buffer_iris35.h', 'driver/variant/iris35/inc/msm_vidc_iris35.h', 'driver/variant/iris35/inc/msm_vidc_power_iris35.h'],
    includes = ['driver/variant/iris35/inc'],
)

ddk_headers(
    name = 'iris3_headers',
    hdrs = ['driver/variant/iris3/inc/hfi_buffer_iris3.h', 'driver/variant/iris3/inc/msm_vidc_buffer_iris3.h', 'driver/variant/iris3/inc/msm_vidc_iris3.h', 'driver/variant/iris3/inc/msm_vidc_power_iris3.h'],
    includes = ['driver/variant/iris3/inc'],
)

ddk_headers(
    name = 'iris4_headers',
    hdrs = ['driver/variant/iris4/inc/hfi_buffer_iris4.h', 'driver/variant/iris4/inc/msm_vidc_buffer_iris4.h', 'driver/variant/iris4/inc/msm_vidc_iris4.h', 'driver/variant/iris4/inc/msm_vidc_power_iris4.h'],
    includes = ['driver/variant/iris4/inc'],
)

ddk_headers(
    name = 'mahua_headers',
    hdrs = ['driver/platform/mahua/inc/msm_vidc_mahua.h'],
    includes = ['driver/platform/mahua/inc'],
)

ddk_headers(
    name = 'malabar_headers',
    hdrs = ['driver/platform/malabar/inc/msm_vidc_malabar.h'],
    includes = ['driver/platform/malabar/inc'],
)

ddk_headers(
    name = 'niobe_headers',
    hdrs = ['driver/platform/niobe/inc/msm_vidc_niobe.h'],
    includes = ['driver/platform/niobe/inc'],
)

ddk_headers(
    name = 'pineapple_headers',
    hdrs = ['driver/platform/pineapple/inc/msm_vidc_pineapple.h'],
    includes = ['driver/platform/pineapple/inc'],
)

ddk_headers(
    name = 'purwa_headers',
    hdrs = ['driver/platform/purwa/inc/msm_vidc_purwa.h'],
    includes = ['driver/platform/purwa/inc'],
)

ddk_headers(
    name = 'ravelin_headers',
    hdrs = ['driver/platform/ravelin/inc/msm_vidc_ravelin.h'],
    includes = ['driver/platform/ravelin/inc'],
)

ddk_headers(
    name = 'seraph_headers',
    hdrs = ['driver/platform/seraph/inc/msm_vidc_seraph.h'],
    includes = ['driver/platform/seraph/inc'],
)

ddk_headers(
    name = 'shikra_headers',
    hdrs = ['driver/platform/shikra/inc/msm_vidc_shikra.h'],
    includes = ['driver/platform/shikra/inc'],
)

ddk_headers(
    name = 'sun_headers',
    hdrs = ['driver/platform/sun/inc/msm_vidc_sun.h'],
    includes = ['driver/platform/sun/inc'],
)

ddk_headers(
    name = 'uapi_headers',
    hdrs = ['include/uapi/vidc/media/v4l2_vidc_extensions.h'],
    includes = ['include/uapi/vidc'],
)

ddk_headers(
    name = 'vidc_headers',
    hdrs = ['driver/platform/common/inc/msm_vidc_platform.h', 'driver/platform/common/inc/msm_vidc_platform_ext.h', 'driver/platform/common/inc/perf_static_model.h', 'driver/variant/common/inc/msm_vidc_variant.h', 'driver/vidc/inc/firmware.h', 'driver/vidc/inc/fixedpoint.h', 'driver/vidc/inc/hfi_command.h', 'driver/vidc/inc/hfi_packet.h', 'driver/vidc/inc/hfi_property.h', 'driver/vidc/inc/msm_media_info.h', 'driver/vidc/inc/msm_vdec.h', 'driver/vidc/inc/msm_venc.h', 'driver/vidc/inc/msm_vidc.h', 'driver/vidc/inc/msm_vidc_buffer.h', 'driver/vidc/inc/msm_vidc_control.h', 'driver/vidc/inc/msm_vidc_core.h', 'driver/vidc/inc/msm_vidc_debug.h', 'driver/vidc/inc/msm_vidc_driver.h', 'driver/vidc/inc/msm_vidc_events.h', 'driver/vidc/inc/msm_vidc_fence.h', 'driver/vidc/inc/msm_vidc_hw_virt.h', 'driver/vidc/inc/msm_vidc_inst.h', 'driver/vidc/inc/msm_vidc_internal.h', 'driver/vidc/inc/msm_vidc_md.h', 'driver/vidc/inc/msm_vidc_memory.h', 'driver/vidc/inc/msm_vidc_memory_ext.h', 'driver/vidc/inc/msm_vidc_power.h', 'driver/vidc/inc/msm_vidc_state.h', 'driver/vidc/inc/msm_vidc_synx.h', 'driver/vidc/inc/msm_vidc_v4l2.h', 'driver/vidc/inc/msm_vidc_vb2.h', 'driver/vidc/inc/resources.h', 'driver/vidc/inc/resources_ext.h', 'driver/vidc/inc/venus_hfi.h', 'driver/vidc/inc/venus_hfi_queue.h', 'driver/vidc/inc/venus_hfi_response.h'],
    includes = ['driver/vidc/inc', 'driver/variant/common/inc', 'driver/platform/common/inc'],
)

ddk_headers(
    name = 'video_driver_headers',
    hdrs = [':uapi_headers', 'hamoa_headers', 'hamoa_la_headers', 'mahua_headers', 'niobe_headers', 'pineapple_headers', 'ravelin_headers', 'bourtzi_headers', 'sun_headers', 'canoe_headers', 'seraph_headers', 'alor_headers', 'chora_headers', 'malabar_headers', 'shikra_headers', 'ar50lt_headers', 'iris2_headers', 'iris3_headers', 'iris33_headers', 'iris35_headers', 'iris4_headers', 'vidc_headers', 'purwa_headers'],
)
