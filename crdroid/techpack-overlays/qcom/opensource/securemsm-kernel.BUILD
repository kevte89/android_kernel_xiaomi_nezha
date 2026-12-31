# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_hdcp_qseecom_dlkm',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['hdcp/hdcp1.h', 'hdcp/hdcp1_ops.h', 'hdcp/hdcp2p2.h', 'hdcp/hdcp_main.c', 'hdcp/hdcp_main.h', 'hdcp/hdcp_qseecom.c', 'hdcp/hdcp_qseecom.h', 'hdcp/hdcp_smcinvoke.c', 'hdcp/hdcp_smcinvoke.h'],
    out = 'hdcp_qseecom_dlkm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/firmware/qcom/si_core/si_core_module', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_soc//:drivers/dma-buf/heaps/qcom_dma_heaps', '@nezha_soc//:drivers/soc/qcom/sps/sps_drv', '@nezha_soc//:drivers/misc/qseecom_proxy', ':hdcp_qseecom_dlkm', 'canoe_perf_smcinvoke_dlkm', 'canoe_perf_qseecom_dlkm'],
    hdrs = [],
    local_defines = ['SMCINVOKE_TRACE_INCLUDE_PATH=smcinvoke/compat', 'CONFIG_QCOM_SI_CORE_TEST', 'CONFIG_QCOM_SMCINVOKE', 'CONFIG_QSEECOM_COMPAT', 'CONFIG_QCOM_SI_CORE', 'CONFIG_MSM_TMECOM_QMP', 'CONFIG_TZLOG_TIME_CONSOLIDATE'],
    copts = ['-include', 'config/sec-kernel_defconfig.h'],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_qce50_dlkm',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['crypto-qti/qce50.c'],
    out = 'qce50_dlkm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/firmware/qcom/si_core/si_core_module', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_soc//:drivers/dma-buf/heaps/qcom_dma_heaps', '@nezha_soc//:drivers/soc/qcom/sps/sps_drv', '@nezha_soc//:drivers/misc/qseecom_proxy', ':qcedev_local_headers'],
    hdrs = [],
    local_defines = ['SMCINVOKE_TRACE_INCLUDE_PATH=smcinvoke/compat', 'CONFIG_QCOM_SI_CORE_TEST', 'CONFIG_QCOM_SMCINVOKE', 'CONFIG_QSEECOM_COMPAT', 'CONFIG_QCOM_SI_CORE', 'CONFIG_MSM_TMECOM_QMP', 'CONFIG_TZLOG_TIME_CONSOLIDATE'],
    copts = [],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_qcedev-mod_dlkm',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['crypto-qti/compat_qcedev.c', 'crypto-qti/qcedev.c', 'crypto-qti/qcedev_smmu.c'],
    out = 'qcedev-mod_dlkm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/firmware/qcom/si_core/si_core_module', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_soc//:drivers/dma-buf/heaps/qcom_dma_heaps', '@nezha_soc//:drivers/soc/qcom/sps/sps_drv', '@nezha_soc//:drivers/misc/qseecom_proxy', ':qcedev_local_headers', 'canoe_perf_qce50_dlkm'],
    hdrs = [],
    local_defines = ['SMCINVOKE_TRACE_INCLUDE_PATH=smcinvoke/compat', 'CONFIG_QCOM_SI_CORE_TEST', 'CONFIG_QCOM_SMCINVOKE', 'CONFIG_QSEECOM_COMPAT', 'CONFIG_QCOM_SI_CORE', 'CONFIG_MSM_TMECOM_QMP', 'CONFIG_TZLOG_TIME_CONSOLIDATE'],
    copts = [],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_qcrypto-msm_dlkm',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['crypto-qti/qcrypto.c'],
    out = 'qcrypto-msm_dlkm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/firmware/qcom/si_core/si_core_module', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_soc//:drivers/dma-buf/heaps/qcom_dma_heaps', '@nezha_soc//:drivers/soc/qcom/sps/sps_drv', '@nezha_soc//:drivers/misc/qseecom_proxy', ':qcedev_local_headers', 'canoe_perf_qce50_dlkm'],
    hdrs = [],
    local_defines = ['SMCINVOKE_TRACE_INCLUDE_PATH=smcinvoke/compat', 'CONFIG_QCOM_SI_CORE_TEST', 'CONFIG_QCOM_SMCINVOKE', 'CONFIG_QSEECOM_COMPAT', 'CONFIG_QCOM_SI_CORE', 'CONFIG_MSM_TMECOM_QMP', 'CONFIG_TZLOG_TIME_CONSOLIDATE'],
    copts = [],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_qrng_dlkm',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['qrng/msm_rng.c'],
    out = 'qrng_dlkm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/firmware/qcom/si_core/si_core_module', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_soc//:drivers/dma-buf/heaps/qcom_dma_heaps', '@nezha_soc//:drivers/soc/qcom/sps/sps_drv', '@nezha_soc//:drivers/misc/qseecom_proxy', ':qcedev_local_headers'],
    hdrs = [],
    local_defines = ['SMCINVOKE_TRACE_INCLUDE_PATH=smcinvoke/compat', 'CONFIG_QCOM_SI_CORE_TEST', 'CONFIG_QCOM_SMCINVOKE', 'CONFIG_QSEECOM_COMPAT', 'CONFIG_QCOM_SI_CORE', 'CONFIG_MSM_TMECOM_QMP', 'CONFIG_TZLOG_TIME_CONSOLIDATE'],
    copts = [],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_qseecom_dlkm',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['qseecom/ice.h', 'qseecom/qseecom.c', 'qseecom/qseecom_32bit_impl.c'],
    out = 'qseecom_dlkm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/firmware/qcom/si_core/si_core_module', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_soc//:drivers/dma-buf/heaps/qcom_dma_heaps', '@nezha_soc//:drivers/soc/qcom/sps/sps_drv', '@nezha_soc//:drivers/misc/qseecom_proxy', ':qseecom_kernel_headers'],
    hdrs = [],
    local_defines = ['SMCINVOKE_TRACE_INCLUDE_PATH=smcinvoke/compat', 'CONFIG_QCOM_SI_CORE_TEST', 'CONFIG_QCOM_SMCINVOKE', 'CONFIG_QSEECOM_COMPAT', 'CONFIG_QCOM_SI_CORE', 'CONFIG_MSM_TMECOM_QMP', 'CONFIG_TZLOG_TIME_CONSOLIDATE'],
    copts = [],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_smcinvoke_dlkm',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['smcinvoke/si_core_xts/qseecom.c', 'smcinvoke/si_core_xts/smci.c', 'smcinvoke/si_core_xts/smci_impl.h', 'smcinvoke/si_core_xts/smci_kernel.c', 'smcinvoke/si_core_xts/trace_smci.h'],
    out = 'smcinvoke_dlkm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/firmware/qcom/si_core/si_core_module', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_soc//:drivers/dma-buf/heaps/qcom_dma_heaps', '@nezha_soc//:drivers/soc/qcom/sps/sps_drv', '@nezha_soc//:drivers/misc/qseecom_proxy', ':smcinvoke_kernel_headers', ':qseecom_kernel_headers'],
    hdrs = [':smcinvoke_kernel_headers'],
    local_defines = ['SMCINVOKE_TRACE_INCLUDE_PATH=smcinvoke/compat', 'CONFIG_QCOM_SI_CORE_TEST', 'CONFIG_QCOM_SMCINVOKE', 'CONFIG_QSEECOM_COMPAT', 'CONFIG_QCOM_SI_CORE', 'CONFIG_MSM_TMECOM_QMP', 'CONFIG_TZLOG_TIME_CONSOLIDATE', 'SMCI_TRACE_INCLUDE_PATH=smcinvoke/si_core_xts'],
    copts = [],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_smmu_proxy_dlkm',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['smmu-proxy/qti-smmu-proxy-common.c', 'smmu-proxy/qti-smmu-proxy-pvm.c'],
    out = 'smmu_proxy_dlkm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/firmware/qcom/si_core/si_core_module', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_soc//:drivers/dma-buf/heaps/qcom_dma_heaps', '@nezha_soc//:drivers/soc/qcom/sps/sps_drv', '@nezha_soc//:drivers/misc/qseecom_proxy', 'canoe_perf_smcinvoke_dlkm', ':smmu_proxy_headers'],
    hdrs = [],
    local_defines = ['SMCINVOKE_TRACE_INCLUDE_PATH=smcinvoke/compat', 'CONFIG_QCOM_SI_CORE_TEST', 'CONFIG_QCOM_SMCINVOKE', 'CONFIG_QSEECOM_COMPAT', 'CONFIG_QCOM_SI_CORE', 'CONFIG_MSM_TMECOM_QMP', 'CONFIG_TZLOG_TIME_CONSOLIDATE'],
    copts = [],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_tmecom-intf_dlkm',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['tmecom/tmecom.c', 'tmecom/tmecom.h', 'tmecom/tmelog.c'],
    out = 'tmecom-intf_dlkm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/firmware/qcom/si_core/si_core_module', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_soc//:drivers/dma-buf/heaps/qcom_dma_heaps', '@nezha_soc//:drivers/soc/qcom/sps/sps_drv', '@nezha_soc//:drivers/misc/qseecom_proxy', ':tmecom_kernel_headers'],
    hdrs = [],
    local_defines = ['SMCINVOKE_TRACE_INCLUDE_PATH=smcinvoke/compat', 'CONFIG_QCOM_SI_CORE_TEST', 'CONFIG_QCOM_SMCINVOKE', 'CONFIG_QSEECOM_COMPAT', 'CONFIG_QCOM_SI_CORE', 'CONFIG_MSM_TMECOM_QMP', 'CONFIG_TZLOG_TIME_CONSOLIDATE'],
    copts = [],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_tz_log_dlkm',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['tz_log/tz_log.c'],
    out = 'tz_log_dlkm.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf', '@nezha_soc//:drivers/soc/qcom/mem_buf/mem_buf_dev', '@nezha_soc//:drivers/firmware/qcom/qcom-scm', '@nezha_soc//:drivers/firmware/qcom/si_core/si_core_module', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:drivers/virt/gunyah/gh_msgq', '@nezha_soc//:drivers/dma-buf/heaps/qcom_dma_heaps', '@nezha_soc//:drivers/soc/qcom/sps/sps_drv', '@nezha_soc//:drivers/misc/qseecom_proxy', ':tmecom_kernel_headers', 'canoe_perf_tmecom-intf_dlkm'],
    hdrs = [],
    local_defines = ['SMCINVOKE_TRACE_INCLUDE_PATH=smcinvoke/compat', 'CONFIG_QCOM_SI_CORE_TEST', 'CONFIG_QCOM_SMCINVOKE', 'CONFIG_QSEECOM_COMPAT', 'CONFIG_QCOM_SI_CORE', 'CONFIG_MSM_TMECOM_QMP', 'CONFIG_TZLOG_TIME_CONSOLIDATE'],
    copts = [],
    includes = ['.'],
)

