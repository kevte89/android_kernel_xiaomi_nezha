# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_module", "ddk_prebuilt_module")
load("@kleaf//crdroid:official_modules.bzl", "OFFICIAL_MODULES")
load("@kleaf//crdroid:original_providers.bzl", "ORIGINAL_PROVIDERS")
load("@kleaf//crdroid:source_candidates.bzl", "SOURCE_CANDIDATE_MODULES")

def define_modules():
    for spec in ORIGINAL_PROVIDERS:
        stem = spec["out"].removesuffix(".ko")
        ddk_prebuilt_module(
            name = spec["name"],
            src = "@kleaf//crdroid:original_modules/" + spec["out"],
            module_symvers = "@kleaf//crdroid:original_modules/" + stem + ".symvers",
            modules_order = "@kleaf//crdroid:original_modules/" + stem + ".order",
            config = ":nezha_config",
            kernel_build = "@kleaf//common:kernel_aarch64",
        )
    for spec in OFFICIAL_MODULES + SOURCE_CANDIDATE_MODULES:
        kwargs = {key: value for key, value in spec.items() if key not in ["config", "deps", "includes"]}
        headers = [path for path in spec["srcs"] if path.endswith(".h")]
        includes = (spec.get("includes") or []) + [path.rsplit("/", 1)[0] for path in headers if "/" in path]
        ddk_module(
            kernel_build = "@kleaf//common:kernel_aarch64",
            config = ":nezha_config",
            deps = [":" + dep for dep in spec.get("deps", [])] + [":soc_headers", "@kleaf//common:all_headers"],
            includes = list({path: True for path in includes}),
            **kwargs
        )

