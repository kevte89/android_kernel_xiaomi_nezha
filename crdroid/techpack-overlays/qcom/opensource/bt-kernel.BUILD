# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_headers(
    name = 'btfmcodec_headers',
    hdrs = ['btfmcodec/include/btfm_codec.h', 'btfmcodec/include/btfm_codec_btadv_interface.h', 'btfmcodec/include/btfm_codec_hw_interface.h', 'btfmcodec/include/btfm_codec_interface.h', 'btfmcodec/include/btfm_codec_pkt.h'],
    includes = ['btfmcodec/include'],
)

ddk_module(
    name = 'canoe_perf_bt_fm_swr',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['include/btpower.h', 'soundwire/btfm_swr.c', 'soundwire/btfm_swr.h', 'soundwire/btfm_swr_hw_interface.c', 'soundwire/btfm_swr_hw_interface.h', 'soundwire/btfm_swr_slave.c', 'soundwire/btfm_swr_slave.h'],
    out = 'bt_fm_swr.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/soc/qcom/qcom_aoss', '@nezha_soc//:drivers/slimbus/slimbus', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', ':canoe_perf_btpower', ':canoe_perf_btfmcodec', ':btfmcodec_headers', '@nezha_techpacks//qcom/opensource/audio-kernel:audio_headers', '@nezha_techpacks//qcom/opensource/audio-kernel:canoe_perf_swr_dlkm'],
    includes = ['include', '.'],
    local_defines = ['CONFIG_MSM_BT_POWER', 'CONFIG_I2C_RTC6226_QCA', 'CONFIG_SLIM_BTFM_CODEC', 'CONFIG_BTFM_CODEC', 'CONFIG_BTFM_SWR', 'CONFIG_FMD_ENABLE', 'CONFIG_SPI_CNSS_PROTO', 'CONFIG_THQSPI_PROTO', 'CONFIG_EXT_BUCK'],
    visibility = ['//visibility:public', '//:__pkg__'],
)

ddk_module(
    name = 'canoe_perf_btfm_slim_codec',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['include/btpower.h', 'slimbus/btfm_slim.c', 'slimbus/btfm_slim.h', 'slimbus/btfm_slim_hw_interface.c', 'slimbus/btfm_slim_hw_interface.h', 'slimbus/btfm_slim_slave.c', 'slimbus/btfm_slim_slave.h'],
    out = 'btfm_slim_codec.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/soc/qcom/qcom_aoss', '@nezha_soc//:drivers/slimbus/slimbus', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', ':canoe_perf_btpower', ':canoe_perf_btfmcodec', ':btfmcodec_headers'],
    includes = ['include', '.'],
    local_defines = ['CONFIG_MSM_BT_POWER', 'CONFIG_I2C_RTC6226_QCA', 'CONFIG_SLIM_BTFM_CODEC', 'CONFIG_BTFM_CODEC', 'CONFIG_BTFM_SWR', 'CONFIG_FMD_ENABLE', 'CONFIG_SPI_CNSS_PROTO', 'CONFIG_THQSPI_PROTO', 'CONFIG_EXT_BUCK'],
    visibility = ['//visibility:public', '//:__pkg__'],
)

ddk_module(
    name = 'canoe_perf_btfmcodec',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['btfmcodec/btfm_codec.c', 'btfmcodec/btfm_codec_btadv_interface.c', 'btfmcodec/btfm_codec_hw_interface.c', 'btfmcodec/btfm_codec_interface.c', 'include/btpower.h'],
    out = 'btfmcodec.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/soc/qcom/qcom_aoss', '@nezha_soc//:drivers/slimbus/slimbus', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', ':btfmcodec_headers'],
    includes = ['include', '.'],
    local_defines = ['CONFIG_MSM_BT_POWER', 'CONFIG_I2C_RTC6226_QCA', 'CONFIG_SLIM_BTFM_CODEC', 'CONFIG_BTFM_CODEC', 'CONFIG_BTFM_SWR', 'CONFIG_FMD_ENABLE', 'CONFIG_SPI_CNSS_PROTO', 'CONFIG_THQSPI_PROTO', 'CONFIG_EXT_BUCK'],
    visibility = ['//visibility:public', '//:__pkg__'],
)

ddk_module(
    name = 'canoe_perf_btpower',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['include/btpower.h', 'pwr/btpower.c'],
    out = 'btpower.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/soc/qcom/qcom_aoss', '@nezha_soc//:drivers/slimbus/slimbus', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', '@nezha_techpacks//qcom/opensource/wlan/platform:all-wlan-platform-headers', '@nezha_techpacks//qcom/opensource/wlan/platform:canoe_perf_cnss_utils'],
    includes = ['include', '.'],
    local_defines = ['CONFIG_MSM_BT_POWER', 'CONFIG_I2C_RTC6226_QCA', 'CONFIG_SLIM_BTFM_CODEC', 'CONFIG_BTFM_CODEC', 'CONFIG_BTFM_SWR', 'CONFIG_FMD_ENABLE', 'CONFIG_SPI_CNSS_PROTO', 'CONFIG_THQSPI_PROTO', 'CONFIG_EXT_BUCK'],
    visibility = ['//visibility:public', '//:__pkg__'],
)

ddk_module(
    name = 'canoe_perf_radio-i2c-rtc6226-qca',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['include/btpower.h', 'rtc6226/radio-rtc6226-common.c', 'rtc6226/radio-rtc6226-i2c.c', 'rtc6226/radio-rtc6226.h'],
    out = 'radio-i2c-rtc6226-qca.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/soc/qcom/qcom_aoss', '@nezha_soc//:drivers/slimbus/slimbus', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm'],
    includes = ['include', '.'],
    local_defines = ['CONFIG_MSM_BT_POWER', 'CONFIG_I2C_RTC6226_QCA', 'CONFIG_SLIM_BTFM_CODEC', 'CONFIG_BTFM_CODEC', 'CONFIG_BTFM_SWR', 'CONFIG_FMD_ENABLE', 'CONFIG_SPI_CNSS_PROTO', 'CONFIG_THQSPI_PROTO', 'CONFIG_EXT_BUCK'],
    visibility = ['//visibility:public', '//:__pkg__'],
)

ddk_module(
    name = 'canoe_perf_spi_cnss_proto',
    kernel_build = '@kleaf//common:kernel_aarch64',
    srcs = ['include/btpower.h', 'spi/spi_cnss_proto.c', 'spi/spi_cnss_proto.h'],
    out = 'spi_cnss_proto.ko',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/remoteproc/rproc_qcom_common', '@nezha_soc//:kernel/trace/qcom_ipc_logging', '@nezha_soc//:drivers/soc/qcom/qcom_aoss', '@nezha_soc//:drivers/slimbus/slimbus', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', ':spi_cnss_headers'],
    includes = ['include', '.'],
    local_defines = ['CONFIG_MSM_BT_POWER', 'CONFIG_I2C_RTC6226_QCA', 'CONFIG_SLIM_BTFM_CODEC', 'CONFIG_BTFM_CODEC', 'CONFIG_BTFM_SWR', 'CONFIG_FMD_ENABLE', 'CONFIG_SPI_CNSS_PROTO', 'CONFIG_THQSPI_PROTO', 'CONFIG_EXT_BUCK'],
    visibility = ['//visibility:public', '//:__pkg__'],
)

ddk_headers(
    name = 'spi_cnss_headers',
    hdrs = ['spi/include/spi-cnss-trace.h', 'spi/include/spi_cnss.h'],
    includes = ['spi/include'],
)