ddk_headers(
    name = 'hdcp_qseecom_dlkm',
    hdrs = ['config/sec-kernel_defconfig.h', 'config/sec-kernel_defconfig_hibernate_tzdata_mgr.h', 'config/sec-kernel_defconfig_qcedev_fe.h', 'config/sec-kernel_defconfig_qrng.h', 'config/sec-kernel_defconfig_qseecom.h', 'config/sec-kernel_defconfig_qseecom_compat.h', 'config/sec-kernel_defconfig_si_core_test.h', 'config/sec-kernel_defconfig_smcinvoke.h', 'config/sec-kernel_defconfig_smmu_proxy.h', 'include/linux/CTrustedCameraDriver.h', 'include/linux/IClientEnv.h', 'include/linux/ITrustedCameraDriver.h', 'include/linux/ctrusted_camera_driver.h', 'include/linux/hibernate_tzdata_mgr.h', 'include/linux/smci_clientenv.h', 'include/linux/smci_object.h', 'include/linux/smcinvoke.h', 'include/linux/smcinvoke_object.h', 'include/linux/tmelog.h', 'include/linux/trusted_camera_driver.h', 'include/smci/interface/IAppClient.h', 'include/smci/interface/IAppController.h', 'include/smci/interface/IAppLoader.h', 'include/smci/interface/IOpener.h', 'include/smci/interface/smci_appclient.h', 'include/smci/interface/smci_appcontroller.h', 'include/smci/interface/smci_apploader.h', 'include/smci/interface/smci_opener.h', 'include/smci/uid/CAppClient.h', 'include/smci/uid/CAppLoader.h', 'linux/misc/qseecom_kernel.h', 'linux/misc/qseecom_priv.h', 'linux/misc/qseecomi.h'],
    includes = ['.', 'config', 'include', 'linux'],
)

