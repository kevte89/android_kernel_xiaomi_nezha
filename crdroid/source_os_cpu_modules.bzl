# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_config", "ddk_module")

def define_source_os_cpu_candidates():
    root = "drivers/xiaomi/source-candidates/"
    ddk_config(
        name = "source_os_cpu_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":source_port_config"],
        kconfigs = [root + "plat-common-nezha/Kconfig"],
        defconfig = "@kleaf//crdroid:source-os-cpu.config",
    )
    common = [":soc_headers", "@kleaf//common:all_headers"]
    for name, directory, files, deps in [
        ("plat_common", "plat-common-nezha",
         ["plat_dispatch.c", "plat_policy.c", "plat_init.c", "plat_common.h"], []),
        ("rtg", "rtg-nezha", ["rtg.c", "rtg.h"],
         [":source_os_cpu/plat_common", ":source_port/perf_actuator"]),
    ]:
        ddk_module(
            name = "source_os_cpu/" + name,
            out = name + ".ko",
            kernel_build = "@kleaf//common:kernel_aarch64",
            config = ":source_os_cpu_config",
            srcs = [root + directory + "/" + file for file in files],
            includes = [root + directory],
            deps = common + deps,
        )
