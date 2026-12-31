// SPDX-License-Identifier: GPL-2.0
/* Xiaomi T2 JTAG driver; original author zhanghanghang@xiaomi.com. */
#include <linux/device.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/wait.h>
#include <linux/types.h>
#include <linux/gpio.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/poll.h>
#include <linux/slab.h>
#include <linux/pm_wakeirq.h>
#include <linux/regulator/consumer.h>
#include <linux/ioctl.h>
#include <linux/cdev.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/delay.h>



/////////////operation result and feedback byte and uart msg/////////////
#define   FAIL                         0x00
#define   SUCCESS                      0x01
#define   INVALID                      0x02
#define   NoResult                     0xff
#define   SuccessByte                  0x1b
#define   FailByte                     0x1c
#define   CommErrorByte                0x1d
#define   InvalidByte                  0x1e

#define   Idle_Msg                     0x00
#define   EnterProgram_Msg             0x30
#define   CheckIDCode_Msg              0x31
#define   ProgramBscanRegister_Msg     0x32
#define   EnableProgram_Msg            0x33
#define   EraseDevice_Msg              0x34
#define   ReadStatusBit_Msg            0x35
#define   InitAddress_Msg              0x36
#define   Program1Row_Msg              0x37
#define   ProgramUserCode_Msg          0x38
#define   ReadIncrRti_Msg              0x39
#define   Verify1Row_Msg               0x3a
#define   VerifyUserCode_Msg           0x3b
#define   ProgramDoneBit_Msg           0x3c
#define   SecureDevice_Msg             0x3d
#define   ExitProgram_Msg              0x3e
////////////////JTAG pin state table//////////////////
#define RESET      0x00
#define IDLE       0x01
#define IRPAUSE    0x02
#define DRPAUSE    0x03
#define SHIFTIR    0x04
#define SHIFTDR    0x05
#define DRCAPTURE  0x06


typedef struct
{
/*** JTAG state machine transistion table ***/
uint8_t CurState;/*** From this state ***/
uint8_t NextState;/*** Step to this state ***/
uint8_t Pattern;/*** The pattern of TMS ***/
uint8_t Pulses;/*** The number of steps ***/
} JTAGState;

static const JTAGState JTAGStateTable[25]=
{
  {DRPAUSE,  SHIFTDR,  0x80,  2},
  {IRPAUSE,  SHIFTIR,  0x80,  2},
  {SHIFTIR,  IRPAUSE,  0x80,  2},
  {SHIFTDR,  DRPAUSE,  0x80,  2},
  {DRPAUSE,  IDLE,     0xC0,  3},
  {IRPAUSE,  IDLE,     0xC0,  3},
  {RESET,    IDLE,     0x00,  1},
  {RESET,    DRPAUSE,  0x50,  5},
  {RESET,    IRPAUSE,  0x68,  6},
  {IDLE,     RESET,    0xE0,  3},
  {IDLE,     DRPAUSE,  0xA0,  4},
  {IDLE,     IRPAUSE,  0xD0,  5},
  {DRPAUSE,  RESET,    0xF8,  5},
  {DRPAUSE,  IRPAUSE,  0xF4,  7},
  {DRPAUSE,  DRPAUSE,  0xE8,  6},
  {IRPAUSE,  RESET,    0xF8,  5},
  {IRPAUSE,  DRPAUSE,  0xE8,  6},
  {IRPAUSE,  SHIFTDR,  0xE0,  5},
  {SHIFTIR,  IDLE,     0xC0,  3},
  {SHIFTDR,  IDLE,     0xC0,  3},
  {RESET,    RESET,    0xFC,  6},
  {DRPAUSE,  DRCAPTURE,0xE0,  4},
  {DRCAPTURE,DRPAUSE,  0x80,  2},
  {IDLE,     DRCAPTURE,0x80,  2},
  {IRPAUSE,  DRCAPTURE,0xE0,  4}
};



#define T2_JTAG_GPIO_PROC_NAME "t2_jtag_proc"

enum {
	MI_T2_JTAG_GPIO_TMS = 0,
	MI_T2_GPIO_GPIO_TCK,
	MI_T2_GPIO_JTAG_TDO,
	MI_T2_GPIO_JTAG_TDI,
};

static const char * const mi_t2_jtag_gpio_names[] = {
	"mi-t2-jtag-TMS",
	"mi-t2-jtag-TCK",
	"mi-t2-jtag-TDO",
	"mi-t2-jtag-TDI",
};

