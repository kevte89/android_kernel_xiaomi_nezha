// SPDX-License-Identifier: GPL-2.0
/*
 * Nezha SC8531 control adaptation. Register definitions originate in the
 * Xiaomi/Southchip publication, Copyright (c) 2022 Southchip Semiconductor
 * Technology(Shanghai) Co., Ltd. Nezha sequencing is documented in README.md.
 */
#include <linux/bitops.h>
#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/kernel.h>

#include "../cp-class-nezha/platform_cp_class.h"
#include "sc8531_control.h"

/* Nezha keeps these votes across the master/slave instances of the driver. */
static DEFINE_MUTEX(sc8531_gate_lock);
static u32 sc8531_gate_inhibitors;
static bool sc8531_gate_enabled = true;

void sc8531_control_init(struct sc8531_control *sc, struct i2c_client *client)
{
	sc8531_io_init(&sc->io, client);
	mutex_init(&sc->lock);
	sc->configured = false;
	sc->resume_ready = true;
	sc->gate_requested = true;
	sc->reverse_ws = NULL;
	sc->reverse_awake = false;
	sc->wls_inserted = false;
}

int sc8531_control_parse_dt(struct sc8531_control *sc, struct device_node *node)
{
	struct sc8531_limits limits = {
		.bat_ovp_mv = 4500,
		.vbus2out_ovp_mv = 500,
	};
	int ret;

	if (!node)
		return -EINVAL;
	of_property_read_u32(node, "ic_role", &limits.role);
	if (limits.role >= CP_ROLE_MAX)
		return -EINVAL;
	of_property_read_u32(node, "bat-ovp-threshold", &limits.bat_ovp_mv);
	of_property_read_u32(node, "vbus2out-ovp-threshold",
			     &limits.vbus2out_ovp_mv);
	ret = of_property_read_u32_array(node, "bus-ovp-threshold",
					limits.bus_ovp_mv, 2);
	if (ret)
		return ret;
	ret = of_property_read_u32_array(node, "bus-ocp-threshold",
					limits.bus_ocp_ma, 2);
	if (ret)
		return ret;
	ret = of_property_read_u32_array(node, "usb-ovp-threshold",
					limits.usb_ovp_mv, 2);
	if (ret)
		return ret;
	limits.support_wls = of_property_read_bool(node, "support-wls");
	/* Reject values that would wrap into another field of the chip register. */
	if (limits.bat_ovp_mv > 5110 || limits.vbus2out_ovp_mv > 1100 ||
	    limits.bus_ocp_ma[0] > 6350 || limits.bus_ocp_ma[1] > 6350)
		return -ERANGE;

	mutex_lock(&sc->lock);
	sc->limits = limits;
	sc->configured = true;
	mutex_unlock(&sc->lock);
	return 0;
}

