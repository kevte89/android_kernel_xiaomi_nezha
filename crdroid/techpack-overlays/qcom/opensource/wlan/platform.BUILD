# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_headers(
    name = 'all-wlan-platform-headers',
    hdrs = [':wlan-platform-headers', ':wlan-platform-private-headers'],
)

ddk_module(
    name = 'canoe_perf_cnss2',
    srcs = ['cnss2/bus.c', 'cnss2/bus.h', 'cnss2/coexistence_service_v01.h', 'cnss2/debug.c', 'cnss2/debug.h', 'cnss2/genl.c', 'cnss2/genl.h', 'cnss2/main.c', 'cnss2/main.h', 'cnss2/pci.c', 'cnss2/pci.h', 'cnss2/pci_platform.h', 'cnss2/power.c', 'cnss2/qmi.h', 'cnss2/reg.h', 'cnss_utils/cnss_common.h', 'cnss_utils/cnss_plat_ipc_qmi.h', 'cnss_utils/cnss_plat_ipc_service_v01.h', 'cnss_utils/device_management_service_v01.h', 'cnss_utils/ip_multimedia_subsystem_private_service_v01.h', 'cnss_utils/wlan_firmware_service_v01.h'],
    includes = ['cnss', 'cnss_utils', '.'],
    kconfig = 'cnss2/Kconfig',
    defconfig = ':cnss2/canoe_perf_defconfig_generate_perf',
    conditional_srcs = {'CONFIG_CNSS2_QMI': {True: ['cnss2/qmi.c', 'cnss2/coexistence_service_v01.c']}, 'CONFIG_PCI_MSM': {True: ['cnss2/pci_qcom.c']}, 'CONFIG_PCIE_QCOM_ECAM': {True: ['cnss2/pci_qcom_ecam.c']}},
    out = 'cnss2.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = [':canoe_perf_cnss_utils', ':canoe_perf_cnss_prealloc', ':canoe_perf_wlan_firmware_service', ':wlan-platform-headers', ':canoe_perf_cnss_plat_ipc_qmi_svc', '@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/qmi_helpers', '@nezha_techpacks//qcom/opensource/securemsm-kernel:canoe_perf_smcinvoke_dlkm', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/soc/qcom/qcom_ramdump', '@nezha_soc//:drivers/soc/qcom/socinfo', '@nezha_soc//:drivers/soc/qcom/pdr_interface', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:drivers/soc/qcom/memory_dump_v2', '@nezha_soc//:drivers/soc/qcom/smem', '@nezha_soc//:drivers/bus/mhi/host/mhi', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', '@nezha_soc//:drivers/soc/qcom/cmd-db', '@nezha_soc//:drivers/soc/qcom/qcom_aoss', '@nezha_soc//:drivers/pci/controller/pci-msm-drv', '@nezha_soc//:drivers/soc/qcom/minidump', '@nezha_soc//:hwid_headers', '@nezha_soc//:drivers/misc/hwid'],
)

ddk_module(
    name = 'canoe_perf_cnss_nl',
    srcs = ['cnss_genl/cnss_nl.c'],
    kconfig = 'cnss_genl/Kconfig',
    defconfig = ':cnss_genl/canoe_perf_defconfig_generate_perf',
    out = 'cnss_nl.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', ':wlan-platform-headers'],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_cnss_plat_ipc_qmi_svc',
    srcs = ['cnss_utils/cnss_common.h', 'cnss_utils/cnss_plat_ipc_qmi.c', 'cnss_utils/cnss_plat_ipc_qmi.h', 'cnss_utils/cnss_plat_ipc_service_v01.c', 'cnss_utils/cnss_plat_ipc_service_v01.h', 'cnss_utils/device_management_service_v01.h', 'cnss_utils/ip_multimedia_subsystem_private_service_v01.h', 'cnss_utils/wlan_firmware_service_v01.h'],
    kconfig = 'cnss_utils/Kconfig',
    defconfig = ':cnss_utils/canoe_perf_defconfig_generate_perf',
    out = 'cnss_plat_ipc_qmi_svc.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/qmi_helpers', '@nezha_soc//:kernel/trace/qcom_ipc_logging'],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_cnss_prealloc',
    srcs = ['cnss_prealloc/cnss_prealloc.c', 'cnss_utils/cnss_common.h', 'cnss_utils/cnss_plat_ipc_qmi.h', 'cnss_utils/cnss_plat_ipc_service_v01.h', 'cnss_utils/device_management_service_v01.h', 'cnss_utils/ip_multimedia_subsystem_private_service_v01.h', 'cnss_utils/wlan_firmware_service_v01.h'],
    includes = ['cnss_utils', '.'],
    kconfig = 'cnss_prealloc/Kconfig',
    defconfig = ':cnss_prealloc/canoe_perf_defconfig_generate_perf',
    out = 'cnss_prealloc.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', ':wlan-platform-headers'],
)