struct gpio_data {
	int gpio_num;
	int gpio_status;
	int gpio_offset_num;
};
struct t2_jtag_gpio_data {
	struct device *dev;
	struct mutex lock;
	struct mutex transaction_lock;
	struct proc_dir_entry *proc;
	u32 first_gpio;
	u8 CurState;
	u8 TDI_Buffer[26];
	u8 TDO_Buffer[22];
	u8 MASK_Buffer[22];
	struct gpio_data *data; /*char dev related data */
	char *driver_name;
	dev_t mi_t2_jtag_major;
	struct class *mi_t2_jtag_class;
	struct device *chardev;
	struct cdev cdev;
	uint8_t ID_Code_Buffer[4];
	uint8_t User_Code_Buffer[4];

};

int gpio_set(struct t2_jtag_gpio_data *t2_jtag_data, int gpio_type, bool gpio_value)
{
    struct device *dev = t2_jtag_data->dev;
    int gpio = t2_jtag_data->data[gpio_type].gpio_num;
    int rc = 0;

    mutex_lock(&t2_jtag_data->lock);

    if (!gpio_is_valid(gpio)) {
        rc = -EINVAL;
        goto unlock;
    }

    rc = gpio_direction_output(gpio, gpio_value);
    if (rc)
        dev_err(dev, "Failed to set %s output: %d\n",
               mi_t2_jtag_gpio_names[gpio_type], rc);
    else
        gpio_set_value(gpio, gpio_value); // 显式设置电平

unlock:
    mutex_unlock(&t2_jtag_data->lock);
    dev_dbg(dev, "%s, type[%d] set %d, rc[%d]\n",
            __func__, gpio_type, gpio_value, rc);
    return rc;
}

bool gpio_get(struct t2_jtag_gpio_data *t2_jtag_data, int gpio_type)
{
    struct device *dev = t2_jtag_data->dev;
    int gpio = t2_jtag_data->data[gpio_type].gpio_num;
    bool gpio_value = false;
    int rc = 0; // 默认成功

    mutex_lock(&t2_jtag_data->lock);

    if (!gpio_is_valid(gpio)) {
        dev_err(dev, "GPIO %s (num=%d) is invalid\n",
               mi_t2_jtag_gpio_names[gpio_type], gpio);
        rc = -EINVAL;
        goto unlock;
    }

    gpio_value = gpio_get_value(gpio);
    dev_dbg(dev, "Read %s (num=%d) value: %d\n",
           mi_t2_jtag_gpio_names[gpio_type], gpio, gpio_value);

unlock:
    mutex_unlock(&t2_jtag_data->lock);

    dev_dbg(dev, "%s, type[%d] get %d, rc[%d]\n",
            __func__, gpio_type, gpio_value, rc);

    return (rc == 0) ? gpio_value : false;
}

/*********************JTAG Core code Start*******************************************************/
#define W_TMS(x) gpio_set(t2_jtag_data, MI_T2_JTAG_GPIO_TMS, x)
#define W_TCK(x) gpio_set(t2_jtag_data, MI_T2_GPIO_GPIO_TCK, x)
#define W_TDI(x) gpio_set(t2_jtag_data, MI_T2_GPIO_JTAG_TDI, x)
#define R_TDO    gpio_get(t2_jtag_data, MI_T2_GPIO_JTAG_TDO)
#define Send_1Clk() W_TCK(1);W_TCK(0)
#define Send_Num_Clk(x) for(int i=0;i < (x); i++) Send_1Clk()
#define Wait_ms(x) msleep(x)





void Set_JTAG_State_Machine(struct t2_jtag_gpio_data *t2_jtag_data, uint8_t nextstate)
{
	uint8_t  i,j,temp;
	if((t2_jtag_data->CurState == nextstate)&&(t2_jtag_data->CurState != RESET)) return;
	for(i = 0;i < 25;i++)
	{
		if((t2_jtag_data->CurState == JTAGStateTable[i].CurState)&&(nextstate == JTAGStateTable[i].NextState)) break;
	}
	if (i == ARRAY_SIZE(JTAGStateTable)) {
		dev_err(t2_jtag_data->dev, "Invalid JTAG state transition\n");
		return;
	}
	t2_jtag_data->CurState = nextstate;
	temp = JTAGStateTable[i].Pattern;
	for(j = 0;j < JTAGStateTable[i].Pulses;j++)
	{
		if((temp & 0x80)== 0x80) W_TMS(1);
		else W_TMS(0);
		Send_1Clk();
		temp = temp << 1;
	}
	W_TDI(0);
	W_TMS(0);
}

