// SPDX-License-Identifier: GPL-2.0
/*
 * Nezha SC8531 MCA source adaptation.
 * Xiaomi original module author: tianye9@xiaomi.com.
 * Southchip/Xiaomi source and original-module references: README.md.
 */
#include <linux/atomic.h>
#include <linux/bitops.h>
#include <linux/device.h>
#include <linux/gpio.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/of_gpio.h>
#include <linux/pm.h>
#include <linux/slab.h>
#include <linux/workqueue.h>

#include <mca/common/mca_event.h>

#include "../cp-class-nezha/platform_cp_class.h"
#include "../mievent-nezha/include/mca/common/mca_charge_mievent.h"
#include "sc8531_control.h"

struct sc8531_device {
	struct sc8531_control control;
	struct delayed_work irq_work;
	atomic_t irq_pending;
	int irq;
	int probe_status;
	bool present;
	bool stopping;
	bool suspended;
	bool irq_enabled;
	bool irq_wake;
	bool registered;
};

static int sc8531_report_registers(struct sc8531_device *sc)
{
	static const u8 regs[] = {
		0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x08,
		0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10,
		0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18,
		0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20,
		0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28,
		0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e,
	};
	struct sc8531_control *control = &sc->control;
	u8 value[ARRAY_SIZE(regs)];
	u8 status, faults;
	unsigned int tdie;
	int temperature, i, ret = 0;

	mutex_lock(&control->lock);
	for (i = 0; i < ARRAY_SIZE(regs); i++) {
		ret = sc8531_io_read(&control->io, regs[i], &value[i]);
		if (ret)
			break;
	}
	mutex_unlock(&control->lock);
	if (ret)
		return ret;
	for (i = 0; i < ARRAY_SIZE(regs); i++)
		dev_dbg(&control->io.client->dev, "%02x=%02x\n", regs[i], value[i]);

	/* Indices follow the retained Nezha register list, which skips 0x07. */
	status = value[16];
	faults = value[22];
	if (!(status & BIT(0)))
		mca_event_block_notify(MCA_EVENT_TYPE_CP_INFO,
				       MCA_EVENT_CP_POR_FLAG, NULL);
	if (faults & BIT(5))
		mca_event_block_notify(MCA_EVENT_TYPE_CP_INFO,
				       MCA_EVENT_CP_CBOOT_FAIL, NULL);
	if (faults & GENMASK(1, 0))
		mca_event_block_notify(MCA_EVENT_TYPE_CP_INFO,
				       MCA_EVENT_CP_VBUS_OVP, NULL);
	if (faults & BIT(2))
		mca_event_block_notify(MCA_EVENT_TYPE_CP_INFO,
				       MCA_EVENT_CP_VWPC_OVP, NULL);
	if (faults & BIT(3))
		mca_event_block_notify(MCA_EVENT_TYPE_CP_INFO,
				       MCA_EVENT_CP_IBUS_OCP, NULL);
	if (faults & BIT(4))
		mca_event_block_notify(MCA_EVENT_TYPE_CP_INFO,
				       MCA_EVENT_CP_IBUS_UCP, NULL);
	if (faults & BIT(6))
		mca_event_block_notify(MCA_EVENT_TYPE_CP_INFO,
				       MCA_EVENT_CP_VBAT_OVP, NULL);
	if (value[23] & BIT(3)) {
		ret = sc8531_io_read_adc(&control->io, SC8531_ADC_TDIE, &tdie);
		if (ret)
			return ret;
		temperature = tdie;
		mca_event_block_notify(MCA_EVENT_TYPE_CP_INFO,
				       MCA_EVENT_CP_TSHUT_FLAG, &temperature);
	}
	return 0;
}

#define SC8531_BOOL_SETTER(name, operation) \
	static int name(bool enable, void *data) \
	{ \
		struct sc8531_device *sc = data; \
		return operation(&sc->control, enable); \
	}

