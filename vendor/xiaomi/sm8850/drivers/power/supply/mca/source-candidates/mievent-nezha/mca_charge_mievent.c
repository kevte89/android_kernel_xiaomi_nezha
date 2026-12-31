// SPDX-License-Identifier: GPL-2.0
/*
 * mca_charge_mievent->c
 *
 * mca charger mievent driver
 *
 * Copyright (c) 2024-2024 Xiaomi Technologies Co., Ltd.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 */

#include "include/mca/common/mca_charge_mievent.h"
#include <mca/common/mca_log.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/limits.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <mca/common/mca_event.h>

#if !IS_ENABLED(CONFIG_MIEV)
#error "Nezha MCA reporting requires the real MIEV backend"
#endif
#include <miev/mievent.h>

#ifndef MCA_LOG_TAG
#define MCA_LOG_TAG "mca_charge_mievent"
#endif

static const struct charge_mievent_info g_charge_mievent_info[] = {
	[CHARGE_DFX_PD_AUTH_FAILED] = {
		.event_code = MIEVENT_CODE_PD_AUTH_FAILED,
		.event_type = "chgErrInfo",
		.event_describe = "PdAuthFail",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_PD_AUTH_FAILED,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "adapterId" },
	},
	[CHARGE_DFX_CP_OPEN_FAILED] = {
		.event_code = MIEVENT_CODE_CP_OPEN_FAILED,
		.event_type = "chgErrInfo",
		.event_describe = "CpEnFail",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_CP_OPEN_FAILED,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "cpId" },
	},
	[CHARGE_DFX_NOT_STANDARD_ADAPTER] = {
		.event_code = MIEVENT_CODE_NON_STANDARD_ADAPTER,
		.event_type = "chgErrInfo",
		.event_describe = "NoneStandartChg",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NOT_STANDARD_ADAPTER,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_RP_SHORT_VBUS_DETECTED] = {
		.event_code = MIEVENT_CODE_RP_SHORT_VBUS_DETECTED,
		.event_type = "chgErrInfo",
		.event_describe = "CorrosionDischarge",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_RP_SHORT_VBUS_DETECTED,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_LPD_DETECTED] = {
		.event_code = MIEVENT_CODE_LPD_DETECTED,
		.event_type = "chgErrInfo",
		.event_describe = "LpdDetected",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_LPD_DETECTED,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "lpdFlag" },
	},
	[CHARGE_DFX_CP_VBUS_OVP] = {
		.event_code = MIEVENT_CODE_CP_VBUS_OVP,
		.event_type = "chgErrInfo",
		.event_describe = "CpVbusOvp",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_CP_VBUS_OVP,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_CP_IBUS_OCP] = {
		.event_code = MIEVENT_CODE_CP_IBUS_OCP,
		.event_type = "chgErrInfo",
		.event_describe = "CpIbusOcp",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_CP_IBUS_OCP,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_CP_VBAT_OVP] = {
		.event_code = MIEVENT_CODE_CP_VBAT_OVP,
		.event_type = "chgErrInfo",
		.event_describe = "CpVbatOvp",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_CP_VBAT_OVP,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 2,
		.para_name = { "vbat", "vbatMax" },
	},
	[CHARGE_DFX_CP_IBAT_OCP] = {
		.event_code = MIEVENT_CODE_CP_IBAT_OCP,
		.event_type = "chgErrInfo",
		.event_describe = "CpIbatOcp",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_CP_IBAT_OCP,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_CP_VAC_OVP] = {
		.event_code = MIEVENT_CODE_CP_VAC_OVP,
		.event_type = "chgErrInfo",
		.event_describe = "CpVacOvp",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_CP_VAC_OVP,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_ANTI_BURN_TRIGGERED] = {
		.event_code = MIEVENT_CODE_ANTI_BURN_TRIGGERED,
		.event_type = "chgStatInfo",
		.event_describe = "AntiBurnTirg",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_ANTI_BURN_TRIGGERED,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "tconn" },
	},
	[CHARGE_DFX_NEZHA_CHG_BROKEN] = {
		.event_code = MIEVENT_CODE_NEZHA_CHG_BROKEN,
		.event_type = "chgErrInfo",
		.event_describe = "ChgBroken",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_CHG_BROKEN,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_SOC_NOT_FULL] = {
		.event_code = MIEVENT_CODE_SOC_NOT_FULL,
		.event_type = "chgErrInfo",
		.event_describe = "SocNotFull",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_SOC_NOT_FULL,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 3,
		.para_name = { "vbat", "soc", "rsoc" },
	},
	[CHARGE_DFX_SMART_ENDURANCE_TRIGGERED] = {
		.event_code = MIEVENT_CODE_SMART_ENDURANCE_TRIGGERED,
		.event_type = "chgStatInfo",
		.event_describe = "SmartEnduraTrig",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_SMART_ENDURANCE_TRIGGERED,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "soc" },
	},
	[CHARGE_DFX_SMART_NAVIGATION_TRIGGERED] = {
		.event_code = MIEVENT_CODE_SMART_NAVIGATION_TRIGGERED,
		.event_type = "chgStatInfo",
		.event_describe = "SmartNaviTrig",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_SMART_NAVIGATION_TRIGGERED,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "soc" },
	},
	[CHARGE_DFX_NEZHA_SMART_BYPASS_ACTIVE] = {
		.event_code = MIEVENT_CODE_NEZHA_SMART_BYPASS_ACTIVE,
		.event_type = "chgStatInfo",
		.event_describe = "SmartBypassActive",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_SMART_BYPASS_ACTIVE,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 3,
		.para_name = { "scene", "curr_lmt", "board_temp" },
	},
	[CHARGE_DFX_NEZHA_SOC_LIMIT_ACTIVE] = {
		.event_code = MIEVENT_CODE_NEZHA_SOC_LIMIT_ACTIVE,
		.event_type = "chgStatInfo",
		.event_describe = "SocLimitActive",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_SOC_LIMIT_ACTIVE,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 3,
		.para_name = { "strategy", "soc_limit", "soc" },
	},
	[CHARGE_DFX_NEZHA_ISP_LEVEL_ONE] = {
		.event_code = MIEVENT_CODE_NEZHA_ISP_LEVEL_ONE,
		.event_type = "chgStatInfo",
		.event_describe = "IspLevelOne",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_ISP_LEVEL_ONE,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "ispLevel" },
	},
	[CHARGE_DFX_NEZHA_ISP_LEVEL_TWO] = {
		.event_code = MIEVENT_CODE_NEZHA_ISP_LEVEL_TWO,
		.event_type = "chgStatInfo",
		.event_describe = "IspLevelTwo",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_ISP_LEVEL_TWO,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "ispLevel" },
	},
	[CHARGE_DFX_NEZHA_ISP_LEVEL_THREE] = {
		.event_code = MIEVENT_CODE_NEZHA_ISP_LEVEL_THREE,
		.event_type = "chgErrInfo",
		.event_describe = "IspLevelThree",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_ISP_LEVEL_THREE,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "ispLevel" },
	},
	[CHARGE_DFX_NEZHA_CSD_FLAG] = {
		.event_code = MIEVENT_CODE_NEZHA_CSD_FLAG,
		.event_type = "chgErrInfo",
		.event_describe = "csdFlag",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_CSD_FLAG,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "csdFlag" },
	},
	[CHARGE_DFX_NEZHA_VBAT_OV_SECURE_CURR] = {
		.event_code = MIEVENT_CODE_NEZHA_VBAT_OV_SECURE_CURR,
		.event_type = "chgStatInfo",
		.event_describe = "VbatOvSecureCurr",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_VBAT_OV_SECURE_CURR,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 1,
		.para_name = { "cycleCount" },
	},
	[CHARGE_DFX_NEZHA_SOC_JUMP] = {
		.event_code = MIEVENT_CODE_NEZHA_SOC_JUMP,
		.event_type = "chgErrInfo",
		.event_describe = "socJump",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_SOC_JUMP,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 10,
		.para_name = { "preUIsoc", "preRsoc", "uisoc", "rsoc", "temp", "vbat", "online", "current", "fcc", "qmax" },
	},
	[CHARGE_DFX_NEZHA_VBAT_MEAN_SHUTDOWN] = {
		.event_code = MIEVENT_CODE_NEZHA_VBAT_MEAN_SHUTDOWN,
		.event_type = "chgStatInfo",
		.event_describe = "vbatMeanShutdown",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_VBAT_MEAN_SHUTDOWN,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 3,
		.para_name = { "vbat_mean", "current", "temp" },
	},
	[CHARGE_DFX_BATTERY_MISSING] = {
		.event_code = MIEVENT_CODE_BATTERY_MISSING,
		.event_type = "chgErrInfo",
		.event_describe = "BattLinkerAbsent",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_BATTERY_MISSING,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_CP_TDIE_HOT] = {
		.event_code = MIEVENT_CODE_CP_TDIE_HOT,
		.event_type = "chgStatInfo",
		.event_describe = "CpTdieHot",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_CP_TDIE_HOT,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 2,
		.para_name = { "masterTdie", "slaveTdie" },
	},
	[CHARGE_DFX_VBUS_UVLO] = {
		.event_code = MIEVENT_CODE_VBUS_UVLO,
		.event_type = "chgErrInfo",
		.event_describe = "VbusUvlo",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_VBUS_UVLO,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 3,
		.para_name = { "vbat", "vbus", "aicl" },
	},
	[CHARGE_DFX_LOW_TEMP_DISCHARGING] = {
		.event_code = MIEVENT_CODE_LOW_TEMP_DISCHARGING,
		.event_type = "chgErrInfo",
		.event_describe = "NotChgInLowTemp",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_LOW_TEMP_DISCHARGING,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "tbat" },
	},
	[CHARGE_DFX_HIGH_TEMP_DISCHARGING] = {
		.event_code = MIEVENT_CODE_HIGH_TEMP_DISCHARGING,
		.event_type = "chgErrInfo",
		.event_describe = "NotChgInHighTemp",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_HIGH_TEMP_DISCHARGING,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "tbat" },
	},
	[CHARGE_DFX_DUAL_BATTERY_MISSING] = {
		.event_code = MIEVENT_CODE_DUAL_BATTERY_MISSING,
		.event_type = "chgErrInfo",
		.event_describe = "DualBattLinkerAbsent",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_DUAL_BATTERY_MISSING,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "status" },
	},
	[CHARGE_DFX_SMART_ENDURANCE_SOC_ERR] = {
		.event_code = MIEVENT_CODE_SMART_ENDURANCE_SOC_ERR,
		.event_type = "chgErrInfo",
		.event_describe = "SmartEnduraSocErr",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_SMART_ENDURANCE_SOC_ERR,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "soc" },
	},
	[CHARGE_DFX_SMART_NAVIGATION_SOC_ERR] = {
		.event_code = MIEVENT_CODE_SMART_NAVIGATION_SOC_ERR,
		.event_type = "chgErrInfo",
		.event_describe = "SmartNaviSocErr",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_SMART_NAVIGATION_SOC_ERR,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "soc" },
	},
	[CHARGE_DFX_BATTERY_AUTH_FAIL] = {
		.event_code = MIEVENT_CODE_BATTERY_AUTH_FAIL,
		.event_type = "chgErrInfo",
		.event_describe = "BattAuthFail",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_BATTERY_AUTH_FAIL,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_DUAL_BATTERY_AUTH_FAIL] = {
		.event_code = MIEVENT_CODE_DUAL_BATTERY_AUTH_FAIL,
		.event_type = "chgErrInfo",
		.event_describe = "ChgBattAuthFail",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_DUAL_BATTERY_AUTH_FAIL,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "status" },
	},
	[CHARGE_DFX_ANTIBURN_ERR] = {
		.event_code = MIEVENT_CODE_ANTIBURN_ERR,
		.event_type = "chgErrInfo",
		.event_describe = "AntiFail",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_ANTIBURN_ERR,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_NEZHA_SOFT_CID_TRIGGER] = {
		.event_code = MIEVENT_CODE_NEZHA_SOFT_CID_TRIGGER,
		.event_type = "chgStatInfo",
		.event_describe = "SoftCidTrigger",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_SOFT_CID_TRIGGER,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_NEZHA_BATTERY_OVER_VOLTAGE] = {
		.event_code = MIEVENT_CODE_NEZHA_BATTERY_OVER_VOLTAGE,
		.event_type = "chgErrInfo",
		.event_describe = "BatteryOverVoltage",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_BATTERY_OVER_VOLTAGE,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 7,
		.para_name = { "targetVoltage", "vbat", "cycleCnt", "chgMode", "vacc", "inParallelChg", "cpVbatOvpValue" },
	},
	[CHARGE_DFX_WLS_FASTCHG_FAIL] = {
		.event_code = MIEVENT_CODE_WLS_FASTCHG_FAIL,
		.event_type = "chgErrInfo",
		.event_describe = "WlsFastChgFail",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_WLS_FASTCHG_FAIL,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_WLS_FOD_LOW_POWER] = {
		.event_code = MIEVENT_CODE_WLS_FOD_LOW_POWER,
		.event_type = "chgErrInfo",
		.event_describe = "WlsQLow",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_WLS_FOD_LOW_POWER,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 2,
		.para_name = { "chgQbase", "chgQreal" },
	},
	[CHARGE_DFX_WLS_RX_OTP] = {
		.event_code = MIEVENT_CODE_WLS_RX_OTP,
		.event_type = "chgErrInfo",
		.event_describe = "WlsRxOTP",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_WLS_RX_OTP,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "chgRxtemp" },
	},
	[CHARGE_DFX_WLS_RX_OVP] = {
		.event_code = MIEVENT_CODE_WLS_RX_OVP,
		.event_type = "chgErrInfo",
		.event_describe = "WlsRxOVP",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_WLS_RX_OVP,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_WLS_RX_OCP] = {
		.event_code = MIEVENT_CODE_WLS_RX_OCP,
		.event_type = "chgErrInfo",
		.event_describe = "WlsRxOCP",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_WLS_RX_OCP,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_WLS_TRX_FOD] = {
		.event_code = MIEVENT_CODE_WLS_TRX_FOD,
		.event_type = "chgErrInfo",
		.event_describe = "WlsTrxFod",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_WLS_TRX_FOD,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_WLS_TRX_OCP] = {
		.event_code = MIEVENT_CODE_WLS_TRX_OCP,
		.event_type = "chgErrInfo",
		.event_describe = "WlsTrxOCP",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_WLS_TRX_OCP,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_WLS_TRX_UVLO] = {
		.event_code = MIEVENT_CODE_WLS_TRX_UVLO,
		.event_type = "chgErrInfo",
		.event_describe = "WlsTrxUVLO",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_WLS_TRX_UVLO,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_WLS_TRX_IIC_ERR] = {
		.event_code = MIEVENT_CODE_WLS_TRX_IIC_ERR,
		.event_type = "chgErrInfo",
		.event_describe = "WlsTrxI2cErr",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_WLS_TRX_IIC_ERR,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_WLS_RX_IIC_ERR] = {
		.event_code = MIEVENT_CODE_WLS_RX_IIC_ERR,
		.event_type = "chgErrInfo",
		.event_describe = "WlsRxI2cErr",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_WLS_RX_IIC_ERR,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_LOAD_SWITCH_I2C_ERR] = {
		.event_code = MIEVENT_CODE_LOAD_SWITCH_I2C_ERR,
		.event_type = "chgErrInfo",
		.event_describe = "LoadSwitchI2cErr",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_LOAD_SWITCH_I2C_ERR,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
	[CHARGE_DFX_WLS_FW_UPGRADE_FAIL] = {
		.event_code = MIEVENT_CODE_WLS_FW_UPGRADE_FAIL,
		.event_type = "chgErrInfo",
		.event_describe = "WlsFwUpgradeErr",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_WLS_FW_UPGRADE_FAIL,
		.data_type = MIEVENT_DATA_TYPE_STRING,
		.data_count = 1,
		.para_name = { "errReason" },
	},
	[CHARGE_DFX_CHARGE_SLOWLY] = {
		.event_code = MIEVENT_CODE_CHARGE_SLOWLY,
		.event_type = "chgStatInfo",
		.event_describe = "ChargeSlowly",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_CHARGE_SLOWLY,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 5,
		.para_name = { "maxPower", "initialRm", "endRm", "initialSoc", "endSoc" },
	},
	[CHARGE_DFX_NON_STANDARD_CHARGER] = {
		.event_code = MIEVENT_CODE_NON_STANDARD_CHARGER,
		.event_type = "chgStatInfo",
		.event_describe = "NonStandardCharger",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NON_STANDARD_CHARGER,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "chgType" },
	},
	[CHARGE_DFX_BATTERY_OCD] = {
		.event_code = MIEVENT_CODE_BATTERY_OCD,
		.event_type = "chgErrInfo",
		.event_describe = "BatteryOcd",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_BATTERY_OCD,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 13,
		.para_name = { "ocdCount", "ocdLastCycle", "hocdCount", "hocdLastCycle", "uiSoc", "voltage", "temp", "LastOcdVoltage", "LastOcdCurrent", "LastOcdTemp", "LastHocdVoltage", "LastHocdCurrent", "LastHocdTemp" },
	},
	[CHARGE_DFX_BATTERY_CUV] = {
		.event_code = MIEVENT_CODE_BATTERY_CUV,
		.event_type = "chgErrInfo",
		.event_describe = "BatteryCuv",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_BATTERY_CUV,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 13,
		.para_name = { "cuvCount", "cuvLastCycle", "hcuvCount", "hcuvLastCycle", "uiSoc", "voltage", "temp", "LastCuvVoltage", "LastCuvCurrent", "LastCuvTemp", "LastHcuvVoltage", "LastHcuvCurrent", "LastHcuvTemp" },
	},
	[CHARGE_DFX_BATTERY_HSCD] = {
		.event_code = MIEVENT_CODE_BATTERY_HSCD,
		.event_type = "chgErrInfo",
		.event_describe = "BatteryScd",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_BATTERY_HSCD,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 5,
		.para_name = { "hscdCount", "hscdLastCycle", "LastHscdVoltage", "LastHscdCurrent", "LastHscdTemp" },
	},
	[CHARGE_DFX_NEZHA_BATTERY_COV] = {
		.event_code = MIEVENT_CODE_NEZHA_BATTERY_COV,
		.event_type = "chgErrInfo",
		.event_describe = "BatteryCov",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_BATTERY_COV,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 8,
		.para_name = { "covCount", "covLastCycle", "hcovCount", "hcovLastCycle", "uiSoc", "voltage", "current", "temp" },
	},
	[CHARGE_DFX_NEZHA_BATTERY_OCC] = {
		.event_code = MIEVENT_CODE_NEZHA_BATTERY_OCC,
		.event_type = "chgErrInfo",
		.event_describe = "BatteryOcc",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_BATTERY_OCC,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 8,
		.para_name = { "occCount", "occLastCycle", "hoccCount", "hoccLastCycle", "uiSoc", "voltage", "current", "temp" },
	},
	[CHARGE_DFX_NEZHA_SECURITY_LEVEL] = {
		.event_code = MIEVENT_CODE_NEZHA_SECURITY_LEVEL,
		.event_type = "chgStatInfo",
		.event_describe = "securityLevel",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_SECURITY_LEVEL,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 4,
		.para_name = { "Level", "controlSoc", "controlFv", "controlFcc" },
	},
	[CHARGE_DFX_NEZHA_BATT_CAPACITY_ERR] = {
		.event_code = MIEVENT_CODE_NEZHA_BATT_CAPACITY_ERR,
		.event_type = "chgErrInfo",
		.event_describe = "BattCapacityErr",
		.upload_type = MIEVENT_UPLOAD_TYPE_PLUG,
		.type_index = PLUG_TYPE_NEZHA_BATT_CAPACITY_ERR,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 8,
		.para_name = { "rsoc", "uiSoc", "vbat", "temp", "rm", "lastRm", "fcc", "lastFcc" },
	},
	[CHARGE_DFX_BATTERY_CYCLECOUNT] = {
		.event_code = MIEVENT_CODE_BATTERY_CYCLECOUNT,
		.event_type = "chgStatInfo",
		.event_describe = "chgBattCycle",
		.upload_type = MIEVENT_UPLOAD_TYPE_TIME,
		.type_index = TIME_TYPE_BATTERY_CYCLECOUNT,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "cycleCnt" },
	},
	[CHARGE_DFX_FG_IIC_ERR] = {
		.event_code = MIEVENT_CODE_FG_IIC_ERR,
		.event_type = "chgErrInfo",
		.event_describe = "FgI2cErr",
		.upload_type = MIEVENT_UPLOAD_TYPE_TIME,
		.type_index = TIME_TYPE_FG_IIC_ERR,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 1,
		.para_name = { "soc" },
	},
	[CHARGE_DFX_CP_ABSENT] = {
		.event_code = MIEVENT_CODE_CP_ABSENT,
		.event_type = "chgErrInfo",
		.event_describe = "CpI2cErr",
		.upload_type = MIEVENT_UPLOAD_TYPE_TIME,
		.type_index = TIME_TYPE_CP_ABSENT,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 2,
		.para_name = { "masterOk", "slaveOk" },
	},
	[CHARGE_DFX_VBATT_SOC_NOT_MATCH] = {
		.event_code = MIEVENT_CODE_VBATT_SOC_NOT_MATCH,
		.event_type = "chgErrInfo",
		.event_describe = "VbatSocNotMatch",
		.upload_type = MIEVENT_UPLOAD_TYPE_TIME,
		.type_index = TIME_TYPE_VBATT_SOC_NOT_MATCH,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 3,
		.para_name = { "vbat", "soc", "cycleCnt" },
	},
	[CHARGE_DFX_BATTERY_TEMP_HOT] = {
		.event_code = MIEVENT_CODE_BATTERY_TEMP_HOT,
		.event_type = "chgStatInfo",
		.event_describe = "TbatHot",
		.upload_type = MIEVENT_UPLOAD_TYPE_TIME,
		.type_index = TIME_TYPE_BATTERY_TEMP_HOT,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 4,
		.para_name = { "tbat", "tbatMax", "isCharging", "tboard" },
	},
	[CHARGE_DFX_BATTERY_TEMP_COLD] = {
		.event_code = MIEVENT_CODE_BATTERY_TEMP_COLD,
		.event_type = "chgStatInfo",
		.event_describe = "TbatCold",
		.upload_type = MIEVENT_UPLOAD_TYPE_TIME,
		.type_index = TIME_TYPE_BATTERY_TEMP_COLD,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 4,
		.para_name = { "tbat", "tbatMin", "isCharging", "tboard" },
	},
	[CHARGE_DFX_BATTERY_VOLTAGE_DIFFER] = {
		.event_code = MIEVENT_CODE_BATTERY_VOLTAGE_DIFFER,
		.event_type = "chgErrInfo",
		.event_describe = "DualVbatDiff",
		.upload_type = MIEVENT_UPLOAD_TYPE_TIME,
		.type_index = TIME_TYPE_BATTERY_VOLTAGE_DIFFER,
		.data_type = MIEVENT_DATA_TYPE_INT,
		.data_count = 2,
		.para_name = { "chgBaseBattVol", "chgFlipBattVol" },
	},
	[CHARGE_DFX_WLS_MAGNETIC_CASE_ATTACH] = {
		.event_code = MIEVENT_CODE_WLS_MAGNETIC_CASE_ATTACH,
		.event_type = "chgStatInfo",
		.event_describe = "WlsMagCaseAttach",
		.upload_type = MIEVENT_UPLOAD_TYPE_TIME,
		.type_index = TIME_TYPE_WLS_MAGNETIC_CASE_ATTACH,
		.data_type = MIEVENT_DATA_TYPE_NULL,
		.data_count = 0,
		.para_name = {  },
	},
};