uint8_t Excute_SIR(struct t2_jtag_gpio_data *t2_jtag_data, uint8_t instruction)
{
	uint8_t i;
	Set_JTAG_State_Machine(t2_jtag_data,IRPAUSE);
	Set_JTAG_State_Machine(t2_jtag_data,SHIFTIR);
	for(i = 0; i < 8; i++)
	{
		W_TDI(instruction&0x01);
		instruction = instruction >> 1;
		if(i < 7)Send_1Clk();
	}
	Set_JTAG_State_Machine(t2_jtag_data,IRPAUSE);
	return(SUCCESS);
}

uint8_t Excute_SDR(struct t2_jtag_gpio_data *t2_jtag_data,uint8_t bit_len, uint8_t TDI_mark, uint8_t TDO_mark, uint8_t mask_mark)
{
	uint8_t i;
	uint8_t TDI_data,TDO_data,mask_data,ptr,result;
	ptr = 0;
	result = SUCCESS;
	Set_JTAG_State_Machine(t2_jtag_data,DRPAUSE);
	Set_JTAG_State_Machine(t2_jtag_data,SHIFTDR);

	for(i = 0;i < bit_len;i++)
	{
		if((i%8)== 0)
		{
			if(TDI_mark == 1)TDI_data = t2_jtag_data->TDI_Buffer[ptr];else TDI_data = 0x00;
			if(mask_mark == 1)mask_data = t2_jtag_data->MASK_Buffer[ptr];else mask_data = 0xff;
			TDO_data = t2_jtag_data->TDO_Buffer[ptr];
			ptr++;
		}
		if((TDI_data & 0x01) == 0x01) W_TDI(1); else W_TDI(0);
		if((TDO_mark == 1)&&((mask_data & 0x01) == 0x01))
		{
			if((TDO_data & 0x01) != R_TDO) result = FAIL;
		}
		TDI_data = TDI_data >> 1;
		TDO_data = TDO_data >> 1;
		mask_data = mask_data >> 1;
		if((i+1) < bit_len)Send_1Clk();
	}
	Set_JTAG_State_Machine(t2_jtag_data,DRPAUSE);
	return(result);
}

uint8_t Excute_SDR_V2(struct t2_jtag_gpio_data *t2_jtag_data, uint8_t bit_len, uint8_t tdi_mark, uint8_t tdo_mark, uint8_t mask_mark, uint8_t *read_buffer_out)
{
	int ptr = 0;
	uint8_t i;
	uint8_t tdi_data,tdo_data,mask_data;
	uint8_t result = SUCCESS;

	uint8_t write_buffer[32] = {0};
	uint8_t current_write = 0;
	uint8_t write_bitcnt = 0;
	uint8_t write_index = 0;

	uint8_t current_read = 0;
	uint8_t read_bitcnt = 0;
	uint8_t read_index = 0;

	Set_JTAG_State_Machine(t2_jtag_data,DRPAUSE);
	Set_JTAG_State_Machine(t2_jtag_data,SHIFTDR);

	for (i = 0; i < bit_len; i++)
	{
		if ((i%8)== 0)
		{
			tdi_data = tdi_mark ? t2_jtag_data->TDI_Buffer[ptr] : 0x00;
			mask_data = mask_mark ? t2_jtag_data->MASK_Buffer[ptr] : 0xFF;
			tdo_data = t2_jtag_data->TDO_Buffer[ptr];
			ptr++;
		}

		uint8_t tdi_bit = tdi_data & 0x01;
		W_TDI(tdi_bit);
		current_write |= (tdi_bit <<  write_bitcnt);
		write_bitcnt++;
		if (write_bitcnt == 8)
		{
			write_buffer[write_index++] = current_write;
			current_write = 0;
			write_bitcnt = 0;
		}

		uint8_t tdo_bit = R_TDO ? 1 : 0;
		current_read |= (tdo_bit <<  read_bitcnt);
		read_bitcnt++;
		if (read_bitcnt == 8)
		{
			read_buffer_out[read_index++] = current_read;
			current_read = 0;
			read_bitcnt = 0;
		}

		if(tdo_mark && (mask_data & 0x01))
		{
			if((tdo_data & 0x01) != R_TDO)
			{
				result = FAIL;
			}
		}

		tdi_data >>= 1;
		tdo_data >>= 1;
		mask_data >>= 1;
		if ((i+1) < bit_len)
		{
			Send_1Clk();
		}
	}

	if (write_bitcnt > 0)
	{
		write_buffer[write_index] = current_write;
		write_index++;
	}
	if (read_bitcnt > 0)
	{
		read_buffer_out[read_index] = current_read;
		read_index++;
	}
	Set_JTAG_State_Machine(t2_jtag_data,DRPAUSE);

	pr_info("\n[SDR Debug] BitLen:%d  TDI_Mark:%d  Result:%02X\n", bit_len, tdi_mark, result);
	pr_info("tdi Write data:\n");
	uint8_t write_bytes = bit_len/8;
	uint8_t write_remain = bit_len%8;
	for (i = 0; i < write_bytes; i++)
	{
		pr_info("  Byte %02d: 0x%02X", i, write_buffer[i]);
		if (tdi_mark)
		{
			pr_info(" (From Buffer:0x%02X)", t2_jtag_data->TDI_Buffer[i]);
		}
		pr_info("\n");
	}
	if (write_remain > 0)
	{
		pr_info("  Remain Bits: 0x%02X (Valid %d bits)\n", write_buffer[write_bytes], write_remain);
	}
	pr_info("tdo Read data:\n");
	uint8_t read_bytes = bit_len/8;
	uint8_t read_remain = bit_len%8;
	for (i = 0; i < read_bytes; i++)
	{
		pr_info("  Byte %02d: 0x%02X \n", i, read_buffer_out[i]);
	}
	if (read_remain > 0)
	{
		pr_info("  Remain Bits: 0x%02X (Valid %d bits)\n", read_buffer_out[read_bytes], read_remain);
	}
	return(result);
}

