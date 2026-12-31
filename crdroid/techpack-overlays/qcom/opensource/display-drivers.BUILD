# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_msm_drm',
    srcs = ['hdcp/msm_hdcp.c', 'msm/dp/dp_hdcp2p2.c', 'msm/sde_hdcp_1x.c', 'msm/sde_hdcp_2x.c', 'msm/sde/sde_vm_common.c', 'msm/sde/sde_vm_primary.c', 'msm/sde/sde_vm_trusted.c', 'msm/sde/sde_vm_msgq.c', 'msm/dp/dp_altmode.c', 'msm/dp/dp_parser.c', 'msm/dp/dp_power.c', 'msm/dp/dp_catalog.c', 'msm/dp/dp_catalog_v420.c', 'msm/dp/dp_catalog_v200.c', 'msm/dp/dp_catalog_v500.c', 'msm/dp/dp_aux.c', 'msm/dp/dp_panel.c', 'msm/dp/dp_panel_tu.c', 'msm/dp/dp_link.c', 'msm/dp/dp_ctrl.c', 'msm/dp/dp_audio.c', 'msm/dp/dp_debug.c', 'msm/dp/dp_hpd.c', 'msm/dp/dp_aux_bridge.c', 'msm/dp/dp_bridge_hpd.c', 'msm/dp/dp_mst_sim.c', 'msm/dp/dp_mst_sim_helper.c', 'msm/dp/dp_gpio_hpd.c', 'msm/dp/dp_lphw_hpd.c', 'msm/dp/dp_display.c', 'msm/dp/dp_drm.c', 'msm/dp/dp_pll.c', 'msm/dp/dp_pll_5nm.c', 'msm/dp/dp_pll_4nm.c', 'msm/dp/dp_pll_3nm.c', 'msm/dp/edp_pll_5nm.c', 'msm/dp/edp_pll_4nm.c', 'msm/dp/dp_mst_drm.c', 'msm/hfi/hfi_adapter.c', 'msm/hfi/hfi_packer.c', 'msm/hfi/hfi_unpacker.c', 'msm/hfi/hfi_utils.c', 'msm/hfi/hfi_msm_drv.c', 'msm/hfi/hfi_dbg.c', 'msm/sde/hfi/hfi_catalog.c', 'msm/sde/hfi/hfi_connector.c', 'msm/sde/hfi/hfi_crtc.c', 'msm/sde/hfi/hfi_encoder.c', 'msm/sde/hfi/hfi_kms.c', 'msm/sde/hfi/hfi_plane.c', 'msm/sde/hfi/hfi_color_proc.c', 'msm/dsi/hfi/dsi_display_hfi.c', 'msm/dsi/hfi/dsi_hfi.c', 'msm/sde/hfi/hfi_wb.c', 'msm/sde/sde_crtc.c', 'msm/sde/sde_encoder.c', 'msm/sde/sde_encoder_dce.c', 'msm/sde/sde_encoder_phys_vid.c', 'msm/sde/sde_encoder_phys_cmd.c', 'msm/sde/sde_irq.c', 'msm/sde/sde_core_irq.c', 'msm/sde/sde_core_perf.c', 'msm/sde/sde_rm.c', 'msm/sde/sde_kms_utils.c', 'msm/sde/sde_kms.c', 'msm/sde/sde_plane.c', 'msm/sde/sde_connector.c', 'msm/sde/sde_color_processing.c', 'msm/sde/sde_vbif.c', 'msm/sde_dbg.c', 'msm/sde_dbg_evtlog.c', 'msm/sde_io_util.c', 'msm/sde_vm_event.c', 'msm/sde/sde_hw_reg_dma_v1_color_proc.c', 'msm/sde/sde_hw_color_proc_v4.c', 'msm/sde/sde_hw_ad4.c', 'msm/sde/sde_hw_uidle.c', 'msm/sde_edid_parser.c', 'msm/sde/sde_hw_catalog.c', 'msm/sde/sde_hw_cdm.c', 'msm/sde/sde_hw_dspp.c', 'msm/sde/sde_hw_intf.c', 'msm/sde/sde_hw_lm.c', 'msm/sde/sde_hw_ctl.c', 'msm/sde/sde_hw_util.c', 'msm/sde/sde_hw_sspp_v1.c', 'msm/sde/sde_hw_sspp.c', 'msm/sde/sde_hw_wb.c', 'msm/sde/sde_hw_pingpong.c', 'msm/sde/sde_hw_top.c', 'msm/sde/sde_hw_interrupts.c', 'msm/sde/sde_hw_vbif.c', 'msm/sde/sde_formats.c', 'msm/sde_power_handle.c', 'msm/sde/sde_hw_color_processing_v1_7.c', 'msm/sde/sde_reg_dma.c', 'msm/sde/sde_hw_reg_dma_v1.c', 'msm/sde/sde_hw_dsc.c', 'msm/sde/sde_hw_dsc_1_2.c', 'msm/sde/sde_hw_vdc.c', 'msm/sde/sde_hw_ds.c', 'msm/sde/sde_fence.c', 'msm/sde/sde_hw_qdss.c', 'msm/sde_dsc_helper.c', 'msm/sde_vdc_helper.c', 'msm/sde/sde_hw_dnsc_blur.c', 'msm/sde/sde_hw_rc.c', 'msm/sde/sde_color_proc_property_helper.c', 'msm/sde/sde_color_processing_aiqe.c', 'msm/sde/sde_hw_color_proc_aiqe_v1.c', 'msm/sde/sde_aiqe_common.c', 'msm/sde/sde_loopback.c', 'msm/sde/sde_color_proc_feature_state_helper.c', 'msm/sde/sde_wb.c', 'msm/sde/sde_encoder_phys_wb.c', 'msm/sde_rsc.c', 'msm/sde_rsc_hw.c', 'msm/sde_rsc_hw_v3.c', 'msm/sde_cesta.c', 'msm/sde_cesta_hw.c', 'msm/dsi/dsi_phy.c', 'msm/dsi/dsi_pwr.c', 'msm/dsi/dsi_phy_hw_v2_0.c', 'msm/dsi/dsi_phy_hw_v3_0.c', 'msm/dsi/dsi_phy_hw_v4_0.c', 'msm/dsi/dsi_phy_hw_v5_0.c', 'msm/dsi/dsi_phy_hw_v7_2.c', 'msm/dsi/dsi_phy_timing_calc.c', 'msm/dsi/dsi_phy_timing_v2_0.c', 'msm/dsi/dsi_phy_timing_v3_0.c', 'msm/dsi/dsi_phy_timing_v4_0.c', 'msm/dsi/dsi_pll.c', 'msm/dsi/dsi_pll_5nm.c', 'msm/dsi/dsi_pll_4nm.c', 'msm/dsi/dsi_pll_3nm.c', 'msm/dsi/dsi_pll_14nm.c', 'msm/dsi/dsi_ctrl_hw_cmn.c', 'msm/dsi/dsi_ctrl_hw_2_2.c', 'msm/dsi/dsi_ctrl.c', 'msm/dsi/dsi_catalog.c', 'msm/dsi/dsi_drm.c', 'msm/dsi/dsi_display.c', 'msm/dsi/dsi_display_manager.c', 'msm/dsi/dsi_panel.c', 'msm/dsi/dsi_clk_manager.c', 'msm/dsi/dsi_display_test.c', 'msm/dsi/dsi_parser.c', 'msm/msm_cooling_device.c', 'msm/msm_atomic.c', 'msm/msm_fb.c', 'msm/msm_drv.c', 'msm/msm_gem.c', 'msm/msm_gem_prime.c', 'msm/msm_gem_vma.c', 'msm/msm_smmu.c', 'msm/msm_prop.c', 'msm/mi_disp/mi_disp_core.c', 'msm/mi_disp/mi_disp_feature.c', 'msm/mi_disp/mi_disp_sysfs.c', 'msm/mi_disp/mi_disp_file.c', 'msm/mi_disp/mi_disp_procfs.c', 'msm/mi_disp/mi_disp_debugfs.c', 'msm/mi_disp/mi_disp_log.c', 'msm/mi_disp/mi_disp_flatmode.c', 'msm/mi_disp/mi_disp_lhbm.c', 'msm/mi_disp/mi_disp_parser.c', 'msm/mi_disp/mi_dsi_display.c', 'msm/mi_disp/mi_dsi_panel.c', 'msm/mi_disp/mi_sde_encoder.c', 'msm/mi_disp/mi_sde_connector.c', 'msm/mi_disp/mi_disp_print.c', 'rotator/sde_rotator_dev.c', 'rotator/sde_rotator_core.c', 'rotator/sde_rotator_base.c', 'rotator/sde_rotator_formats.c', 'rotator/sde_rotator_util.c', 'rotator/sde_rotator_io_util.c', 'rotator/sde_rotator_smmu.c', 'rotator/sde_rotator_r1_wb.c', 'rotator/sde_rotator_r1_pipe.c', 'rotator/sde_rotator_r1_ctl.c', 'rotator/sde_rotator_r1.c', 'rotator/sde_rotator_r3.c', 'rotator/sde_rotator_sync.c', 'rotator/sde_rotator_debug.c', 'rotator/sde_rotator_r1_debug.c', 'rotator/sde_rotator_r3_debug.c'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    out = 'msm_drm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', '@nezha_soc//:drivers/clk/qcom/clk-qcom', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/virt/gunyah/gh_irq_lend', '@nezha_soc//:drivers/virt/gunyah/gh_rm_drv', '@nezha_soc//:drivers/virt/gunyah/gh_mem_notifier', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_soc//:drivers/spmi/spmi-pmic-arb', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/iommu/msm_dma_iommu_mapping', '@nezha_soc//:drivers/soc/qcom/socinfo', '@nezha_soc//:drivers/soc/qcom/panel_event_notifier', '@nezha_soc//:drivers/soc/qcom/qcom_rpmh', '@nezha_soc//:drivers/misc/miev', '@nezha_soc//:drivers/misc/hwid', '@nezha_soc//:drivers/soc/qcom/smem', '@nezha_soc//:drivers/input/misc/pm8941-pwrkey', '@nezha_soc//:drivers/soc/qcom/qcom_va_minidump', '@nezha_techpacks//qcom/opensource/mm-drivers:mm_drivers_headers', '@nezha_soc//:drivers/gpu/drm/display/drm_display_helper', '@nezha_soc//:drivers/soc/qcom/crm-v2', '@nezha_soc//:drivers/soc/qcom/llcc-qcom', '@nezha_soc//:drivers/soc/qcom/altmode-glink', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:techpack_ref/drivers/usb/dwc3/dwc3-msm', '@nezha_soc//:drivers/soc/qcom/wcd_usbss_i2c', '@nezha_soc//:drivers/soc/qcom/fsa4480_i2c', ':display_drivers_headers', '@nezha_techpacks//qcom/opensource/mm-drivers/hw_fence:canoe_perf_msm_hw_fence', '@nezha_techpacks//qcom/opensource/synx-kernel:canoe_perf_modules', '@nezha_techpacks//qcom/opensource/synx-kernel:synx_headers', '@nezha_techpacks//qcom/opensource/mm-drivers/sync_fence:canoe_perf_sync_fence', '@nezha_techpacks//qcom/opensource/mm-drivers/msm_ext_display:canoe_perf_msm_ext_display', '@nezha_techpacks//qcom/opensource/securemsm-kernel:canoe_perf_hdcp_qseecom_dlkm', '@nezha_techpacks//qcom/opensource/securemsm-kernel:canoe_perf_smmu_proxy_dlkm', '@nezha_techpacks//qcom/opensource/securemsm-kernel:smmu_proxy_headers', '@nezha_techpacks//qcom/opensource/mm-drivers/hfi_core:canoe_perf_msm_hfi_core'],
    local_defines = ['CONFIG_DRM_MSM_SDE', 'CONFIG_SYNC_FILE', 'CONFIG_DRM_MSM_DSI', 'CONFIG_QTI_HFI_CORE', 'CONFIG_MDSS_HFI_ADAPTER', 'CONFIG_MDSS_HFI', 'CONFIG_DRM_MSM_DP', 'CONFIG_DRM_MSM_DP_MST', 'CONFIG_DSI_PARSER', 'CONFIG_DRM_SDE_WB', 'CONFIG_DRM_MSM_REGISTER_LOGGING', 'CONFIG_QCOM_MDSS_PLL', 'CONFIG_HDCP_QSEECOM', 'CONFIG_DRM_SDE_VM', 'CONFIG_QCOM_WCD939X_I2C', 'CONFIG_THERMAL_OF', 'CONFIG_QCOM_SPEC_SYNC', 'CONFIG_MSM_EXT_DISPLAY', 'CONFIG_DRM_SDE_RSC', 'CONFIG_DRM_SDE_CESTA', 'CONFIG_QTI_HW_FENCE', 'CONFIG_SMMU_PROXY', 'CONFIG_DSI_EXTENDED_MODES', 'CONFIG_MSM_SDE_ROTATOR', 'CONFIG_MSM_SDE_ROTATOR_EVTLOG_DEBUG', 'MI_DISPLAY_MODIFY', 'CONFIG_DRM_MSM'],
    includes = ['.'],
)

