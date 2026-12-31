# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_config", "ddk_module", "ddk_prebuilt_module")
load("@kleaf//crdroid:source_ports.bzl", "SOURCE_PORTS")

def define_source_ports():
    # CPQ still requires the original task-QoS producer. Its real exports are
    # link inputs only; this does not qualify os_cpu_qi as a source driver.
    ddk_prebuilt_module(
        name = "source_port_ref/os_cpu_qi",
        kernel_build = "@kleaf//common:kernel_aarch64",
        config = ":nezha_config",
        src = "@kleaf//crdroid:source_port_original_modules/os_cpu_qi.ko",
        module_symvers = "@kleaf//crdroid:source_port_original_modules/os_cpu_qi.symvers",
        modules_order = "@kleaf//crdroid:source_port_original_modules/os_cpu_qi.order",
    )
    ddk_config(
        name = "source_port_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        kconfigs = [spec["directory"] + "/Kconfig" for spec in SOURCE_PORTS if "target" not in spec],
        defconfig = "@kleaf//crdroid:source-ports.config",
    )
    for spec in SOURCE_PORTS:
        if "target" in spec:
            continue
        directory = spec["directory"]
        ddk_module(
            name = "source_port/" + spec["name"],
            out = spec["out"],
            srcs = [directory + "/" + path for path in spec["srcs"]],
            includes = [directory],
            config = ":source_port_config",
            kernel_build = "@kleaf//common:kernel_aarch64",
            deps = spec["deps"] + [":soc_headers", "@kleaf//common:all_headers"],
        )
