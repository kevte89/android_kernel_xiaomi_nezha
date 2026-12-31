// SPDX-License-Identifier: GPL-2.0
/*
 * SC8531 ADC definitions from the published Xiaomi/Southchip driver.
 * Copyright (c) 2022 Southchip Semiconductor Technology(Shanghai) Co., Ltd.
 * Nezha transport and measurement adaptation is documented in README.md.
 */
#include <linux/errno.h>

#include "sc8531_io.h"

#define SC8531_ID_REG 0x03
#define SC8531_DEVICE_ID 0x03
#define SC8531_ADC_BASE 0x1f

struct sc8531_adc_gain {
	unsigned int numerator;
	unsigned int denominator;
};

static const struct sc8531_adc_gain sc8531_adc_gain[SC8531_ADC_CHANNELS] = {
	[SC8531_ADC_IBUS] = { 25, 10 },
	[SC8531_ADC_VBUS] = { 375, 100 },
	[SC8531_ADC_VUSB] = { 5, 1 },
	[SC8531_ADC_VOUT] = { 125, 100 },
	[SC8531_ADC_VBAT] = { 125, 100 },
	[SC8531_ADC_IBAT] = { 3125, 1000 },
	[SC8531_ADC_TBAT] = { 44, 100 },
	[SC8531_ADC_TDIE] = { 5, 10 },
};

void sc8531_io_init(struct sc8531_io *io, struct i2c_client *client)
{
	io->client = client;
	io->suspended = false;
	io->identified = false;
	mutex_init(&io->lock);
}

void sc8531_io_set_suspended(struct sc8531_io *io, bool suspended)
{
	mutex_lock(&io->lock);
	io->suspended = suspended;
	mutex_unlock(&io->lock);
}

static int sc8531_io_read_locked(struct sc8531_io *io, u8 reg)
{
	if (io->suspended)
		return -EHOSTDOWN;
	return i2c_smbus_read_byte_data(io->client, reg);
}

int sc8531_io_read(struct sc8531_io *io, u8 reg, u8 *value)
{
	int ret;

	if (!value)
		return -EINVAL;
	mutex_lock(&io->lock);
	ret = sc8531_io_read_locked(io, reg);
	if (ret >= 0) {
		*value = ret;
		ret = 0;
	}
	mutex_unlock(&io->lock);
	return ret;
}

int sc8531_io_detect(struct sc8531_io *io)
{
	int ret;

	mutex_lock(&io->lock);
	io->identified = false;
	ret = sc8531_io_read_locked(io, SC8531_ID_REG);
	if (ret >= 0) {
		ret = (ret & 0x0f) == SC8531_DEVICE_ID ? 0 : -ENODEV;
		io->identified = !ret;
	}
	mutex_unlock(&io->lock);
	return ret;
}

int sc8531_io_update_bits(struct sc8531_io *io, u8 reg, u8 mask, u8 value)
{
	int ret;

	mutex_lock(&io->lock);
	if (!io->identified) {
		ret = -ENODEV;
		goto unlock;
	}
	ret = sc8531_io_read_locked(io, reg);
	if (ret < 0)
		goto unlock;
	value = (ret & ~mask) | (value & mask);
	ret = i2c_smbus_write_byte_data(io->client, reg, value);
unlock:
	mutex_unlock(&io->lock);
	return ret;
}

int sc8531_io_read_adc(struct sc8531_io *io, enum sc8531_adc_channel channel,
			 unsigned int *value)
{
	const struct sc8531_adc_gain *gain;
	unsigned int raw;
	u8 reg;
	int high, low, ret;

	if (!value || (unsigned int)channel >= SC8531_ADC_CHANNELS)
		return -EINVAL;
	gain = &sc8531_adc_gain[channel];
	reg = SC8531_ADC_BASE + channel * 2;
	mutex_lock(&io->lock);
	if (!io->identified) {
		ret = -ENODEV;
		goto unlock;
	}
	high = sc8531_io_read_locked(io, reg);
	if (high < 0) {
		ret = high;
		goto unlock;
	}
	low = sc8531_io_read_locked(io, reg + 1);
	if (low < 0) {
		ret = low;
		goto unlock;
	}
	raw = (high << 8) | low;
	*value = (u16)(raw * gain->numerator / gain->denominator);
	ret = 0;
unlock:
	mutex_unlock(&io->lock);
	return ret;
}