static int sc8531_set_mode_locked(struct sc8531_control *sc, unsigned int mode)
{
	const struct sc8531_limits *limits = &sc->limits;
	static const unsigned int min_bus_ovp[] = { 10500, 5250 };
	static const unsigned int max_bus_ovp[] = { 14000, 7000 };
	static const unsigned int bus_ovp_step[] = { 500, 250 };
	unsigned int bypass, usb_ovp = 0, bus_ovp;
	int ret;

	if (!sc->configured)
		return -ENODATA;
	switch (mode) {
	case CP_MODE_FORWARD_4_1:
	case CP_MODE_FORWARD_2_1:
	case CP_MODE_REVERSE_1_2:
		bypass = 0;
		break;
	case CP_MODE_FORWARD_1_1:
		bypass = 1;
		break;
	default:
		return -EINVAL;
	}

	/* These are chip encodings from the Nezha module, not board limits. */
	bus_ovp = clamp(limits->bus_ovp_mv[bypass], min_bus_ovp[bypass],
			max_bus_ovp[bypass]);
	bus_ovp = (bus_ovp - min_bus_ovp[bypass]) / bus_ovp_step[bypass];
	switch (limits->usb_ovp_mv[bypass]) {
	case 11000:
		usb_ovp = 0x08;
		break;
	case 12000:
		usb_ovp = 0x10;
		break;
	case 14000:
		usb_ovp = 0x20;
		break;
	case 15000:
		usb_ovp = 0x28;
		break;
	}

	ret = sc8531_io_update_bits(&sc->io, 0x00, 0x80, 0);
	ret |= sc8531_io_update_bits(&sc->io, 0x09, 0x04, 0x08);
	ret |= sc8531_io_update_bits(&sc->io, 0x01, 0x80, 0x80);
	ret |= sc8531_io_update_bits(&sc->io, 0x04, 0x80, 0);
	ret |= sc8531_io_update_bits(&sc->io, 0x0d, 0x01, 0);
	ret |= sc8531_io_update_bits(&sc->io, 0x08, 0x80, 0x80);
	ret |= sc8531_io_update_bits(&sc->io, 0x00, 0x7f,
		(max(limits->bat_ovp_mv, 3840U) - 3840) / 10);
	ret |= sc8531_io_update_bits(&sc->io, 0x01, 0x7f, 0x50);
	ret |= sc8531_io_update_bits(&sc->io, 0x04, 0x7f,
		limits->bus_ocp_ma[bypass] / 50);
	ret |= sc8531_io_update_bits(&sc->io, 0x02, 0x07, bus_ovp);
	ret |= sc8531_io_update_bits(&sc->io, 0x02, 0x38, usb_ovp);
	ret |= sc8531_io_update_bits(&sc->io, 0x05, 0x07,
		(max(limits->vbus2out_ovp_mv, 400U) - 400) / 100);
	ret |= sc8531_io_update_bits(&sc->io, 0x09, 0x03, bypass);
	return ret;
}

int sc8531_control_set_mode(struct sc8531_control *sc, unsigned int mode)
{
	int ret;

	mutex_lock(&sc->lock);
	ret = sc8531_set_mode_locked(sc, mode);
	mutex_unlock(&sc->lock);
	return ret;
}

int sc8531_control_get_mode(struct sc8531_control *sc, int *mode)
{
	u8 value;
	int ret;

	if (!mode)
		return -EINVAL;
	ret = sc8531_io_read(&sc->io, 0x0f, &value);
	if (!ret)
		*mode = !!(value & 0x03);
	return ret;
}

static int sc8531_read_bool(struct sc8531_control *sc, u8 reg, u8 mask,
			   bool *value)
{
	u8 raw;
	int ret;

	if (!value)
		return -EINVAL;
	ret = sc8531_io_read(&sc->io, reg, &raw);
	if (!ret)
		*value = !!(raw & mask);
	return ret;
}

static int sc8531_control_update_bits(struct sc8531_control *sc, u8 reg,
				     u8 mask, u8 value)
{
	int ret;

	mutex_lock(&sc->lock);
	ret = sc8531_io_update_bits(&sc->io, reg, mask, value);
	mutex_unlock(&sc->lock);
	return ret;
}

int sc8531_control_enable_charge(struct sc8531_control *sc, bool enable)
{
	return sc8531_control_update_bits(sc, 0x0c, 0x80, enable ? 0x80 : 0);
}

int sc8531_control_get_charge(struct sc8531_control *sc, bool *enabled)
{
	return sc8531_read_bool(sc, 0x0c, 0x80, enabled);
}

int sc8531_control_enable_adc(struct sc8531_control *sc, bool enable)
{
	return sc8531_control_update_bits(sc, 0x1d, 0x80, enable ? 0x80 : 0);
}

int sc8531_control_enable_busucp(struct sc8531_control *sc, bool enable)
{
	return sc8531_control_update_bits(sc, 0x0d, 0x01, !enable);
}