ddk_headers(
    name = 'display_drivers_headers',
    hdrs = [':linux_includes', ':uapi_headers', ':msm_headers', ':dp_headers', ':dsi_hfi_headers', ':dsi_headers', ':hfi_headers', ':sde_hfi_headers', ':sde_headers', ':rotator_headers', ':hdmi_headers', ':mi_disp'],
)

ddk_headers(
    name = 'dp_headers',
    hdrs = ['msm/dp/dp_altmode.h', 'msm/dp/dp_audio.h', 'msm/dp/dp_aux.h', 'msm/dp/dp_aux_bridge.h', 'msm/dp/dp_bridge_hpd.h', 'msm/dp/dp_catalog.h', 'msm/dp/dp_ctrl.h', 'msm/dp/dp_debug.h', 'msm/dp/dp_display.h', 'msm/dp/dp_drm.h', 'msm/dp/dp_gpio_hpd.h', 'msm/dp/dp_hpd.h', 'msm/dp/dp_link.h', 'msm/dp/dp_lphw_hpd.h', 'msm/dp/dp_mst_drm.h', 'msm/dp/dp_mst_sim.h', 'msm/dp/dp_mst_sim_helper.h', 'msm/dp/dp_panel.h', 'msm/dp/dp_panel_tu.h', 'msm/dp/dp_parser.h', 'msm/dp/dp_pll.h', 'msm/dp/dp_power.h', 'msm/dp/dp_reg.h', 'msm/dp/dp_usbpd.h'],
    includes = ['msm/dp'],
)