SC8531_BOOL_SETTER(sc8531_cp_enable, sc8531_control_enable_charge)
SC8531_BOOL_SETTER(sc8531_cp_gate, sc8531_control_enable_gate)
SC8531_BOOL_SETTER(sc8531_cp_adc, sc8531_control_enable_adc)
SC8531_BOOL_SETTER(sc8531_cp_acdrv, sc8531_control_enable_acdrv_manual)
SC8531_BOOL_SETTER(sc8531_cp_busucp, sc8531_control_enable_busucp)
SC8531_BOOL_SETTER(sc8531_cp_reverse, sc8531_control_reverse)
SC8531_BOOL_SETTER(sc8531_cp_manual_reverse, sc8531_control_manual_reverse)

#define SC8531_ADC_GETTER(name, channel) \
	static int name(u32 *value, void *data) \
	{ \
		struct sc8531_device *sc = data; \
		return sc8531_io_read_adc(&sc->control.io, channel, value); \
	}

SC8531_ADC_GETTER(sc8531_cp_vbat, SC8531_ADC_VBAT)
SC8531_ADC_GETTER(sc8531_cp_ibat, SC8531_ADC_IBAT)
SC8531_ADC_GETTER(sc8531_cp_tbat, SC8531_ADC_TBAT)
SC8531_ADC_GETTER(sc8531_cp_vbus, SC8531_ADC_VBUS)
SC8531_ADC_GETTER(sc8531_cp_ibus, SC8531_ADC_IBUS)
SC8531_ADC_GETTER(sc8531_cp_vusb, SC8531_ADC_VUSB)

static int sc8531_cp_enabled(bool *enabled, void *data)
{
	struct sc8531_device *sc = data;

	return sc8531_control_get_charge(&sc->control, enabled);
}

static int sc8531_cp_present(bool *present, void *data)
{
	struct sc8531_device *sc = data;

	if (!present)
		return -EINVAL;
	*present = READ_ONCE(sc->present);
	return 0;
}

static int sc8531_cp_gate_vote(int voter, bool enable, void *data)
{
	struct sc8531_device *sc = data;

	if (voter < 0)
		return -EINVAL;
	return sc8531_control_vote_gate(&sc->control, voter, enable);
}

static int sc8531_cp_gate_status(bool *enabled, void *data)
{
	struct sc8531_device *sc = data;

	return sc8531_control_get_gate(&sc->control, enabled);
}

static int sc8531_cp_set_mode(int mode, void *data)
{
	struct sc8531_device *sc = data;

	return sc8531_control_set_mode(&sc->control, mode);
}

static int sc8531_cp_get_mode(int *mode, void *data)
{
	struct sc8531_device *sc = data;

	return sc8531_control_get_mode(&sc->control, mode);
}

static int sc8531_cp_init(int value, void *data)
{
	struct sc8531_device *sc = data;

	/* The Nezha callback reinitializes the device regardless of this argument. */
	return sc8531_control_device_init(&sc->control);
}

static int sc8531_cp_bypass(bool *supported, void *data)
{
	struct sc8531_device *sc = data;

	if (!supported)
		return -EINVAL;
	if (!READ_ONCE(sc->present))
		return -ENODEV;
	*supported = true;
	return 0;
}

static int sc8531_cp_dump(void *data)
{
	return sc8531_report_registers(data);
}

static int sc8531_cp_vendor(int *vendor, void *data)
{
	struct sc8531_device *sc = data;

	if (!vendor)
		return -EINVAL;
	if (!READ_ONCE(sc->present))
		return -ENODEV;
	/* Nezha assigns vendor zero after successful SC8531 device-ID detection. */
	*vendor = 0;
	return 0;
}

static int sc8531_cp_int_stat(int channel, bool *asserted, void *data)
{
	struct sc8531_device *sc = data;

	return sc8531_control_get_int_stat(&sc->control, channel, asserted);
}

static int sc8531_cp_errorhl(int *status, void *data)
{
	struct sc8531_device *sc = data;

	if (!status)
		return -EINVAL;
	if (!READ_ONCE(sc->present))
		return -ENODEV;
	/* Original SC8531 policy: no separate PMID error; faults use the IRQ path. */
	*status = CP_PMID_ERROR_OK;
	return 0;
}

