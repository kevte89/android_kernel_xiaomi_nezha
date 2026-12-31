# SPDX-License-Identifier: Apache-2.0
load("@kleaf//build/kernel/kleaf:kernel.bzl", "ddk_config", "ddk_module")

def define_source_usb_candidates():
    ddk_config(
        name = "source_usb_config",
        kernel_build = "@kleaf//common:kernel_aarch64",
        deps = [":nezha_config"],
        defconfig = "@kleaf//crdroid:source-usb.config",
    )
    common = [":soc_headers", "@kleaf//common:all_headers"]
    # These are the exports of the same original DWC3 provider retained in
    # the final payload, not a second USB controller or substitute callbacks.
    dwc3 = ":techpack_ref/drivers/usb/dwc3/dwc3-msm"
    gadget = "drivers/usb/gadget/function/"
    trace = "drivers/hwtracing/coresight/"
    for name, root, files, deps in [
        ("usb_f_qdss", gadget, ["f_qdss.c", "f_qdss.h", "u_qdss.c"],
         [dwc3, ":kernel/trace/qcom_ipc_logging"]),
        ("usb_f_gsi", gadget,
         ["f_gsi.c", "f_gsi.h", "ndis.h", "rndis.c", "rndis.h", "u_rndis.h"],
         [dwc3, ":kernel/trace/qcom_ipc_logging"]),
        ("coresight-tmc", trace,
         ["coresight-catu.h", "coresight-common.h", "coresight-byte-cntr.c",
          "coresight-byte-cntr.h", "coresight-etm-perf.h", "coresight-priv.h",
          "coresight-tmc-core.c", "coresight-tmc-etf.c", "coresight-tmc-etr.c",
          "coresight-tmc-usb.h", "coresight-tmc-usb.c", "coresight-tmc.h"],
         [":source_usb/usb_f_qdss", ":drivers/hwtracing/coresight/coresight-csr",
          ":drivers/hwtracing/coresight/coresight", ":drivers/iommu/qcom_iommu_util"]),
    ]:
        ddk_module(
            name = "source_usb/" + name,
            out = name + ".ko",
            srcs = [root + file for file in files],
            includes = [root.rstrip("/")],
            config = ":source_usb_config",
            kernel_build = "@kleaf//common:kernel_aarch64",
            deps = common + deps,
        )