ddk_headers(
    name = 'dsi_headers',
    hdrs = ['msm/dsi/dsi_catalog.h', 'msm/dsi/dsi_clk.h', 'msm/dsi/dsi_ctrl.h', 'msm/dsi/dsi_ctrl_hw.h', 'msm/dsi/dsi_ctrl_reg.h', 'msm/dsi/dsi_defs.h', 'msm/dsi/dsi_display.h', 'msm/dsi/dsi_display_manager.h', 'msm/dsi/dsi_display_test.h', 'msm/dsi/dsi_drm.h', 'msm/dsi/dsi_hw.h', 'msm/dsi/dsi_panel.h', 'msm/dsi/dsi_parser.h', 'msm/dsi/dsi_phy.h', 'msm/dsi/dsi_phy_hw.h', 'msm/dsi/dsi_phy_timing_calc.h', 'msm/dsi/dsi_pll.h', 'msm/dsi/dsi_pll_14nm.h', 'msm/dsi/dsi_pll_3nm.h', 'msm/dsi/dsi_pll_4nm.h', 'msm/dsi/dsi_pll_5nm.h', 'msm/dsi/dsi_pwr.h'],
    includes = ['msm/dsi'],
)

ddk_headers(
    name = 'dsi_hfi_headers',
    hdrs = ['msm/dsi/hfi/dsi_display_hfi.h', 'msm/dsi/hfi/dsi_hfi.h'],
    includes = ['msm/dsi/hfi'],
)

