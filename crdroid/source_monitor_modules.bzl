# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_config", "ddk_module")

def define_source_monitor_candidates():
    root = "drivers/xiaomi/source-candidates/mem-fault-events-nezha"
    ddk_config(
        name = "source_monitor_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        kconfigs = [root + "/Kconfig"],
        defconfig = "@kleaf//crdroid:source-monitor.config",
    )
    ddk_module(
        name = "source_monitor/mem_fault_events",
        out = "mem_fault_events.ko",
        srcs = [root + "/coordinator.c", root + "/mem_fault_events.h"],
        includes = [root],
        kernel_build = "@kleaf//common:kernel_aarch64",
        config = ":source_monitor_config",
        deps = [":soc_headers", "@kleaf//common:all_headers", ":drivers/misc/miev"],
    )
    mist = "drivers/xiaomi/source-candidates/mist-nezha"
    ddk_config(
        name = "source_mist_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        kconfigs = ["//" + mist + ":Kconfig"],
        defconfig = "@kleaf//crdroid:source-mist.config",
    )
    # Preserve the original clock, DCVS and PMU provider boundary.
    ddk_module(
        name = "source_monitor/mist",
        out = "mist.ko",
        srcs = ["//" + mist + ":" + name for name in [
            "mist_dflt.c", "mist_gflt.c", "mist_lc.c",
            "mist_dflt.h", "mist_gflt.h", "mist_lc.h", "mi_soc.h",
        ]],
        includes = [mist],
        kernel_build = "@kleaf//common:kernel_aarch64",
        config = ":source_mist_config",
        deps = [
            ":soc_headers", "@kleaf//common:all_headers",
            ":drivers/clk/qcom/clk-qcom",
            ":drivers/soc/qcom/dcvs/qcom-dcvs",
            ":drivers/soc/qcom/dcvs/qcom-pmu-lib",
        ],
    )

    debug = "drivers/xiaomi/source-candidates/debug-ext-nezha"
    ddk_config(
        name = "source_debug_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        kconfigs = [debug + "/Kconfig"],
        defconfig = "@kleaf//crdroid:source-debug.config",
    )
    ddk_module(
        name = "source_monitor/debug_ext",
        out = "debug_ext.ko",
        srcs = [debug + "/debug_ext.c", "drivers/soc/qcom/debug_symbol.h"],
        kernel_build = "@kleaf//common:kernel_aarch64",
        config = ":source_debug_config",
        deps = [
            ":soc_headers", "@kleaf//common:all_headers",
            ":drivers/dma-buf/heaps/qcom_dma_heaps",
            ":drivers/soc/qcom/debug_symbol",
        ],
    )
