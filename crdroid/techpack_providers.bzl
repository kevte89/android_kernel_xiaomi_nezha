# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_prebuilt_module")
load("@kleaf//crdroid:techpack_original_providers.bzl", "TECHPACK_ORIGINAL_PROVIDERS")

def define_techpack_providers():
    for spec in TECHPACK_ORIGINAL_PROVIDERS:
        stem = spec["out"].removesuffix(".ko")
        ddk_prebuilt_module(
            name = spec["name"],
            src = "@kleaf//crdroid:techpack_original_modules/" + spec["out"],
            module_symvers = "@kleaf//crdroid:techpack_original_modules/" + stem + ".symvers",
            modules_order = "@kleaf//crdroid:techpack_original_modules/" + stem + ".order",
            config = ":nezha_config",
            kernel_build = "@kleaf//common:kernel_aarch64",
        )
