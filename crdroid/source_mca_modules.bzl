# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_config", "ddk_module", "ddk_prebuilt_module")

def define_source_mca_candidates():
    references = ["mca_event", "mca_log", "mca_parse_dts", "mca_sysfs"]
    for name in references:
        ddk_prebuilt_module(
            name = "source_mca_ref/" + name,
            kernel_build = "@kleaf//common:kernel_aarch64",
            config = ":nezha_config",
            src = "@kleaf//crdroid:source_mca_original_modules/" + name + ".ko",
            module_symvers = "@kleaf//crdroid:source_mca_original_modules/" + name + ".symvers",
            modules_order = "@kleaf//crdroid:source_mca_original_modules/" + name + ".order",
        )
    root = "drivers/power/supply/mca/source-candidates/"
    ddk_config(
        name = "source_mca_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        kconfigs = [root + directory + "/Kconfig" for directory in [
            "cp-class-nezha", "mievent-nezha", "sc8531-nezha",
        ]],
        defconfig = "@kleaf//crdroid:source-mca.config",
    )
    common = [":soc_headers", "@kleaf//common:all_headers"]
    includes = ["drivers/power/supply/mca/include", "drivers/misc"]
    for name, directory, files, deps in [
        (
            "mca_platform_cp_class", "cp-class-nezha",
            ["mca_platform_cp_class.c", "platform_cp_class.h"],
            [":source_mca_ref/" + ref for ref in ["mca_log", "mca_sysfs", "mca_parse_dts"]],
        ),
        (
            "mca_charge_mievent", "mievent-nezha",
            ["mca_charge_mievent.c", "include/mca/common/mca_charge_mievent.h"],
            [":source_mca_ref/mca_log", ":source_mca_ref/mca_event", ":drivers/misc/miev"],
        ),
        (
            "sc8531", "sc8531-nezha",
            ["sc8531_driver.c", "sc8531_control.c", "sc8531_io.c", "sc8531_control.h", "sc8531_io.h"],
            [":source_mca_ref/" + ref for ref in references] +
            [":source_mca/mca_platform_cp_class", ":source_mca/mca_charge_mievent"],
        ),
    ]:
        ddk_module(
            name = "source_mca/" + name,
            out = name + ".ko",
            srcs = [root + directory + "/" + file for file in files],
            config = ":source_mca_config",
            kernel_build = "@kleaf//common:kernel_aarch64",
            includes = includes + [root + directory],
            deps = common + deps,
        )

    fg_root = root + "fg-nezha"
    ddk_config(
        name = "source_fg_class_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        kconfigs = [fg_root + "/Kconfig", root + "strategy-nezha/Kconfig"],
        defconfig = "@kleaf//crdroid:source-fg.config",
    )
    ddk_module(
        name = "source_mca/mca_strategy_fg_class",
        out = "mca_strategy_fg_class.ko",
        srcs = [fg_root + "/mca_strategy_fg_class.c", fg_root + "/strategy_fg_class.h"],
        config = ":source_fg_class_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        includes = [fg_root],
        deps = common,
    )