uint8_t Check_IDCode(struct t2_jtag_gpio_data *t2_jtag_data)
{
	uint8_t result = SUCCESS;
	Excute_SIR(t2_jtag_data,0xe0);
	t2_jtag_data->TDO_Buffer[0] = 0x43;
	t2_jtag_data->TDO_Buffer[1] = 0x30;
	t2_jtag_data->TDO_Buffer[2] = 0x2b;
	t2_jtag_data->TDO_Buffer[3] = 0x01;
	memset(t2_jtag_data->ID_Code_Buffer, 0, sizeof(t2_jtag_data->ID_Code_Buffer));
	result = Excute_SDR_V2(t2_jtag_data, 32, 0, 1, 0, t2_jtag_data->ID_Code_Buffer);
	return(result);
}

uint8_t Enable_Program(struct t2_jtag_gpio_data *t2_jtag_data)
{
	uint8_t result = SUCCESS;
	Excute_SIR(t2_jtag_data,0x74);
	t2_jtag_data->TDI_Buffer[0] = 0x08;
	result = Excute_SDR(t2_jtag_data,8,1,0,0);
	Set_JTAG_State_Machine(t2_jtag_data,IDLE);
	Send_Num_Clk(2);
	Wait_ms(1);
	return(SUCCESS);
}

uint8_t Exit_program(struct t2_jtag_gpio_data *t2_jtag_data)
{
	uint8_t result = SUCCESS;
	result = Excute_SIR(t2_jtag_data,0x26);
	Set_JTAG_State_Machine(t2_jtag_data,IDLE);
	Send_Num_Clk(2);
	Wait_ms(1000);
	result = Excute_SIR(t2_jtag_data,0xff);
	Set_JTAG_State_Machine(t2_jtag_data,IDLE);
	Send_Num_Clk(100);
	Wait_ms(100);
	return(SUCCESS);
}

uint8_t Read_user_code(struct t2_jtag_gpio_data *t2_jtag_data)
{
	uint8_t result = SUCCESS;
	Excute_SIR(t2_jtag_data,0xc0);
	Set_JTAG_State_Machine(t2_jtag_data,IDLE);
	Send_Num_Clk(2);
	Wait_ms(1);
	memset(t2_jtag_data->User_Code_Buffer, 0, sizeof(t2_jtag_data->User_Code_Buffer));
	result = Excute_SDR_V2(t2_jtag_data, 32, 0, 1, 0, t2_jtag_data->User_Code_Buffer);
	return(result);
}

