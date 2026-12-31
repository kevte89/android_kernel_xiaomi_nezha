# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_config", "ddk_module", "ddk_prebuilt_module")

def define_source_ffu_candidate():
    root = "drivers/mi_ufs/source-candidates/ffu-nezha"
    ddk_prebuilt_module(
        name = "source_ffu_ref/ufs-qcom",
        kernel_build = "@kleaf//common:kernel_aarch64",
        config = ":nezha_config",
        src = "@kleaf//crdroid:source_ffu_original_modules/ufs-qcom.ko",
        module_symvers = "@kleaf//crdroid:source_ffu_original_modules/ufs-qcom.symvers",
        modules_order = "@kleaf//crdroid:source_ffu_original_modules/ufs-qcom.order",
    )
    ddk_config(
        name = "source_ffu_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        kconfigs = [root + "/Kconfig"],
        defconfig = "@kleaf//crdroid:source-ffu.config",
    )
    payloads = ['HYNIX_V8_X104.bin', 'HYNIX_V8_X0B0.bin', 'HYNIX_V8_X004.bin', 'SAMSUNG_SAVONA_V8_256_512_3300.bin', 'SAMSUNG_SAVONA_V8_1024_3300.bin', 'SAMSUNG_SAVONA_V8_256_512_3200.bin', 'SAMSUNG_SAVONA_V8_1024_3200.bin', 'SAMSUNG_V8_256_512_1200.bin', 'SAMSUNG_V8_1024_1200.bin', 'MICRON_4_1_256_512_0202.bin', 'YMTC_UFS41_0309.bin']
    native.genrule(
        name = "source_ffu/payload_assembly",
        srcs = [root + "/nezha_ffu_payloads.S"] + [root + "/firmware/" + name for name in payloads],
        outs = ["source_ffu/generated/nezha_ffu_payloads.S"],
        # kernel_aarch64 invokes Kbuild from common/, one level below execroot.
        cmd = "sed " + " ".join([
            "-e 's|\"" + name + "\"|\"../$(location " + root + "/firmware/" + name + ")\"|g'"
            for name in payloads
        ]) + " $(location " + root + "/nezha_ffu_payloads.S) > $@",
    )
    ddk_module(
        name = "source_ffu/ufs_ffu",
        out = "ufs_ffu.ko",
        srcs = [root + "/" + name for name in [
            "ufs_ffu_main.c", "nezha_ffu_table.h",
        ]] + [":source_ffu/payload_assembly"],
        hdrs = [root + "/firmware/" + name for name in payloads],
        includes = [root],
        kernel_build = "@kleaf//common:kernel_aarch64",
        config = ":source_ffu_config",
        deps = [":soc_headers", "@kleaf//common:all_headers",
                ":source_ffu_ref/ufs-qcom", ":drivers/power/reset/qcom-reboot-reason"],
    )