static int sc8531_cp_tdie(int *value, void *data)
{
	struct sc8531_device *sc = data;
	unsigned int tdie;
	int ret;

	if (!value)
		return -EINVAL;
	ret = sc8531_io_read_adc(&sc->control.io, SC8531_ADC_TDIE, &tdie);
	if (!ret)
		*value = tdie;
	return ret;
}

static int sc8531_cp_probe_status(void *data)
{
	struct sc8531_device *sc = data;

	return READ_ONCE(sc->probe_status);
}

static struct platform_class_cp_ops sc8531_cp_ops = {
	.cp_set_enable = sc8531_cp_enable,
	.cp_get_enabled = sc8531_cp_enabled,
	.cp_get_present = sc8531_cp_present,
	.cp_get_battery_voltage = sc8531_cp_vbat,
	.cp_get_battery_current = sc8531_cp_ibat,
	.cp_get_battery_temperature = sc8531_cp_tbat,
	.cp_get_bus_voltage = sc8531_cp_vbus,
	.cp_get_bus_current = sc8531_cp_ibus,
	.cp_enable_ovpgate = sc8531_cp_gate,
	.cp_enable_ovpgate_with_check = sc8531_cp_gate_vote,
	.cp_get_ovpgate_status = sc8531_cp_gate_status,
	.cp_get_usb_voltage = sc8531_cp_vusb,
	.cp_set_mode = sc8531_cp_set_mode,
	.cp_get_mode = sc8531_cp_get_mode,
	.cp_device_init = sc8531_cp_init,
	.cp_enable_adc = sc8531_cp_adc,
	.cp_get_bypass_support = sc8531_cp_bypass,
	.cp_dump_register = sc8531_cp_dump,
	.cp_get_chip_vendor = sc8531_cp_vendor,
	.cp_enable_acdrv_manual = sc8531_cp_acdrv,
	.cp_get_int_stat = sc8531_cp_int_stat,
	.cp_get_errorhl_stat = sc8531_cp_errorhl,
	.cp_enable_busucp = sc8531_cp_busucp,
	.cp_get_tdie = sc8531_cp_tdie,
	.cp_set_revchg = sc8531_cp_reverse,
	.cp_get_probe_ok = sc8531_cp_probe_status,
	.cp_set_manual_revchg_mode = sc8531_cp_manual_reverse,
};

static int sc8531_process_interrupt(struct sc8531_device *sc)
{
	struct sc8531_control *control = &sc->control;
	bool restore_gate = false;
	u8 status;
	int ret;

	ret = sc8531_io_read(&control->io, 0x11, &status);
	if (ret)
		return ret;
	if (status & BIT(1)) {
		mca_event_block_notify(MCA_EVENT_TYPE_CP_INFO,
				       MCA_EVENT_CP_VUSB_OUT, NULL);
		mutex_lock(&control->lock);
		if (control->wls_inserted) {
			control->wls_inserted = false;
			restore_gate = true;
		}
		mutex_unlock(&control->lock);
		if (restore_gate) {
			ret = sc8531_control_enable_gate(control, true);
			if (ret)
				return ret;
		}
	}
	return sc8531_report_registers(sc);
}

static void sc8531_irq_work(struct work_struct *work)
{
	struct sc8531_device *sc = container_of(to_delayed_work(work),
					      struct sc8531_device, irq_work);
	int ret;

	if (READ_ONCE(sc->stopping) || READ_ONCE(sc->suspended))
		return;
	if (!atomic_xchg(&sc->irq_pending, 0))
		return;
	ret = sc8531_process_interrupt(sc);
	if (ret == -EHOSTDOWN) {
		atomic_set(&sc->irq_pending, 1);
		return;
	} else if (ret)
		dev_err_ratelimited(&sc->control.io.client->dev,
				    "interrupt processing failed: %d\n", ret);
	if (atomic_read(&sc->irq_pending) && !READ_ONCE(sc->suspended) &&
	    !READ_ONCE(sc->stopping))
		schedule_delayed_work(&sc->irq_work, 0);
}