ddk_headers(
    name = 'qcedev_local_headers',
    hdrs = ['crypto-qti/fips_status.h', 'crypto-qti/qce.h', 'crypto-qti/qce50.h', 'crypto-qti/qce_ota.h', 'crypto-qti/qcedev_smmu.h', 'crypto-qti/qcedevi.h', 'crypto-qti/qcom_crypto_device.h', 'crypto-qti/qcrypto.h', 'crypto-qti/qcryptohw_50.h', 'include/uapi/linux/compat_qcedev.h', 'include/uapi/linux/qcedev.h', 'include/uapi/linux/qcota.h', 'include/uapi/linux/qrng.h', 'include/uapi/linux/qseecom.h', 'include/uapi/linux/qseecom_32bit_impl.h', 'include/uapi/linux/qseecom_api.h', 'include/uapi/linux/smcinvoke.h'],
    includes = ['linux', 'include/uapi', 'include/uapi/linux', 'crypto-qti'],
)

ddk_headers(
    name = 'qseecom_kernel_headers',
    hdrs = ['include/uapi/linux/qseecom.h', 'include/uapi/linux/qseecom_32bit_impl.h', 'include/uapi/linux/qseecom_api.h', 'linux/misc/qseecom_kernel.h', 'linux/misc/qseecom_priv.h', 'linux/misc/qseecomi.h'],
    includes = ['linux', 'include/uapi', 'include/uapi/linux'],
)