int sc8531_control_enable_acdrv_manual(struct sc8531_control *sc, bool enable)
{
	return sc8531_control_update_bits(sc, 0x0d, 0x40, enable ? 0x40 : 0);
}

int sc8531_control_get_gate(struct sc8531_control *sc, bool *enabled)
{
	return sc8531_read_bool(sc, 0x0d, 0x20, enabled);
}

static int sc8531_enable_gate_locked(struct sc8531_control *sc, bool enable)
{
	bool actual;
	int i, ret;

	sc->gate_requested = enable;
	if (!sc->resume_ready)
		msleep(30);
	ret = sc8531_io_update_bits(&sc->io, 0x0d, 0x20, enable ? 0x20 : 0);
	if (ret)
		return ret;
	for (i = 0; i < 10; i++) {
		ret = sc8531_control_get_gate(sc, &actual);
		if (ret)
			return ret;
		if (actual == enable)
			return 0;
		ret = sc8531_io_update_bits(&sc->io, 0x0d, 0x20,
					     enable ? 0x20 : 0);
		if (ret)
			return ret;
		msleep(10);
	}
	return -ETIMEDOUT;
}

int sc8531_control_enable_gate(struct sc8531_control *sc, bool enable)
{
	int ret;

	mutex_lock(&sc->lock);
	ret = sc8531_io_update_bits(&sc->io, 0x0d, 0x40, 0x40);
	if (!ret)
		ret = sc8531_enable_gate_locked(sc, enable);
	mutex_unlock(&sc->lock);
	return ret;
}

int sc8531_control_vote_gate(struct sc8531_control *sc, unsigned int voter,
			     bool enable)
{
	u32 inhibitors;
	int ret = 0;

	if (voter >= 32)
		return -EINVAL;
	mutex_lock(&sc8531_gate_lock);
	inhibitors = enable ? sc8531_gate_inhibitors & ~BIT(voter) :
			sc8531_gate_inhibitors | BIT(voter);
	if ((!inhibitors && !sc8531_gate_enabled) ||
	    (inhibitors && sc8531_gate_enabled)) {
		ret = sc8531_control_enable_gate(sc, !inhibitors);
		if (!ret)
			sc8531_gate_enabled = !inhibitors;
	}
	/* Preserve a failed vote for the next retry, but not a false HW state. */
	sc8531_gate_inhibitors = inhibitors;
	mutex_unlock(&sc8531_gate_lock);
	return ret;
}

int sc8531_control_get_int_stat(struct sc8531_control *sc, int channel,
				bool *asserted)
{
	if (channel == CP_VBUS_PRESENT_STAT)
		return sc8531_read_bool(sc, 0x11, 0x04, asserted);
	if (channel == VOUT_OK_CHG_STAT)
		return sc8531_read_bool(sc, 0x11, 0x02, asserted);
	return -EOPNOTSUPP;
}

static int sc8531_init_locked(struct sc8531_control *sc)
{
	unsigned int vusb, vbus;
	bool need_gate;
	int i, ret;

	if (!sc->configured)
		return -ENODATA;
	ret = sc8531_io_update_bits(&sc->io, 0x09, 0x08, 0);
	if (ret)
		return ret;
	for (i = 0; i < 5; i++) {
		ret = sc8531_io_update_bits(&sc->io, 0x0d, 0x80, 0x80);
		ret |= sc8531_io_update_bits(&sc->io, 0x1d, 0x40, 0);
		ret |= sc8531_io_update_bits(&sc->io, 0x1e, 0xfe, 0);
		need_gate = true;
		if (sc->limits.support_wls && sc->limits.role != CP_ROLE_SLAVE) {
			ret |= sc8531_io_update_bits(&sc->io, 0x1d, 0x80, 0x80);
			ret |= sc8531_io_read_adc(&sc->io, SC8531_ADC_VUSB, &vusb);
			ret |= sc8531_io_read_adc(&sc->io, SC8531_ADC_VBUS, &vbus);
			if (ret)
				continue;
			if (vusb > 4000) {
				sc->wls_inserted = true;
				need_gate = false;
			}
		}
		if (need_gate) {
			ret |= sc8531_io_update_bits(&sc->io, 0x0d, 0x40, 0x40);
			ret |= sc8531_enable_gate_locked(sc, true);
		}
		ret |= sc8531_io_update_bits(&sc->io, 0x09, 0x10, 0);
		ret |= sc8531_io_update_bits(&sc->io, 0x10, 0xc0, 0x80);
		ret |= sc8531_io_update_bits(&sc->io, 0x0a, 0xe0, 0xe0);
		ret |= sc8531_set_mode_locked(sc, CP_MODE_FORWARD_2_1);
		ret |= sc8531_io_update_bits(&sc->io, 0x1d, 0x80, 0);
		ret |= sc8531_io_update_bits(&sc->io, 0x1c, 0x04, 0x04);
		if (!ret)
			return 0;
	}
	return ret;
}

