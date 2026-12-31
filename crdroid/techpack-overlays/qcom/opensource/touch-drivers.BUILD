# SPDX-License-Identifier: GPL-2.0-only
# Derived from pinned upstream Canoe recipes; unqualified Nezha candidates.
load('@kleaf//build/kernel/kleaf:kernel.bzl', 'ddk_headers', 'ddk_module')

package(default_visibility = ["//visibility:public"])

ddk_module(
    name = 'canoe_perf_synaptics_tcm2',
    srcs = ['synaptics_tcm2/syna_tcm2.c', 'synaptics_tcm2/syna_tcm2_cdev.c', 'synaptics_tcm2/tcm/synaptics_touchcom_core_v1.c', 'synaptics_tcm2/tcm/synaptics_touchcom_core_v2.c', 'synaptics_tcm2/tcm/synaptics_touchcom_func_base.c', 'synaptics_tcm2/tcm/synaptics_touchcom_func_touch.c', 'synaptics_tcm2/tcm/synaptics_touchcom_func_reflash.c', 'synaptics_tcm2/tcm/synaptics_touchcom_func_romboot.c', 'synaptics_tcm2/syna_tcm2_platform_spi.c', 'synaptics_tcm2/syna_tcm2_sysfs.c', 'synaptics_tcm2/syna_tcm2_testing.c', 'synaptics_tcm2/syna_xiaomi_driver.c', 'synaptics_tcm2/qts/qts_core.c', 'synaptics_tcm2/qts/qts_core.h', 'synaptics_tcm2/qts/qts_core_common.h'],
    out = 'synaptics_tcm2.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', '@nezha_soc//:drivers/virt/gunyah/gh_mem_notifier', '@nezha_soc//:drivers/virt/gunyah/gh_irq_lend', '@nezha_soc//:drivers/virt/gunyah/gh_rm_drv', '@nezha_soc//:drivers/soc/qcom/panel_event_notifier', '@nezha_soc//:drivers/misc/miev', 'canoe_perf_xiaomi_touch', ':touch_drivers_headers'],
    local_defines = ['TOUCH_DLKM_ENABLE', 'CONFIG_ARCH_CANOE', 'CONFIG_TOUCH_FOCALTECH', 'CONFIG_TOUCHSCREEN_FOCALTECH_3383', 'CONFIG_TOUCHSCREEN_FOCALTECH_TOUCH_3683', 'CONFIG_TOUCHSCREEN_FOCALTECH_3685G', 'CONFIG_MSM_TOUCH', 'CONFIG_TOUCHSCREEN_GOODIX_9615V', 'CONFIG_TOUCHSCREEN_GOODIX_BRL', 'CONFIG_TOUCHSCREEN_ATMEL_MXT', 'CONFIG_TOUCHSCREEN_ST', 'CONFIG_QTS_ENABLE', 'CONFIG_TOUCHSCREEN_DUMMY', 'CONFIG_TOUCHSCREEN_SYNAPTICS_TCM2', 'CONFIG_TOUCHSCREEN_SYNA_TCM2_REFLASH', 'CONFIG_TOUCHSCREEN_SYNA_TCM2_SYSFS', 'CONFIG_TOUCHSCREEN_SYNA_TCM2_TESTING', 'CONFIG_TOUCHSCREEN_NT38773', 'CONFIG_TOUCHSCREEN_XIAOMITOUCH', 'TOUCH_THP_SUPPORT', 'TOUCH_FOD_SUPPORT', 'CONFIG_TRUSTED_TOUCH'],
    includes = ['.'],
)

ddk_module(
    name = 'canoe_perf_xiaomi_touch',
    srcs = ['xiaomi/xiaomi_touch_knock_data.c', 'xiaomi/xiaomi_touch_core.c', 'xiaomi/xiaomi_touch_proc.c', 'xiaomi/xiaomi_touch_operations.c', 'xiaomi/xiaomi_touch_sys.c', 'xiaomi/xiaomi_touch_mode.c', 'xiaomi/xiaomi_touch_evdev.c', 'xiaomi/xiaomi_touch_device.c'],
    out = 'xiaomi_touch.ko',
    kernel_build = '@kleaf//common:kernel_aarch64',
    deps = ['@nezha_soc//:soc_headers', '@nezha_soc//:drivers/pinctrl/qcom/pinctrl-msm', '@nezha_soc//:drivers/virt/gunyah/gh_mem_notifier', '@nezha_soc//:drivers/virt/gunyah/gh_irq_lend', '@nezha_soc//:drivers/virt/gunyah/gh_rm_drv', '@nezha_soc//:drivers/soc/qcom/panel_event_notifier', '@nezha_soc//:drivers/misc/miev', ':touch_drivers_headers'],
    local_defines = ['TOUCH_DLKM_ENABLE', 'CONFIG_ARCH_CANOE', 'CONFIG_TOUCH_FOCALTECH', 'CONFIG_TOUCHSCREEN_FOCALTECH_3383', 'CONFIG_TOUCHSCREEN_FOCALTECH_TOUCH_3683', 'CONFIG_TOUCHSCREEN_FOCALTECH_3685G', 'CONFIG_MSM_TOUCH', 'CONFIG_TOUCHSCREEN_GOODIX_9615V', 'CONFIG_TOUCHSCREEN_GOODIX_BRL', 'CONFIG_TOUCHSCREEN_ATMEL_MXT', 'CONFIG_TOUCHSCREEN_ST', 'CONFIG_QTS_ENABLE', 'CONFIG_TOUCHSCREEN_DUMMY', 'CONFIG_TOUCHSCREEN_SYNAPTICS_TCM2', 'CONFIG_TOUCHSCREEN_SYNA_TCM2_REFLASH', 'CONFIG_TOUCHSCREEN_SYNA_TCM2_SYSFS', 'CONFIG_TOUCHSCREEN_SYNA_TCM2_TESTING', 'CONFIG_TOUCHSCREEN_NT38773', 'CONFIG_TOUCHSCREEN_XIAOMITOUCH', 'TOUCH_THP_SUPPORT', 'TOUCH_FOD_SUPPORT'],
    includes = ['.'],
)