ddk_headers(
    name = 'hdmi_headers',
    hdrs = ['msm/hdmi/hdmi_audio.h', 'msm/hdmi/hdmi_debug.h', 'msm/hdmi/hdmi_display.h', 'msm/hdmi/hdmi_drm.h', 'msm/hdmi/hdmi_panel.h', 'msm/hdmi/hdmi_parser.h', 'msm/hdmi/hdmi_phy.h', 'msm/hdmi/hdmi_pll.h', 'msm/hdmi/hdmi_power.h', 'msm/hdmi/hdmi_reg_snps.h', 'msm/hdmi/hdmi_regs.h', 'msm/hdmi/hdmi_util.h'],
    includes = ['msm/hdmi'],
)

ddk_headers(
    name = 'hfi_headers',
    hdrs = ['msm/hfi/hfi_adapter.h', 'msm/hfi/hfi_commands_debug.h', 'msm/hfi/hfi_commands_device.h', 'msm/hfi/hfi_commands_display.h', 'msm/hfi/hfi_commands_display_events.h', 'msm/hfi/hfi_commands_panel.h', 'msm/hfi/hfi_dbg.h', 'msm/hfi/hfi_defs_common.h', 'msm/hfi/hfi_defs_debug.h', 'msm/hfi/hfi_defs_device.h', 'msm/hfi/hfi_defs_display.h', 'msm/hfi/hfi_defs_display_color.h', 'msm/hfi/hfi_defs_layer_color.h', 'msm/hfi/hfi_defs_panel.h', 'msm/hfi/hfi_msm_drv.h', 'msm/hfi/hfi_pack_unpack_common.h', 'msm/hfi/hfi_packer.h', 'msm/hfi/hfi_packet.h', 'msm/hfi/hfi_properties_debug.h', 'msm/hfi/hfi_properties_device.h', 'msm/hfi/hfi_properties_display.h', 'msm/hfi/hfi_properties_panel.h', 'msm/hfi/hfi_props.h', 'msm/hfi/hfi_unpacker.h', 'msm/hfi/hfi_utils.h'],
    includes = ['msm/hfi'],
)

