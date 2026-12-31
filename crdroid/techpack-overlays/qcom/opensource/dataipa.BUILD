# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_gsim',
    out = 'gsim.ko',
    srcs = ['drivers/platform/msm/gsi/gsi.c', 'drivers/platform/msm/gsi/gsi.h', 'drivers/platform/msm/gsi/gsi_dbg.c', 'drivers/platform/msm/gsi/gsi_emulation.h', 'drivers/platform/msm/gsi/gsi_emulation_stubs.h', 'drivers/platform/msm/gsi/gsi_trace.h', 'drivers/platform/msm/gsi/gsihal/gsihal.c', 'drivers/platform/msm/gsi/gsihal/gsihal.h', 'drivers/platform/msm/gsi/gsihal/gsihal_i.h', 'drivers/platform/msm/gsi/gsihal/gsihal_reg.c', 'drivers/platform/msm/gsi/gsihal/gsihal_reg.h', 'drivers/platform/msm/gsi/gsihal/gsihal_reg_i.h'],
    kconfig = 'config/Kconfig',
    defconfig = ':perf_defconfig',
    conditional_srcs = {'CONFIG_IPA_EMULATION': {True: ['drivers/platform/msm/gsi/gsi_emulation.c']}},
    local_defines = ['GSI_TRACE_INCLUDE_PATH=drivers/platform/msm/gsi'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = [':gsi_headers', ':include_headers', '@nezha_soc//:soc_headers', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/soc/qcom/qcom_va_minidump'],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_ipam',
    out = 'ipam.ko',
    srcs = ['drivers/platform/msm/ipa/ipa_v3/ipa.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_client.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_debugfs.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_elf_dump.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_defs.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_dma.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_dp.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_emulation_stubs.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_eth_i.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_flt.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_hdr.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_hw_stats.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_elf_dump.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_interrupts.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_intf.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_mhi.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_nat.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_odl.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_odl.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_opt_log.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_opt_log.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_pm.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_pm.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_qdss.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_qmi_service.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_qmi_service.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_qmi_service_v01.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_rt.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_stats.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_stats.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_trace.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_uc.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_uc_holb_monitor.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_uc_holb_monitor.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_uc_mhi.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_uc_ntn.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_uc_offload_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_uc_wdi.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_utils.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_wdi3_i.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_wigig_i.c', 'drivers/platform/msm/ipa/ipa_v3/rmnet_ctl_ipa.c', 'drivers/platform/msm/ipa/ipa_v3/rmnet_ipa.c', 'drivers/platform/msm/ipa/ipa_v3/rmnet_ipa_fd_ioctl.c', 'drivers/platform/msm/ipa/ipa_v3/rmnet_ll_ipa.c', 'drivers/platform/msm/ipa/ipa_v3/teth_bridge.c', 'drivers/platform/msm/ipa/ipa_clients/ipa_eth.c', 'drivers/platform/msm/ipa/ipa_clients/ipa_gsb.c', 'drivers/platform/msm/ipa/ipa_clients/ipa_mhi_client.c', 'drivers/platform/msm/ipa/ipa_clients/ipa_uc_offload.c', 'drivers/platform/msm/ipa/ipa_clients/ipa_usb.c', 'drivers/platform/msm/ipa/ipa_clients/ipa_wdi3.c', 'drivers/platform/msm/ipa/ipa_clients/ipa_wigig.c', 'drivers/platform/msm/ipa/ipa_clients/rndis_ipa.h', 'drivers/platform/msm/ipa/ipa_clients/ncm_ipa.h', 'drivers/platform/msm/ipa/ipa_clients/rndis_ipa_trace.h', 'drivers/platform/msm/ipa/ipa_clients/ncm_ipa_trace.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal.c', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_fltrt.c', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_fltrt.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_fltrt_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_hw_stats.c', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_hw_stats.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_hw_stats_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_nat.c', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_nat.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_nat_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_reg.c', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_reg.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_reg_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_tsp.h', 'drivers/platform/msm/ipa/ipa_clients/ecm_ipa.h', 'drivers/platform/msm/ipa/ipa_v3/dump/ipa5.5/gsi_hwio.h', 'drivers/platform/msm/ipa/ipa_v3/dump/ipa5.5/gsi_hwio_def.h', 'drivers/platform/msm/ipa/ipa_v3/dump/ipa5.5/ipa_access_control.h', 'drivers/platform/msm/ipa/ipa_v3/dump/ipa5.5/ipa_gcc_hwio.h', 'drivers/platform/msm/ipa/ipa_v3/dump/ipa5.5/ipa_gcc_hwio_def.h', 'drivers/platform/msm/ipa/ipa_v3/dump/ipa5.5/ipa_hw_common_ex.h', 'drivers/platform/msm/ipa/ipa_v3/dump/ipa5.5/ipa_hwio.h', 'drivers/platform/msm/ipa/ipa_v3/dump/ipa5.5/ipa_hwio_def.h', 'drivers/platform/msm/ipa/ipa_v3/dump/ipa5.5/ipa_pkt_cntxt.h', 'drivers/platform/msm/ipa/ipa_v3/dump/ipa5.5/ipa_reg_dump.c', 'drivers/platform/msm/ipa/ipa_v3/dump/ipa5.5/ipa_reg_dump.h', 'drivers/platform/msm/ipa/ipa_common_i.h', 'drivers/platform/msm/ipa/ipa_rm.c', 'drivers/platform/msm/ipa/ipa_rm_dependency_graph.c', 'drivers/platform/msm/ipa/ipa_rm_dependency_graph.h', 'drivers/platform/msm/ipa/ipa_rm_i.h', 'drivers/platform/msm/ipa/ipa_rm_inactivity_timer.c', 'drivers/platform/msm/ipa/ipa_rm_peers_list.c', 'drivers/platform/msm/ipa/ipa_rm_peers_list.h', 'drivers/platform/msm/ipa/ipa_rm_resource.c', 'drivers/platform/msm/ipa/ipa_rm_resource.h', 'drivers/platform/msm/ipa/ipa_uc_offload_common_i.h'],
    kconfig = 'config/Kconfig',
    defconfig = ':perf_defconfig',
    conditional_srcs = {'CONFIG_IPA3_MHI_PRIME_MANAGER': {True: ['drivers/platform/msm/ipa/ipa_v3/ipa_mpm.c']}, 'CONFIG_IPA3_MHI_PROXY': {True: ['drivers/platform/msm/ipa/ipa_v3/ipa_mhi_proxy.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_mhi_proxy.c']}, 'CONFIG_IPA_TSP': {True: ['drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_tsp.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_tsp.c']}, 'CONFIG_ECM_IPA': {True: ['drivers/platform/msm/ipa/ipa_clients/ecm_ipa.c']}, 'CONFIG_RNDIS_IPA': {True: ['drivers/platform/msm/ipa/ipa_clients/rndis_ipa.c']}, 'CONFIG_NCM_IPA': {True: ['drivers/platform/msm/ipa/ipa_clients/ncm_ipa.c']}, 'CONFIG_IPA_UT': {True: ['drivers/platform/msm/ipa/test/ipa_ut_framework.c', 'drivers/platform/msm/ipa/test/ipa_ut_framework.h', 'drivers/platform/msm/ipa/test/ipa_ut_i.h', 'drivers/platform/msm/ipa/test/ipa_ut_suite_list.h', 'drivers/platform/msm/ipa/test/ipa_test_example.c', 'drivers/platform/msm/ipa/test/ipa_test_mhi.c', 'drivers/platform/msm/ipa/test/ipa_test_dma.c', 'drivers/platform/msm/ipa/test/ipa_test_hw_stats.c', 'drivers/platform/msm/ipa/test/ipa_pm_ut.c', 'drivers/platform/msm/ipa/test/ipa_test_wdi3.c', 'drivers/platform/msm/ipa/test/ipa_test_ntn.c']}, 'CONFIG_ARCH_NIOBE': {True: ['drivers/platform/msm/ipa/ipa_v3/ipa_rtp_genl.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_rtp_genl.c', 'drivers/platform/msm/ipa/ipa_v3/ipa_uc_rtp.c']}},
    local_defines = ['GSI_TRACE_INCLUDE_PATH=drivers/platform/msm/gsi', 'IPA_TRACE_INCLUDE_PATH=drivers/platform/msm/ipa/ipa_v3', 'RNDIS_TRACE_INCLUDE_PATH=drivers/platform/msm/ipa/ipa_clients', 'NCM_TRACE_INCLUDE_PATH=drivers/platform/msm/ipa/ipa_clients', 'CONFIG_IPA_RMNET_MEM=y'],
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = [':perf_config_headers', ':gsi_headers', ':include_headers', ':ipa_headers', ':ipa_clients', ':canoe_perf_gsim', '@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mdt_loader', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/soc/qcom/smem', '@nezha_soc//:drivers/soc/qcom/qcom_aoss', '@nezha_soc//:drivers/soc/qcom/qcom_ramdump', '@nezha_soc//:drivers/soc/qcom/qmi_helpers', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:techpack_ref/drivers/usb/gadget/function/usb_f_gsi', '@nezha_soc//:drivers/soc/qcom/qcom_va_minidump', '@nezha_techpacks//qcom/opensource/datarmnet-ext/mem:canoe_perf_rmnet_mem'],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_ipanetm',
    out = 'ipanetm.ko',
    srcs = ['drivers/platform/msm/ipa/ipa_v3/ipa_net.c'],
    kconfig = 'config/Kconfig',
    defconfig = ':perf_defconfig',
    kernel_build = '@kleaf//common:kernel_aarch64',
    local_defines = ['RNDIS_TRACE_INCLUDE_PATH=drivers/platform/msm/ipa/ipa_clients'],
    deps = [':perf_config_headers', ':canoe_perf_ipam', ':gsi_headers', ':include_headers', ':ipa_headers', ':ipa_clients', '@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mdt_loader', '@nezha_soc//:kernel/trace/qcom_ipc_logging'],
    includes = ['.'],
)

ddk_headers(
    name = 'gsi_headers',
    hdrs = ['drivers/platform/msm/gsi/gsi.h', 'drivers/platform/msm/gsi/gsi_emulation.h', 'drivers/platform/msm/gsi/gsi_emulation_stubs.h', 'drivers/platform/msm/gsi/gsi_trace.h', 'drivers/platform/msm/gsi/gsihal/gsihal.h', 'drivers/platform/msm/gsi/gsihal/gsihal_i.h', 'drivers/platform/msm/gsi/gsihal/gsihal_reg.h', 'drivers/platform/msm/gsi/gsihal/gsihal_reg_i.h'],
    includes = ['drivers/platform/msm/gsi', 'drivers/platform/msm/gsi/gsihal'],
)

ddk_headers(
    name = 'include_headers',
    hdrs = [':ipa_uapi_headers', ':ipa_include_headers'],
)

ddk_headers(
    name = 'ipa_clients',
    hdrs = ['drivers/platform/msm/ipa/ipa_clients/ecm_ipa.h', 'drivers/platform/msm/ipa/ipa_clients/ncm_ipa.h', 'drivers/platform/msm/ipa/ipa_clients/ncm_ipa_trace.h', 'drivers/platform/msm/ipa/ipa_clients/rndis_ipa.h', 'drivers/platform/msm/ipa/ipa_clients/rndis_ipa_trace.h'],
    includes = ['drivers/platform/msm/ipa/ipa_clients'],
)

ddk_headers(
    name = 'ipa_headers',
    hdrs = ['drivers/platform/msm/ipa/ipa_common_i.h', 'drivers/platform/msm/ipa/ipa_rm_dependency_graph.h', 'drivers/platform/msm/ipa/ipa_rm_i.h', 'drivers/platform/msm/ipa/ipa_rm_peers_list.h', 'drivers/platform/msm/ipa/ipa_rm_resource.h', 'drivers/platform/msm/ipa/ipa_test_module/ipa_rm_ut.h', 'drivers/platform/msm/ipa/ipa_test_module/ipa_test_module.h', 'drivers/platform/msm/ipa/ipa_test_module/ipa_test_module_tsp.h', 'drivers/platform/msm/ipa/ipa_uc_offload_common_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_defs.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_elf_dump.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_emulation_stubs.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_mhi_proxy.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_odl.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_opt_log.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_pm.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_qmi_service.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_rtp_genl.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_stats.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_trace.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_tsp.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_uc_holb_monitor.h', 'drivers/platform/msm/ipa/ipa_v3/ipa_uc_offload_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_fltrt.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_fltrt_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_hw_stats.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_hw_stats_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_nat.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_nat_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_reg.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_reg_i.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_tsp.h', 'drivers/platform/msm/ipa/ipa_v3/ipahal/ipahal_tsp_i.h'],
    includes = ['drivers/platform/msm/ipa', 'drivers/platform/msm/ipa/ipa_test_module', 'drivers/platform/msm/ipa/ipa_v3', 'drivers/platform/msm/ipa/ipa_v3/ipahal'],
)

ddk_headers(
    name = 'ipa_include_headers',
    hdrs = ['drivers/platform/msm/include/linux/ipa.h', 'drivers/platform/msm/include/linux/ipa_eth.h', 'drivers/platform/msm/include/linux/ipa_mhi.h', 'drivers/platform/msm/include/linux/ipa_odu_bridge.h', 'drivers/platform/msm/include/linux/ipa_qdss.h', 'drivers/platform/msm/include/linux/ipa_uc_offload.h', 'drivers/platform/msm/include/linux/ipa_wdi3.h', 'drivers/platform/msm/include/linux/ipa_wigig.h', 'drivers/platform/msm/include/linux/msm_gsi.h'],
    includes = ['drivers/platform/msm/include', 'drivers/platform/msm/include/linux'],
)

ddk_headers(
    name = 'ipa_uapi_headers',
    hdrs = ['drivers/platform/msm/include/uapi/linux/ipa_qmi_service_v01.h', 'drivers/platform/msm/include/uapi/linux/msm_ipa.h', 'drivers/platform/msm/include/uapi/linux/rmnet_ipa_fd_ioctl.h'],
    includes = ['drivers/platform/msm/include/uapi'],
)

ddk_headers(
    name = 'perf_config_headers',
    hdrs = ['config/dataipa_vendor.h'],
    includes = ['config'],
)

genrule(
    name = 'perf_defconfig',
    srcs = ['config/dataipa_GKI.conf'],
    outs = ['gki_defconfig.conf'],
    cmd = "cat $(SRCS) | sed -e 's/^export //g' > $@",
)