ddk_headers(
    name = 'smcinvoke_kernel_headers',
    hdrs = ['include/linux/CTrustedCameraDriver.h', 'include/linux/IClientEnv.h', 'include/linux/ITrustedCameraDriver.h', 'include/linux/ctrusted_camera_driver.h', 'include/linux/smci_clientenv.h', 'include/linux/smci_object.h', 'include/linux/smcinvoke.h', 'include/linux/smcinvoke_object.h', 'include/linux/trusted_camera_driver.h', 'include/smci/interface/IOpener.h', 'include/smci/interface/smci_opener.h', 'include/uapi/linux/smcinvoke.h'],
    includes = ['include', 'include/linux', 'linux', 'include/uapi/linux'],
)

ddk_headers(
    name = 'smmu_proxy_headers',
    hdrs = ['smmu-proxy/include/uapi/linux/qti-smmu-proxy.h', 'smmu-proxy/linux/qti-smmu-proxy.h', 'smmu-proxy/qti-smmu-proxy-common.h', 'smmu-proxy/qti-smmu-proxy-msgq.h'],
    includes = ['.', 'smmu-proxy'],
)

ddk_headers(
    name = 'tmecom_kernel_headers',
    hdrs = ['include/linux/tmelog.h'],
    includes = ['include'],
)