ddk_headers(
    name = 'linux_includes',
    hdrs = ['include/linux/msm_hdcp.h', 'include/linux/sde_io_util.h', 'include/linux/sde_rsc.h', 'include/linux/sde_vm_event.h'],
    includes = ['include'],
)

ddk_headers(
    name = 'mi_disp',
    hdrs = ['msm/mi_disp/mi_disp_config.h', 'msm/mi_disp/mi_disp_core.h', 'msm/mi_disp/mi_disp_debugfs.h', 'msm/mi_disp/mi_disp_feature.h', 'msm/mi_disp/mi_disp_file.h', 'msm/mi_disp/mi_disp_flatmode.h', 'msm/mi_disp/mi_disp_lhbm.h', 'msm/mi_disp/mi_disp_log.h', 'msm/mi_disp/mi_disp_parser.h', 'msm/mi_disp/mi_disp_print.h', 'msm/mi_disp/mi_disp_procfs.h', 'msm/mi_disp/mi_disp_sysfs.h', 'msm/mi_disp/mi_dsi_display.h', 'msm/mi_disp/mi_dsi_panel.h', 'msm/mi_disp/mi_panel_id.h', 'msm/mi_disp/mi_sde_connector.h', 'msm/mi_disp/mi_sde_encoder.h'],
    includes = ['msm/mi_disp'],
)

ddk_headers(
    name = 'msm_headers',
    hdrs = ['msm/msm_cooling_device.h', 'msm/msm_drv.h', 'msm/msm_gem.h', 'msm/msm_kms.h', 'msm/msm_mmu.h', 'msm/msm_prop.h', 'msm/sde_cesta.h', 'msm/sde_dbg.h', 'msm/sde_dsc_helper.h', 'msm/sde_edid_parser.h', 'msm/sde_hdcp.h', 'msm/sde_hdcp_2x.h', 'msm/sde_power_handle.h', 'msm/sde_rsc_hw.h', 'msm/sde_rsc_priv.h', 'msm/sde_vdc_helper.h', 'msm/shd_drm.h', 'msm/shd_hw.h'],
    includes = ['msm'],
)

ddk_headers(
    name = 'rotator_headers',
    hdrs = ['rotator/sde_rotator_base.h', 'rotator/sde_rotator_core.h', 'rotator/sde_rotator_debug.h', 'rotator/sde_rotator_dev.h', 'rotator/sde_rotator_formats.h', 'rotator/sde_rotator_hwio.h', 'rotator/sde_rotator_inline.h', 'rotator/sde_rotator_io_util.h', 'rotator/sde_rotator_r1.h', 'rotator/sde_rotator_r1_debug.h', 'rotator/sde_rotator_r1_hwio.h', 'rotator/sde_rotator_r1_internal.h', 'rotator/sde_rotator_r3.h', 'rotator/sde_rotator_r3_debug.h', 'rotator/sde_rotator_r3_hwio.h', 'rotator/sde_rotator_r3_internal.h', 'rotator/sde_rotator_smmu.h', 'rotator/sde_rotator_sync.h', 'rotator/sde_rotator_trace.h', 'rotator/sde_rotator_util.h', 'rotator/sde_rotator_vbif.h'],
    includes = ['rotator'],
)