static struct mievent_upload_type_plug g_upload_type_plug_info[PLUG_TYPE_MAX_NUM] = {
	[PLUG_TYPE_PD_AUTH_FAILED] = { 1, 0 },
	[PLUG_TYPE_CP_OPEN_FAILED] = { 3, 0 },
	[PLUG_TYPE_NOT_STANDARD_ADAPTER] = { 1, 0 },
	[PLUG_TYPE_RP_SHORT_VBUS_DETECTED] = { 1, 0 },
	[PLUG_TYPE_LPD_DETECTED] = { 1, 0 },
	[PLUG_TYPE_CP_VBUS_OVP] = { 3, 0 },
	[PLUG_TYPE_CP_IBUS_OCP] = { 3, 0 },
	[PLUG_TYPE_CP_VBAT_OVP] = { 3, 0 },
	[PLUG_TYPE_CP_IBAT_OCP] = { 3, 0 },
	[PLUG_TYPE_CP_VAC_OVP] = { 3, 0 },
	[PLUG_TYPE_ANTI_BURN_TRIGGERED] = { 1, 0 },
	[PLUG_TYPE_NEZHA_CHG_BROKEN] = { 1, 0 },
	[PLUG_TYPE_SOC_NOT_FULL] = { 1, 0 },
	[PLUG_TYPE_SMART_ENDURANCE_TRIGGERED] = { 1, 0 },
	[PLUG_TYPE_SMART_NAVIGATION_TRIGGERED] = { 1, 0 },
	[PLUG_TYPE_NEZHA_SMART_BYPASS_ACTIVE] = { 1, 0 },
	[PLUG_TYPE_NEZHA_SOC_LIMIT_ACTIVE] = { 1, 0 },
	[PLUG_TYPE_NEZHA_ISP_LEVEL_ONE] = { 1, 0 },
	[PLUG_TYPE_NEZHA_ISP_LEVEL_TWO] = { 1, 0 },
	[PLUG_TYPE_NEZHA_ISP_LEVEL_THREE] = { 1, 0 },
	[PLUG_TYPE_NEZHA_CSD_FLAG] = { 1, 0 },
	[PLUG_TYPE_NEZHA_VBAT_OV_SECURE_CURR] = { 1, 0 },
	[PLUG_TYPE_NEZHA_SOC_JUMP] = { 1, 0 },
	[PLUG_TYPE_NEZHA_VBAT_MEAN_SHUTDOWN] = { 1, 0 },
	[PLUG_TYPE_BATTERY_MISSING] = { 1, 0 },
	[PLUG_TYPE_CP_TDIE_HOT] = { 1, 0 },
	[PLUG_TYPE_VBUS_UVLO] = { 1, 0 },
	[PLUG_TYPE_LOW_TEMP_DISCHARGING] = { 3, 0 },
	[PLUG_TYPE_HIGH_TEMP_DISCHARGING] = { 3, 0 },
	[PLUG_TYPE_DUAL_BATTERY_MISSING] = { 1, 0 },
	[PLUG_TYPE_SMART_ENDURANCE_SOC_ERR] = { 1, 0 },
	[PLUG_TYPE_SMART_NAVIGATION_SOC_ERR] = { 1, 0 },
	[PLUG_TYPE_BATTERY_AUTH_FAIL] = { 1, 0 },
	[PLUG_TYPE_DUAL_BATTERY_AUTH_FAIL] = { 1, 0 },
	[PLUG_TYPE_ANTIBURN_ERR] = { 3, 0 },
	[PLUG_TYPE_NEZHA_SOFT_CID_TRIGGER] = { 1, 0 },
	[PLUG_TYPE_NEZHA_BATTERY_OVER_VOLTAGE] = { 1, 0 },
	[PLUG_TYPE_WLS_FASTCHG_FAIL] = { 1, 0 },
	[PLUG_TYPE_WLS_FOD_LOW_POWER] = { 1, 0 },
	[PLUG_TYPE_WLS_RX_OTP] = { 1, 0 },
	[PLUG_TYPE_WLS_RX_OVP] = { 1, 0 },
	[PLUG_TYPE_WLS_RX_OCP] = { 1, 0 },
	[PLUG_TYPE_WLS_TRX_FOD] = { 1, 0 },
	[PLUG_TYPE_WLS_TRX_OCP] = { 1, 0 },
	[PLUG_TYPE_WLS_TRX_UVLO] = { 1, 0 },
	[PLUG_TYPE_WLS_TRX_IIC_ERR] = { 1, 0 },
	[PLUG_TYPE_WLS_RX_IIC_ERR] = { 1, 0 },
	[PLUG_TYPE_LOAD_SWITCH_I2C_ERR] = { 1, 0 },
	[PLUG_TYPE_WLS_FW_UPGRADE_FAIL] = { 5, 0 },
	[PLUG_TYPE_CHARGE_SLOWLY] = { 1, 0 },
	[PLUG_TYPE_NON_STANDARD_CHARGER] = { 1, 0 },
	[PLUG_TYPE_BATTERY_OCD] = { 1, 0 },
	[PLUG_TYPE_BATTERY_CUV] = { 1, 0 },
	[PLUG_TYPE_BATTERY_HSCD] = { 1, 0 },
	[PLUG_TYPE_NEZHA_BATTERY_COV] = { 1, 0 },
	[PLUG_TYPE_NEZHA_BATTERY_OCC] = { 1, 0 },
	[PLUG_TYPE_NEZHA_SECURITY_LEVEL] = { 1, 0 },
	[PLUG_TYPE_NEZHA_BATT_CAPACITY_ERR] = { 1, 0 },
};