ddk_module(
    name = 'canoe_perf_cnss_utils',
    srcs = ['cnss_utils/cnss_common.h', 'cnss_utils/cnss_plat_ipc_qmi.h', 'cnss_utils/cnss_plat_ipc_service_v01.h', 'cnss_utils/cnss_utils.c', 'cnss_utils/device_management_service_v01.h', 'cnss_utils/ip_multimedia_subsystem_private_service_v01.h', 'cnss_utils/wlan_firmware_service_v01.h'],
    kconfig = 'cnss_utils/Kconfig',
    defconfig = ':cnss_utils/canoe_perf_defconfig_generate_perf',
    out = 'cnss_utils.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = [':wlan-platform-headers', '@nezha_soc//:soc_headers', '@nezha_techpacks//qcom/opensource/data-kernel/drivers/smem-mailbox:canoe_perf_smem_mailbox'],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_icnss2',
    srcs = ['cnss_utils/cnss_common.h', 'cnss_utils/cnss_plat_ipc_qmi.h', 'cnss_utils/cnss_plat_ipc_service_v01.h', 'cnss_utils/device_management_service_v01.h', 'cnss_utils/ip_multimedia_subsystem_private_service_v01.h', 'cnss_utils/wlan_firmware_service_v01.h', 'icnss2/debug.c', 'icnss2/debug.h', 'icnss2/genl.c', 'icnss2/genl.h', 'icnss2/main.c', 'icnss2/main.h', 'icnss2/power.c', 'icnss2/power.h', 'icnss2/qmi.h'],
    includes = ['icnss2', 'cnss_utils', '.'],
    kconfig = 'icnss2/Kconfig',
    copts = [],
    defconfig = ':icnss2/canoe_perf_defconfig_generate_perf',
    conditional_srcs = {'CONFIG_ICNSS2_QMI': {True: ['icnss2/qmi.c']}},
    out = 'icnss2.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/iommu/qcom_iommu_util', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/soc/qcom/qcom_ramdump', '@nezha_soc//:drivers/soc/qcom/socinfo', '@nezha_soc//:drivers/soc/qcom/pdr_interface', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:drivers/soc/qcom/qmi_helpers', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', '@nezha_soc//:drivers/soc/qcom/qcom_aoss', ':canoe_perf_cnss_utils', ':canoe_perf_cnss_prealloc', ':canoe_perf_wlan_firmware_service', ':wlan-platform-headers'],
)

ddk_module(
    name = 'canoe_perf_wlan_firmware_service',
    srcs = ['cnss_utils/cnss_common.h', 'cnss_utils/cnss_plat_ipc_qmi.h', 'cnss_utils/cnss_plat_ipc_service_v01.h', 'cnss_utils/device_management_service_v01.c', 'cnss_utils/device_management_service_v01.h', 'cnss_utils/ip_multimedia_subsystem_private_service_v01.c', 'cnss_utils/ip_multimedia_subsystem_private_service_v01.h', 'cnss_utils/wlan_firmware_service_v01.c', 'cnss_utils/wlan_firmware_service_v01.h'],
    kconfig = 'cnss_utils/Kconfig',
    defconfig = ':cnss_utils/canoe_perf_defconfig_generate_perf',
    out = 'wlan_firmware_service.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/soc/qcom/qmi_helpers'],
    includes = ['.'],
)

genrule(
    name = 'cnss2/canoe_perf_defconfig_generate_perf',
    outs = ['cnss2/canoe_perf_defconfig.generated_perf'],
    srcs = ['cnss2/canoe_gki_defconfig'],
    cmd = 'cat $(SRCS) > $@',
)

genrule(
    name = 'cnss_genl/canoe_perf_defconfig_generate_perf',
    outs = ['cnss_genl/canoe_perf_defconfig.generated_perf'],
    srcs = ['cnss_genl/canoe_gki_defconfig'],
    cmd = 'cat $(SRCS) > $@',
)

genrule(
    name = 'cnss_prealloc/canoe_perf_defconfig_generate_perf',
    outs = ['cnss_prealloc/canoe_perf_defconfig.generated_perf'],
    srcs = ['cnss_prealloc/canoe_gki_defconfig'],
    cmd = 'cat $(SRCS) > $@',
)

genrule(
    name = 'cnss_utils/canoe_perf_defconfig_generate_perf',
    outs = ['cnss_utils/canoe_perf_defconfig.generated_perf'],
    srcs = ['cnss_utils/canoe_gki_defconfig'],
    cmd = 'cat $(SRCS) > $@',
)

genrule(
    name = 'icnss2/canoe_perf_defconfig_generate_perf',
    outs = ['icnss2/canoe_perf_defconfig.generated_perf'],
    srcs = ['icnss2/canoe_gki_defconfig'],
    cmd = 'cat $(SRCS) > $@',
)

ddk_headers(
    name = 'wlan-platform-headers',
    hdrs = ['inc/cnss2.h', 'inc/cnss_nl.h', 'inc/cnss_prealloc.h', 'inc/cnss_utils.h', 'inc/icnss2.h'],
    includes = ['inc'],
)

ddk_headers(
    name = 'wlan-platform-private-headers',
    hdrs = ['cnss2/bus.h', 'cnss2/coexistence_service_v01.h', 'cnss2/debug.h', 'cnss2/genl.h', 'cnss2/main.h', 'cnss2/pci.h', 'cnss2/pci_platform.h', 'cnss2/qmi.h', 'cnss2/reg.h', 'cnss_utils/cnss_common.h', 'cnss_utils/cnss_plat_ipc_qmi.h', 'cnss_utils/cnss_plat_ipc_service_v01.h', 'cnss_utils/device_management_service_v01.h', 'cnss_utils/ip_multimedia_subsystem_private_service_v01.h', 'cnss_utils/wlan_firmware_service_v01.h', 'icnss2/debug.h', 'icnss2/genl.h', 'icnss2/main.h', 'icnss2/power.h', 'icnss2/qmi.h'],
    includes = ['cnss2', 'cnss_utils', 'icnss2'],
)
