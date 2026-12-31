# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_config", "ddk_module", "ddk_prebuilt_module")
load("@kleaf//crdroid:soc_candidates.bzl", "SOC_CANDIDATES")
load("@kleaf//crdroid:soc_candidate_original_providers.bzl", "SOC_CANDIDATE_ORIGINAL_PROVIDERS")

def define_soc_candidates():
    ddk_config(
        name = "soc_candidate_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        defconfig = "@kleaf//crdroid:soc-candidates.config",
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
    for spec in SOC_CANDIDATES:
        kwargs = {key: value for key, value in spec.items() if key not in ["deps", "includes"]}
        headers = [path for path in spec["srcs"] + spec.get("hdrs", []) if path.endswith(".h")]
        includes = spec.get("includes", []) + [path.rsplit("/", 1)[0] for path in headers if "/" in path]
        ddk_module(
            kernel_build = "@kleaf//common:kernel_aarch64",
            config = ":soc_candidate_config",
            deps = spec["deps"] + [":soc_headers", "@kleaf//common:all_headers"],
            includes = list({path: True for path in includes}),
            **kwargs
        )