ddk_headers(
    name = 'config_headers',
    hdrs = ['config/gki_arttouchconf.h', 'config/gki_bengaltouchconf.h', 'config/gki_blairtouchconf.h', 'config/gki_canoetouchconf.h', 'config/gki_choratouchconf.h', 'config/gki_crowtouchconf.h', 'config/gki_kalamatouchconf.h', 'config/gki_khajetouchconf.h', 'config/gki_konatouchconf.h', 'config/gki_lahainatouchconf.h', 'config/gki_malabartouchconf.h', 'config/gki_monacotouchconf.h', 'config/gki_parrottouchconf.h', 'config/gki_pineappletouchconf.h', 'config/gki_ravelintouchconf.h', 'config/gki_shikratouchconf.h', 'config/gki_suntouchconf.h', 'config/gki_trinkettouchconf.h', 'config/gki_viennatouchconf.h', 'config/gki_waipiotouchconf.h'],
    includes = ['config'],
)

ddk_headers(
    name = 'focaltech_3383_headers',
    hdrs = ['focaltech_3383/focaltech_common.h', 'focaltech_3383/focaltech_config.h', 'focaltech_3383/focaltech_core.h', 'focaltech_3383/focaltech_flash.h', 'focaltech_3383/focaltech_test/focaltech_test.h', 'focaltech_3383/focaltech_test/focaltech_test_ini.h', 'focaltech_3383/include/firmware/fw_sample.i', 'focaltech_3383/include/pramboot/FT5662_Pramboot_V1.3_20211109.i'],
)

ddk_headers(
    name = 'focaltech_3685g_headers',
    hdrs = ['focaltech_3685g/focaltech_common.h', 'focaltech_3685g/focaltech_config.h', 'focaltech_3685g/focaltech_core.h', 'focaltech_3685g/focaltech_flash.h', 'focaltech_3685g/focaltech_test/focaltech_test.h', 'focaltech_3685g/focaltech_test/focaltech_test_ini.h', 'focaltech_3685g/include/firmware/FT3685-FDK_V02_D01_20260212_app.i', 'focaltech_3685g/include/firmware/FT3685-FDK_V06_D01_20260212_app.i', 'focaltech_3685g/include/firmware/fw_sample.i'],
    includes = ['focaltech_3685g'],
)

ddk_headers(
    name = 'focaltech_headers',
    hdrs = ['focaltech_touch/focaltech_common.h', 'focaltech_touch/focaltech_config.h', 'focaltech_touch/focaltech_core.h', 'focaltech_touch/focaltech_flash.h'],
)

ddk_headers(
    name = 'focaltech_touch_3683_headers',
    hdrs = ['focaltech_touch_3683/focaltech_common.h', 'focaltech_touch_3683/focaltech_config.h', 'focaltech_touch_3683/focaltech_core.h', 'focaltech_touch_3683/focaltech_flash.h', 'focaltech_touch_3683/focaltech_test/focaltech_test.h', 'focaltech_touch_3683/focaltech_test/focaltech_test_ini.h', 'focaltech_touch_3683/include/firmware/fw_sample.i', 'focaltech_touch_3683/include/pramboot/FT5662_Pramboot_V1.3_20211109.i'],
    includes = ['focaltech_touch_3683'],
)

ddk_headers(
    name = 'glink_interface_ts_headers',
    hdrs = ['glink_interface_ts/glink_interface.h'],
    includes = ['glink_interface_ts'],
)

ddk_headers(
    name = 'goodix_9615v_headers',
    hdrs = ['goodix_9615v/goodix_brl_normalize_coeffi.h', 'goodix_9615v/goodix_ts_core.h', 'goodix_9615v/touch_trace.h'],
)

ddk_headers(
    name = 'goodix_ts2_headers',
    hdrs = ['goodix_berlin_driver2/goodix_ts_core.h', 'goodix_berlin_driver2/goodix_ts_replay_type.h'],
)