int sc8531_control_device_init(struct sc8531_control *sc)
{
	int ret;

	mutex_lock(&sc->lock);
	ret = sc8531_init_locked(sc);
	mutex_unlock(&sc->lock);
	return ret;
}

int sc8531_control_reverse(struct sc8531_control *sc, bool enable)
{
	bool gate, charging;
	int mode, i, ret;

	mutex_lock(&sc->lock);
	for (i = 0; i < 10; i++) {
		if (enable) {
			ret = sc8531_io_update_bits(&sc->io, 0x0d, 0x40, 0x40);
			ret |= sc8531_io_update_bits(&sc->io, 0x0d, 0x08, 0x08);
			ret |= sc8531_enable_gate_locked(sc, true);
			if (ret)
				goto unlock;
			ret = sc8531_control_get_gate(sc, &gate);
			if (ret || gate)
				goto unlock;
		} else {
			ret = sc8531_io_update_bits(&sc->io, 0x0c, 0x80, 0);
			ret |= sc8531_set_mode_locked(sc, CP_MODE_FORWARD_2_1);
			ret |= sc8531_io_update_bits(&sc->io, 0x0d, 0x08, 0);
			if (ret)
				goto unlock;
			ret = sc8531_control_get_gate(sc, &gate);
			if (ret)
				goto unlock;
			ret = sc8531_control_get_mode(sc, &mode);
			if (ret)
				goto unlock;
			ret = sc8531_control_get_charge(sc, &charging);
			if (ret || (!mode && !charging))
				goto unlock;
		}
		/* The Nezha binary polls ten times, with 20 ms between attempts. */
		msleep(20);
	}
	ret = -ETIMEDOUT;
unlock:
	mutex_unlock(&sc->lock);
	return ret;
}

int sc8531_control_manual_reverse(struct sc8531_control *sc, bool enable)
{
	int ret;

	mutex_lock(&sc->lock);
	ret = sc8531_io_update_bits(&sc->io, 0x0d, 0x01, enable);
	ret |= sc8531_io_update_bits(&sc->io, 0x0a, 0xe0, enable ? 0 : 0xe0);
	ret |= sc8531_io_update_bits(&sc->io, 0x06, 0x80, enable ? 0x80 : 0);
	if (!ret && sc->reverse_ws && sc->reverse_awake != enable) {
		if (enable)
			__pm_stay_awake(sc->reverse_ws);
		else
			__pm_relax(sc->reverse_ws);
		sc->reverse_awake = enable;
	}
	mutex_unlock(&sc->lock);
	return ret;
}

void sc8531_control_release_wakeup(struct sc8531_control *sc)
{
	mutex_lock(&sc->lock);
	if (sc->reverse_ws && sc->reverse_awake)
		__pm_relax(sc->reverse_ws);
	sc->reverse_awake = false;
	mutex_unlock(&sc->lock);
}