static irqreturn_t sc8531_irq(int irq, void *data)
{
	struct sc8531_device *sc = data;

	atomic_set(&sc->irq_pending, 1);
	if (!READ_ONCE(sc->stopping) && !READ_ONCE(sc->suspended))
		schedule_delayed_work(&sc->irq_work, 0);
	return IRQ_HANDLED;
}

static void sc8531_stop(struct sc8531_device *sc)
{
	WRITE_ONCE(sc->stopping, true);
	if (sc->irq_enabled) {
		disable_irq(sc->irq);
		sc->irq_enabled = false;
	}
	cancel_delayed_work_sync(&sc->irq_work);
	if (sc->registered) {
		platform_class_cp_unregister_ops(sc->control.limits.role,
						 &sc8531_cp_ops, sc);
		sc->registered = false;
	}
	if (sc->irq_wake) {
		disable_irq_wake(sc->irq);
		sc->irq_wake = false;
	}
	WRITE_ONCE(sc->present, false);
	sc8531_control_release_wakeup(&sc->control);
	if (sc->control.reverse_ws) {
		wakeup_source_unregister(sc->control.reverse_ws);
		sc->control.reverse_ws = NULL;
	}
}

static void sc8531_report_probe_failure(struct sc8531_device *sc)
{
	unsigned int role = sc->control.limits.role;
	bool peer_present;
	int status[CP_IIC_ERROR_PARAM_MAX];
	int ret;

	/* This original event carries exactly master/slave status, not a third CP. */
	if (role != CP_ROLE_MASTER && role != CP_ROLE_SLAVE) {
		dev_warn(&sc->control.io.client->dev,
			 "CP role %u has no two-role I2C report contract\n", role);
		return;
	}
	status[role] = 0;
	ret = platform_class_cp_get_present(role ^ 1, &peer_present);
	if (ret) {
		dev_warn(&sc->control.io.client->dev,
			 "peer CP status unavailable for I2C report: %d\n", ret);
		return;
	}
	status[role ^ 1] = peer_present;
	mca_charge_mievent_report(CHARGE_DFX_CP_ABSENT, status, ARRAY_SIZE(status));
}

static int sc8531_probe(struct i2c_client *client)
{
	struct sc8531_device *sc;
	int gpio, ret;

	if (!i2c_check_functionality(client->adapter, I2C_FUNC_SMBUS_BYTE_DATA))
		return -EOPNOTSUPP;
	sc = devm_kzalloc(&client->dev, sizeof(*sc), GFP_KERNEL);
	if (!sc)
		return -ENOMEM;
	sc->probe_status = -EPROBE_DEFER;
	sc8531_control_init(&sc->control, client);
	INIT_DELAYED_WORK(&sc->irq_work, sc8531_irq_work);
	atomic_set(&sc->irq_pending, 0);
	i2c_set_clientdata(client, sc);
	ret = sc8531_control_parse_dt(&sc->control, client->dev.of_node);
	if (ret)
		return dev_err_probe(&client->dev, ret, "invalid Nezha CP configuration\n");
	ret = sc8531_io_detect(&sc->control.io);
	if (ret)
		return dev_err_probe(&client->dev, ret, "SC8531 detection failed\n");
	ret = sc8531_control_device_init(&sc->control);
	if (ret) {
		if (ret != -EPROBE_DEFER)
			sc8531_report_probe_failure(sc);
		goto stop;
	}
	ret = sc8531_io_update_bits(&sc->control.io, 0x1c, 0x30, 0x30);
	if (ret)
		goto stop;
	gpio = of_get_named_gpio(client->dev.of_node, "cp-int", 0);
	if (gpio < 0) {
		ret = gpio;
		goto stop;
	}
	ret = devm_gpio_request_one(&client->dev, gpio, GPIOF_IN, dev_name(&client->dev));
	if (ret)
		goto stop;
	sc->irq = gpio_to_irq(gpio);
	if (sc->irq < 0) {
		ret = sc->irq;
		goto stop;
	}
	sc->control.reverse_ws = wakeup_source_register(&client->dev, "sc8531-revchg");
	if (!sc->control.reverse_ws) {
		ret = -ENOMEM;
		goto stop;
	}
	ret = devm_request_irq(&client->dev, sc->irq, sc8531_irq,
			       IRQF_TRIGGER_FALLING | IRQF_ONESHOT |
			       IRQF_COND_ONESHOT | IRQF_NO_AUTOEN,
			       dev_name(&client->dev), sc);
	if (ret)
		goto stop;
	ret = enable_irq_wake(sc->irq);
	if (ret)
		goto stop;
	sc->irq_wake = true;
	WRITE_ONCE(sc->present, true);
	WRITE_ONCE(sc->probe_status, 0);
	ret = platform_class_cp_register_ops(sc->control.limits.role, &sc8531_cp_ops, sc);
	if (ret)
		goto stop;
	sc->registered = true;
	enable_irq(sc->irq);
	sc->irq_enabled = true;
	return 0;
stop:
	sc8531_stop(sc);
	sc8531_control_enable_adc(&sc->control, false);
	return dev_err_probe(&client->dev, ret, "SC8531 probe failed\n");
}