ddk_headers(
    name = 'goodix_ts_headers',
    hdrs = ['goodix_berlin_driver/goodix_ts_core.h'],
)

ddk_headers(
    name = 'gt9xx_headers',
    hdrs = ['gt9xx/gt9xx.h'],
)

ddk_headers(
    name = 'nt36xxx_headers',
    hdrs = ['nt36xxx/nt36xxx.h', 'nt36xxx/nt36xxx_mem_map.h', 'nt36xxx/nt36xxx_mp_ctrlram.h'],
)

ddk_headers(
    name = 'nt38773_touch_headers',
    hdrs = ['nt38773_touch/nt387xx.h', 'nt38773_touch/nt387xx_mem_map.h', 'nt38773_touch/nt387xx_selftest.h'],
)

ddk_headers(
    name = 'pt_headers',
    hdrs = ['pt/pt_core.h', 'pt/pt_platform.h', 'pt/pt_regs.h'],
)

ddk_headers(
    name = 'qts_headers',
    hdrs = ['qts/qts_core.h', 'qts/qts_core_common.h'],
)

ddk_headers(
    name = 'raydium_headers',
    hdrs = ['raydium/Config.h', 'raydium/chip_raydium/f303_ic_control.h', 'raydium/chip_raydium/f303_ic_reg.h', 'raydium/chip_raydium/f303_ic_test.h', 'raydium/chip_raydium/ic_drv_global.h', 'raydium/chip_raydium/ic_drv_interface.h', 'raydium/drv_interface.h', 'raydium/rad_fw_image_30.h', 'raydium/raydium_driver.h', 'raydium/raydium_selftest.h', 'raydium/tpselftest_30.h'],
)

ddk_headers(
    name = 'st_ts_headers',
    hdrs = ['st/fts.h', 'st/fts_lib/ftsCompensation.h', 'st/fts_lib/ftsCore.h', 'st/fts_lib/ftsError.h', 'st/fts_lib/ftsFlash.h', 'st/fts_lib/ftsFrame.h', 'st/fts_lib/ftsGesture.h', 'st/fts_lib/ftsHardware.h', 'st/fts_lib/ftsIO.h', 'st/fts_lib/ftsSoftware.h', 'st/fts_lib/ftsTest.h', 'st/fts_lib/ftsTime.h', 'st/fts_lib/ftsTool.h', 'st/fts_limits.h'],
)

ddk_headers(
    name = 'synaptics_tcm2_headers',
    hdrs = ['synaptics_tcm2/syna_tcm2.h', 'synaptics_tcm2/syna_tcm2_cdev.h', 'synaptics_tcm2/syna_tcm2_platform.h', 'synaptics_tcm2/syna_tcm2_runtime.h', 'synaptics_tcm2/syna_tcm2_testing.h', 'synaptics_tcm2/syna_tcm2_testing_limits.h', 'synaptics_tcm2/syna_xiaomi_driver.h', 'synaptics_tcm2/tcm/synaptics_touchcom_core_dev.h', 'synaptics_tcm2/tcm/synaptics_touchcom_func_base.h', 'synaptics_tcm2/tcm/synaptics_touchcom_func_base_flash.h', 'synaptics_tcm2/tcm/synaptics_touchcom_func_reflash.h', 'synaptics_tcm2/tcm/synaptics_touchcom_func_romboot.h', 'synaptics_tcm2/tcm/synaptics_touchcom_func_touch.h'],
    includes = ['synaptics_tcm2', 'synaptics_tcm2/tcm'],
)

ddk_headers(
    name = 'synaptics_tcm_headers',
    hdrs = ['synaptics_tcm/synaptics_tcm.h', 'synaptics_tcm/synaptics_tcm_core.h', 'synaptics_tcm/synaptics_tcm_testing.h'],
)

ddk_headers(
    name = 'touch_drivers_headers',
    hdrs = [':st_ts_headers', ':qts_headers', ':goodix_ts_headers', ':goodix_ts2_headers', ':nt36xxx_headers', ':focaltech_headers', ':synaptics_tcm_headers', ':synaptics_tcm2_headers', ':pt_headers', ':raydium_headers', ':config_headers', ':glink_interface_ts_headers', ':gt9xx_headers', ':uapi_headers', ':xiaomi_touch_headers', ':focaltech_touch_3683_headers', ':goodix_9615v_headers', ':focaltech_3383_headers', ':focaltech_3685g_headers', ':nt38773_touch_headers'],
)

ddk_headers(
    name = 'uapi_headers',
    hdrs = ['include/uapi/linux/synaptics_tcm2/syna_tcm2_cdev.h'],
    includes = ['include/uapi'],
)

ddk_headers(
    name = 'xiaomi_touch_headers',
    hdrs = ['xiaomi/xiaomi_touch.h', 'xiaomi/xiaomi_touch_type_common.h'],
    includes = ['xiaomi'],
)