static struct mievent_upload_type_time g_upload_type_time_info[TIME_TYPE_MAX_NUM] = {
	[TIME_TYPE_BATTERY_CYCLECOUNT] = { 0, 604800, 0 },
	[TIME_TYPE_FG_IIC_ERR] = { 0, 600, 0 },
	[TIME_TYPE_CP_ABSENT] = { 0, 600, 0 },
	[TIME_TYPE_VBATT_SOC_NOT_MATCH] = { 0, 300, 0 },
	[TIME_TYPE_BATTERY_TEMP_HOT] = { 0, 300, 0 },
	[TIME_TYPE_BATTERY_TEMP_COLD] = { 0, 300, 0 },
	[TIME_TYPE_BATTERY_VOLTAGE_DIFFER] = { 0, 300, 0 },
	[TIME_TYPE_WLS_MAGNETIC_CASE_ATTACH] = { 0, 604800, 0 },
};

static DEFINE_MUTEX(mca_mievent_count_lock);

static bool mca_mievent_reserve_report(const struct charge_mievent_info *event)
{
	int index = event->type_index;
	bool report;

	guard(mutex)(&mca_mievent_count_lock);
	if (event->upload_type == MIEVENT_UPLOAD_TYPE_PLUG) {
		struct mievent_upload_type_plug *counter;

		if (index < 0 || index >= ARRAY_SIZE(g_upload_type_plug_info))
			return false;
		counter = &g_upload_type_plug_info[index];
		report = counter->count < counter->max_count;
		if (counter->count < INT_MAX)
			counter->count++;
	} else if (event->upload_type == MIEVENT_UPLOAD_TYPE_TIME) {
		struct mievent_upload_type_time *counter;
		time64_t now = ktime_get_boottime_seconds();

		if (index < 0 || index >= ARRAY_SIZE(g_upload_type_time_info))
			return false;
		counter = &g_upload_type_time_info[index];
		report = !counter->count || now - counter->time_last >= counter->time_interval;
		if (report)
			counter->time_last = now;
		if (counter->count < INT_MAX)
			counter->count++;
	} else {
		return false;
	}
	return report;
}