static void sc8531_remove(struct i2c_client *client)
{
	struct sc8531_device *sc = i2c_get_clientdata(client);

	sc8531_stop(sc);
	sc8531_control_enable_adc(&sc->control, false);
}

static void sc8531_shutdown(struct i2c_client *client)
{
	struct sc8531_device *sc = i2c_get_clientdata(client);

	sc8531_stop(sc);
	sc8531_control_enable_adc(&sc->control, false);
	if (sc->control.limits.support_wls) {
		sc8531_io_update_bits(&sc->control.io, 0x0a, 0x03, 0x02);
		sc8531_io_update_bits(&sc->control.io, 0x0d, 0x80, 0);
	}
}

static int sc8531_suspend(struct device *dev)
{
	struct sc8531_device *sc = dev_get_drvdata(dev);
	int ret;

	WRITE_ONCE(sc->suspended, true);
	cancel_delayed_work_sync(&sc->irq_work);
	mutex_lock(&sc->control.lock);
	ret = sc8531_io_update_bits(&sc->control.io, 0x1d, 0x80, 0);
	if (!ret) {
		sc->control.resume_ready = false;
		sc8531_io_set_suspended(&sc->control.io, true);
	}
	mutex_unlock(&sc->control.lock);
	if (ret) {
		WRITE_ONCE(sc->suspended, false);
		if (atomic_read(&sc->irq_pending))
			schedule_delayed_work(&sc->irq_work, 0);
	}
	return ret;
}

static int sc8531_resume(struct device *dev)
{
	struct sc8531_device *sc = dev_get_drvdata(dev);

	mutex_lock(&sc->control.lock);
	sc8531_io_set_suspended(&sc->control.io, false);
	sc->control.resume_ready = true;
	mutex_unlock(&sc->control.lock);
	WRITE_ONCE(sc->suspended, false);
	if (atomic_read(&sc->irq_pending))
		schedule_delayed_work(&sc->irq_work, 0);
	return 0;
}

static int sc8531_suspend_noirq(struct device *dev)
{
	struct sc8531_device *sc = dev_get_drvdata(dev);

	return atomic_read(&sc->irq_pending) ? -EBUSY : 0;
}

static const struct dev_pm_ops sc8531_pm_ops = {
	.suspend = sc8531_suspend,
	.resume = sc8531_resume,
	.suspend_noirq = sc8531_suspend_noirq,
};

static const struct of_device_id sc8531_of_match[] = {
	{ .compatible = "sc8531" },
	{ .compatible = "sc8531_master" },
	{ .compatible = "sc8531_slave" },
	{},
};
MODULE_DEVICE_TABLE(of, sc8531_of_match);

static struct i2c_driver sc8531_driver = {
	.driver = {
		.name = "sc8531",
		.of_match_table = sc8531_of_match,
		.pm = &sc8531_pm_ops,
	},
	.probe = sc8531_probe,
	.remove = sc8531_remove,
	.shutdown = sc8531_shutdown,
};
module_i2c_driver(sc8531_driver);

MODULE_DESCRIPTION("Nezha SC8531 charge pump source driver");
MODULE_LICENSE("GPL v2");
