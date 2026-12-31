# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_config", "ddk_module")

def define_source_iorap_candidate():
    root = "drivers/xiaomi/source-candidates/iorap2-nezha"
    ddk_config(
        name = "source_iorap_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        kconfigs = [root + "/Kconfig"],
        defconfig = "@kleaf//crdroid:source-iorap.config",
    )
    ddk_module(
        name = "source_iorap/iorap2",
        out = "iorap2.ko",
        srcs = [root + "/" + name for name in ["lb_main.c", "lb_cold.c", "lb_hot.c", "lb_pkg.c", "lb.h"]],
        includes = [root],
        config = ":source_iorap_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":soc_headers", "@kleaf//common:all_headers"],
    )
