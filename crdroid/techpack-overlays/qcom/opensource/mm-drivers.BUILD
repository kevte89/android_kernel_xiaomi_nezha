# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers')

package(default_visibility = ["//visibility:public"])

ddk_headers(
    name = 'mm_drivers_configs',
    hdrs = ['config/augen5mmdriversconf.h', 'config/kalamammdriversconf.h'],
    includes = ['config'],
)

ddk_headers(
    name = 'mm_drivers_headers',
    hdrs = [':mm_drivers_configs', '@nezha_techpacks//qcom/opensource/mm-drivers/hw_fence:hw_fence_headers', '@nezha_techpacks//qcom/opensource/mm-drivers/sync_fence:sync_fence_uapi_headers', '@nezha_techpacks//qcom/opensource/mm-drivers/msm_ext_display:msm_ext_display_headers', '@nezha_techpacks//qcom/opensource/mm-drivers/sync_fence:sync_fence_headers', '@nezha_techpacks//qcom/opensource/mm-drivers/hfi_core:hfi_core_headers'],
)
