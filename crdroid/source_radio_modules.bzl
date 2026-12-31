# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_config", "ddk_module")

def define_source_radio_candidates():
    root = "drivers/xiaomi/source-candidates/jtag-nezha"
    ddk_config(
        name = "source_radio_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        kconfigs = [root + "/Kconfig"],
        defconfig = "@kleaf//crdroid:source-radio.config",
    )
    ddk_module(
        name = "source_radio/jtag-io",
        out = "jtag-io.ko",
        srcs = [root + "/jtag-io.c"],
        config = ":source_radio_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":soc_headers", "@kleaf//common:all_headers"],
    )