ddk_headers(
    name = 'sde_headers',
    hdrs = ['msm/sde/sde_ad4.h', 'msm/sde/sde_aiqe_common.h', 'msm/sde/sde_color_proc_feature_state_helper.h', 'msm/sde/sde_color_proc_property_helper.h', 'msm/sde/sde_color_processing.h', 'msm/sde/sde_color_processing_aiqe.h', 'msm/sde/sde_connector.h', 'msm/sde/sde_core_irq.h', 'msm/sde/sde_core_perf.h', 'msm/sde/sde_crtc.h', 'msm/sde/sde_encoder.h', 'msm/sde/sde_encoder_dce.h', 'msm/sde/sde_encoder_phys.h', 'msm/sde/sde_fence.h', 'msm/sde/sde_formats.h', 'msm/sde/sde_hw_catalog.h', 'msm/sde/sde_hw_catalog_format.h', 'msm/sde/sde_hw_cdm.h', 'msm/sde/sde_hw_color_proc_aiqe_v1.h', 'msm/sde/sde_hw_color_proc_common_v4.h', 'msm/sde/sde_hw_color_proc_v4.h', 'msm/sde/sde_hw_color_processing.h', 'msm/sde/sde_hw_color_processing_v1_7.h', 'msm/sde/sde_hw_ctl.h', 'msm/sde/sde_hw_dnsc_blur.h', 'msm/sde/sde_hw_ds.h', 'msm/sde/sde_hw_dsc.h', 'msm/sde/sde_hw_dsc_1_2.h', 'msm/sde/sde_hw_dspp.h', 'msm/sde/sde_hw_interrupts.h', 'msm/sde/sde_hw_intf.h', 'msm/sde/sde_hw_lm.h', 'msm/sde/sde_hw_mdss.h', 'msm/sde/sde_hw_pingpong.h', 'msm/sde/sde_hw_qdss.h', 'msm/sde/sde_hw_rc.h', 'msm/sde/sde_hw_reg_dma_v1.h', 'msm/sde/sde_hw_reg_dma_v1_color_proc.h', 'msm/sde/sde_hw_sspp.h', 'msm/sde/sde_hw_top.h', 'msm/sde/sde_hw_uidle.h', 'msm/sde/sde_hw_util.h', 'msm/sde/sde_hw_vbif.h', 'msm/sde/sde_hw_vdc.h', 'msm/sde/sde_hw_wb.h', 'msm/sde/sde_hwio.h', 'msm/sde/sde_irq.h', 'msm/sde/sde_kms.h', 'msm/sde/sde_loopback.h', 'msm/sde/sde_plane.h', 'msm/sde/sde_reg_dma.h', 'msm/sde/sde_rm.h', 'msm/sde/sde_trace.h', 'msm/sde/sde_vbif.h', 'msm/sde/sde_vm.h', 'msm/sde/sde_vm_common.h', 'msm/sde/sde_vm_msgq.h', 'msm/sde/sde_wb.h'],
    includes = ['msm/sde'],
)

ddk_headers(
    name = 'sde_hfi_headers',
    hdrs = ['msm/sde/hfi/hfi_catalog.h', 'msm/sde/hfi/hfi_color_proc.h', 'msm/sde/hfi/hfi_connector.h', 'msm/sde/hfi/hfi_crtc.h', 'msm/sde/hfi/hfi_encoder.h', 'msm/sde/hfi/hfi_kms.h', 'msm/sde/hfi/hfi_plane.h', 'msm/sde/hfi/hfi_wb.h'],
    includes = ['msm/sde/hfi'],
)

ddk_headers(
    name = 'uapi_headers',
    hdrs = ['include/uapi/display/drm/mi_disp.h', 'include/uapi/display/drm/msm_drm_aiqe.h', 'include/uapi/display/drm/msm_drm_pp.h', 'include/uapi/display/drm/sde_drm.h', 'include/uapi/display/hdcp/msm_hdmi_hdcp_mgr.h', 'include/uapi/display/media/mmm_color_fmt.h', 'include/uapi/display/media/msm_sde_rotator.h'],
    includes = ['include/uapi/display'],
)