void Init_JTAG(struct t2_jtag_gpio_data *t2_jtag_data)
{
	t2_jtag_data->CurState = RESET;
	memset(t2_jtag_data->TDI_Buffer, 0, sizeof(t2_jtag_data->TDI_Buffer));
    memset(t2_jtag_data->TDO_Buffer, 0, sizeof(t2_jtag_data->TDO_Buffer));
	memset(t2_jtag_data->MASK_Buffer, 0, sizeof(t2_jtag_data->MASK_Buffer));
	Set_JTAG_State_Machine(t2_jtag_data,RESET);
	Set_JTAG_State_Machine(t2_jtag_data,IDLE);
}


/*********************JTAG Core code END ******************************************************/


static int t2_chip_data_show(struct seq_file *m, void *v)
{
	struct t2_jtag_gpio_data *t2_jtag_data =(struct t2_jtag_gpio_data *) m->private;
	mutex_lock(&t2_jtag_data->transaction_lock);
	Init_JTAG(t2_jtag_data);
	Check_IDCode(t2_jtag_data);
	seq_printf(m, "ChipID Code: 0x%02X%02X%02X%02X\n",t2_jtag_data->ID_Code_Buffer[3],t2_jtag_data->ID_Code_Buffer[2],t2_jtag_data->ID_Code_Buffer[1],t2_jtag_data->ID_Code_Buffer[0]);
	Init_JTAG(t2_jtag_data);
	Enable_Program(t2_jtag_data);
	Read_user_code(t2_jtag_data);
	seq_printf(m, "User Code: 0x%02X%02X%02X%02X\n",t2_jtag_data->User_Code_Buffer[3],t2_jtag_data->User_Code_Buffer[2],t2_jtag_data->User_Code_Buffer[1],t2_jtag_data->User_Code_Buffer[0]);
	Exit_program(t2_jtag_data);
	mutex_unlock(&t2_jtag_data->transaction_lock);
	return 0;
}

static int t2_jtag_gpio_open(struct inode *inode, struct file *file)
{
	return single_open(file, t2_chip_data_show, pde_data(inode));
}

static struct proc_ops t2_jtag_fops = {
	.proc_open	= t2_jtag_gpio_open,
	.proc_read	= seq_read,
	.proc_lseek	= seq_lseek,
	.proc_release	= single_release,
};

static int t2_jtag_gpio_request(struct platform_device *pdev, struct t2_jtag_gpio_data * t2_jtag_data, const char* gpio_name, int idx)
{
	int ret = 0;
	int gpio_num = -1;
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	if(idx == -1) {
		dev_err(dev, "Invalid gpio config name: %s",gpio_name);
		return -1;
	}
	gpio_num = of_get_named_gpio(np, gpio_name, 0);
	if (gpio_num < 0) {
		dev_err(dev, "Failed to get gpio %s, error: %d.\n", gpio_name, gpio_num);
		return gpio_num;
	}

    t2_jtag_data->data[idx].gpio_offset_num = gpio_num-t2_jtag_data->first_gpio;
	ret = devm_gpio_request(dev, gpio_num, gpio_name);
	if (ret) {
		dev_err(dev, "Request gpio %s (num=%d) failed, error: %d\n", gpio_name, gpio_num, ret);
		return ret;
	}

	if (strcmp(gpio_name, "mi-t2-jtag-TDO") == 0) {
		ret = gpio_direction_input(gpio_num);
	} else {
		ret = gpio_direction_output(gpio_num, 0);
	}

	dev_info(dev, "%s, #%u. offset=%u\n", gpio_name, gpio_num, t2_jtag_data->data[idx].gpio_offset_num);
	t2_jtag_data->data[idx].gpio_num = gpio_num;
	return ret;
}

