# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_config", "ddk_module", "ddk_prebuilt_module")
load("@kleaf//crdroid:soc_candidates.bzl", "SOC_CANDIDATES")
load("@kleaf//crdroid:soc_candidate_original_providers.bzl", "SOC_CANDIDATE_ORIGINAL_PROVIDERS")
load("@kleaf//crdroid:soc_retained_helpers.bzl", "SOC_RETAINED_HELPERS")

def define_soc_candidates():
    ddk_config(
        name = "soc_candidate_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        defconfig = "@kleaf//crdroid:soc-candidates.config",
    )
    ddk_config(
        name = "soc_bwmon_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":soc_candidate_config", ":source_mist_config"],
    )
    for spec in SOC_CANDIDATE_ORIGINAL_PROVIDERS:
        stem = spec["out"].removesuffix(".ko")
        ddk_prebuilt_module(
            name = spec["name"],
            src = "@kleaf//crdroid:soc_candidate_original_modules/" + spec["out"],
            module_symvers = "@kleaf//crdroid:soc_candidate_original_modules/" + stem + ".symvers",
            modules_order = "@kleaf//crdroid:soc_candidate_original_modules/" + stem + ".order",
            config = ":nezha_config",
            kernel_build = "@kleaf//common:kernel_aarch64",
        )
    for spec in SOC_RETAINED_HELPERS:
        stem = spec["out"].removesuffix(".ko")
        ddk_prebuilt_module(
            name = spec["name"],
            src = "@kleaf//crdroid:soc_retained_helpers/" + spec["out"],
            module_symvers = "@kleaf//crdroid:soc_retained_helpers/" + stem + ".symvers",
            modules_order = "@kleaf//crdroid:soc_retained_helpers/" + stem + ".order",
            config = ":nezha_config",
            kernel_build = "@kleaf//common:kernel_aarch64",
        )
    for spec in SOC_CANDIDATES:
        overrides = {
            ":" + provider["source_target"]: ":" + provider["name"]
            for provider in SOC_RETAINED_HELPERS
            if "*" in provider["consumers"] or spec["out"] in provider["consumers"]
        }
        deps = [overrides.get(dep, dep) for dep in spec["deps"]]
        if spec["out"] == "bwmon.ko":
            deps.append(":source_monitor/mist")
        kwargs = {key: value for key, value in spec.items() if key not in ["deps", "includes"]}
        headers = [path for path in spec["srcs"] + spec.get("hdrs", []) if path.endswith(".h")]
        includes = spec.get("includes", []) + [path.rsplit("/", 1)[0] for path in headers if "/" in path]
        ddk_module(
            kernel_build = "@kleaf//common:kernel_aarch64",
            config = ":soc_bwmon_config" if spec["out"] == "bwmon.ko" else ":soc_candidate_config",
            deps = deps + [":soc_headers", "@kleaf//common:all_headers"],
            includes = list({path: True for path in includes}),
            **kwargs
        )
