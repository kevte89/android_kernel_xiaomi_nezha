/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _NEZHA_SC8531_IO_H_
#define _NEZHA_SC8531_IO_H_

#include <linux/i2c.h>
#include <linux/mutex.h>
#include <linux/types.h>

/* Private source-owned state, not a view onto an original module object. */
struct sc8531_io {
	struct i2c_client *client;
	struct mutex lock;
	bool suspended;
	bool identified;
};

enum sc8531_adc_channel {
	SC8531_ADC_IBUS,
	SC8531_ADC_VBUS,
	SC8531_ADC_VUSB,
	SC8531_ADC_VOUT,
	SC8531_ADC_VBAT,
	SC8531_ADC_IBAT,
	SC8531_ADC_TBAT,
	SC8531_ADC_TDIE,
	SC8531_ADC_CHANNELS,
};

void sc8531_io_init(struct sc8531_io *io, struct i2c_client *client);
void sc8531_io_set_suspended(struct sc8531_io *io, bool suspended);
int sc8531_io_detect(struct sc8531_io *io);
int sc8531_io_read(struct sc8531_io *io, u8 reg, u8 *value);
int sc8531_io_update_bits(struct sc8531_io *io, u8 reg, u8 mask, u8 value);
int sc8531_io_read_adc(struct sc8531_io *io, enum sc8531_adc_channel channel,
			 unsigned int *value);

#endif