static int t2_jtag_gpio_probe(struct platform_device *pdev)
{
	int i;
	int ret = 0;
	struct device *dev = &pdev->dev;
	struct t2_jtag_gpio_data *t2_jtag_data;
	u32 config_gpio_count = 0;

	dev_info(dev,"%s\n", __func__);
	t2_jtag_data = devm_kzalloc(dev, sizeof(struct t2_jtag_gpio_data), GFP_KERNEL);
	if (!t2_jtag_data) {
		dev_err(dev, "Memor allocation error!.\n");
		return -ENOMEM;
	}
	t2_jtag_data->driver_name = "mi_t2_jtag_gpio";

	ret = of_property_read_u32(dev->of_node, "gpio-count", &config_gpio_count);
	if (ret == 0) {
		dev_info(dev,"t2_jtag_gpio_count = %d.\n", config_gpio_count);
	} else {
		dev_err(dev, " Get t2_jtag_gpio_count failed %d\n",ret);
		return ret;
	}
	if (config_gpio_count != ARRAY_SIZE(mi_t2_jtag_gpio_names))
		return -EINVAL;

	ret = of_property_read_u32(dev->of_node, "first-gpio", &t2_jtag_data->first_gpio);
	dev_info(dev,"first gpio = %d.\n", t2_jtag_data->first_gpio);

	t2_jtag_data->data = devm_kcalloc(dev, config_gpio_count, sizeof(struct gpio_data), GFP_KERNEL);
	if (!t2_jtag_data->data) {
		dev_err(dev, "Memor allocation error!.\n");
		return -ENOMEM;
	}

	mutex_init(&t2_jtag_data->lock);
	mutex_init(&t2_jtag_data->transaction_lock);
	t2_jtag_data->dev = dev;
	platform_set_drvdata(pdev, t2_jtag_data);
	for(i=0; i < config_gpio_count; i++) {
		ret = t2_jtag_gpio_request(pdev, t2_jtag_data, mi_t2_jtag_gpio_names[i], i);
		if (ret)
			return ret;
	}
	ret = device_init_wakeup(dev, true);
	if (ret)
		return ret;
	t2_jtag_data->proc = proc_create_data(T2_JTAG_GPIO_PROC_NAME, 0777, NULL,
					    &t2_jtag_fops, t2_jtag_data);
	if (!t2_jtag_data->proc) {
		device_init_wakeup(dev, false);
		return -ENOMEM;
	}
	return 0;
}

static void t2_jtag_gpio_remove(struct platform_device *pdev)
{
	struct t2_jtag_gpio_data *t2_jtag_data = platform_get_drvdata(pdev);
	proc_remove(t2_jtag_data->proc);
	device_init_wakeup(&pdev->dev, false);
	mutex_destroy(&t2_jtag_data->transaction_lock);
	mutex_destroy(&t2_jtag_data->lock);
}

static const struct of_device_id t2_jtag_gpio_of_match[] = {
	{ .compatible = "mdm,mi_t2_jtag", },
	{},
};
MODULE_DEVICE_TABLE(of, t2_jtag_gpio_of_match);

#ifdef CONFIG_PM
static int t2_jtag_gpio_suspend(struct device *dev)
{
	struct t2_jtag_gpio_data *t2_jtag_data;
	t2_jtag_data = dev_get_drvdata(dev);
	dev_info(dev, "t2_jtag_suspend.\n");
	return 0;
}

static int t2_jtag_gpio_resume(struct device *dev)
{
	struct t2_jtag_gpio_data *t2_jtag_data;
	t2_jtag_data = dev_get_drvdata(dev);
	dev_info(dev, "t2_jtag_resume.\n");
	return 0;
}

static const struct dev_pm_ops t2_jtag_gpio_pm_ops = {
	.suspend = t2_jtag_gpio_suspend,
	.resume = t2_jtag_gpio_resume,
	.freeze = t2_jtag_gpio_suspend,
	.restore = t2_jtag_gpio_resume,
};
#endif

static struct platform_driver jtag_gpio_driver = {
	.driver = {
	.name = "t2-jtag-gpio-driver",
	.owner = THIS_MODULE,
	.of_match_table = of_match_ptr(t2_jtag_gpio_of_match),
#ifdef CONFIG_PM
	.pm = &t2_jtag_gpio_pm_ops,
#endif
	},
	.probe = t2_jtag_gpio_probe,
	.remove = t2_jtag_gpio_remove,
};

static int __init jtag_gpio_driver_init(void)
{
	int err;
	pr_info("%s\n", __func__);
	err = platform_driver_register(&jtag_gpio_driver);
	if (err) {
		pr_err("%s error: %d\n", __func__, err);
	}
	return err;
}

static void __exit jtag_gpio_driver_exit(void)
{
	pr_info("%s enter\n", __func__);
	platform_driver_unregister(&jtag_gpio_driver);
	pr_info("%s exit\n", __func__);
}

module_init(jtag_gpio_driver_init);
module_exit(jtag_gpio_driver_exit);

MODULE_AUTHOR("zhanghanghang@xiaomi.com");
MODULE_DESCRIPTION("Driver for mi t2 jtag GPIO control");
MODULE_LICENSE("GPL v2");