void mca_charge_mievent_report(int event_index, void *data, int size)
{
#ifdef CONFIG_FACTORY_BUILD
	return;
#endif
	const struct charge_mievent_info *mievent;
	struct misight_mievent *event = NULL;
	bool is_report = false;
	int *param;
	char **string;
	struct mca_event_notify_data n_data = { 0 };

	if (event_index >= CHARGE_DFX_MAX_NUM || event_index < 0) {
		mca_log_err("event_index[%d] invalid", event_index);
		return;
	}

	mievent = &g_charge_mievent_info[event_index];
	if (size != mievent->data_count) {
		mca_log_err("data_type is int param size invalid\n");
		return;
	} else {
		if (size && !data) {
			mca_log_err("data_type is int param null invalid\n");
			return;
		}
	}

	if (!strcmp(mievent->event_type, "chgErrInfo") &&
	    mievent->event_code != MIEVENT_CODE_NON_STANDARD_ADAPTER)
		mca_log_jirabot("%s %s\n", mievent->event_type,
				mievent->event_describe);

	is_report = mca_mievent_reserve_report(mievent);

	if (is_report) {
		n_data.event = "MCA_LOG_FULL_EVENT";
		n_data.event_len = 18;
		mca_event_report_uevent(&n_data);

		event = cdev_tevent_alloc(mievent->event_code);
		if (!event) {
			mca_log_err("cdev_tevent_alloc failed");
			return;
		}

		cdev_tevent_add_str(event, mievent->event_type,
				    mievent->event_describe);
		mca_log_err("[%d] [%s] [%s]\n", mievent->event_code,
			    mievent->event_type, mievent->event_describe);
		switch (mievent->data_type) {
		case MIEVENT_DATA_TYPE_INT:
			param = (int *)data;
			for (int i = 0; i < mievent->data_count; i++) {
				cdev_tevent_add_int(
					event, mievent->para_name[i], param[i]);
				mca_log_err("[%s] [%d]\n",
					    mievent->para_name[i], param[i]);
			}
			break;
		case MIEVENT_DATA_TYPE_STRING:
			string = (char **)data;
			for (int i = 0; i < mievent->data_count; i++) {
				if (!string[i] || strnlen(string[i], MIEVENT_STRING_MAX_LEN) >=
				    MIEVENT_STRING_MAX_LEN) {
					mca_log_err(
						"[%s] [%s] String Len overflow\n",
						mievent->para_name[i],
						string[i]);
					continue;
				}
				cdev_tevent_add_str(event,
						    mievent->para_name[i],
						    string[i]);
				mca_log_err("[%s] [%s]\n",
					    mievent->para_name[i], string[i]);
			}
			break;
		case MIEVENT_DATA_TYPE_NULL:
			break;
		default:
			break;
		}

		cdev_tevent_write(event);
		cdev_tevent_destroy(event);
	}
	return;
}
EXPORT_SYMBOL_GPL(mca_charge_mievent_report);
void mca_charge_mievent_set_state(enum charge_mievent_state_ele state,
				  int value)
{
#ifdef CONFIG_FACTORY_BUILD
	return;
#endif
	const struct charge_mievent_info *mievent;
	guard(mutex)(&mca_mievent_count_lock);

	switch (state) {
	case MIEVENT_STATE_PLUG:
		if (value) {
			mca_log_info("don't plug out can't reset fault status");
			return;
		}
		for (int i = 0; i < PLUG_TYPE_MAX_NUM; i++)
			g_upload_type_plug_info[i].count = 0;
		break;
	case MIEVENT_STATE_END:
		if (value >= CHARGE_DFX_MAX_NUM || value < 0) {
			mca_log_err("event_index[%d] invalid", value);
			return;
		}
		mievent = &g_charge_mievent_info[value];
		if (mievent->upload_type == MIEVENT_UPLOAD_TYPE_PLUG)
			g_upload_type_plug_info[mievent->type_index].count = 0;
		else if (mievent->upload_type == MIEVENT_UPLOAD_TYPE_TIME) {
			g_upload_type_time_info[mievent->type_index].time_last =
				0;
			g_upload_type_time_info[mievent->type_index].count = 0;
		}
		break;
	default:
		break;
	}
	return;
}
EXPORT_SYMBOL_GPL(mca_charge_mievent_set_state);


MODULE_DESCRIPTION("mca charge mievent");
MODULE_AUTHOR("lvxiaofeng@xiaomi.com");
MODULE_LICENSE("GPL v2");
