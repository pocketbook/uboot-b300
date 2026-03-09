/*
 * Copyright (C) 2016 Allwinner.
 * wangwei <wangwei@allwinnertech.com>
 *
 * SUNXI AXP1506  Driver
 *
 * SPDX-License-Identifier: GPL-2.0+
 */


#include <common.h>
#include <power/sunxi/axp858_reg.h>
#include <power/sunxi/axp2585_reg.h>
#include <power/sunxi/axp.h>
#include <power/sunxi/pmu.h>
#include <arisc.h>

extern int axp2585_set_supply_status(int vol_name, int vol_value, int onoff);
extern int axp2585_set_supply_status_byname(char *vol_name, int vol_value, int onoff);
extern int axp2585_probe_supply_status(int vol_name, int vol_value, int onoff);
extern int axp2585_probe_supply_status_byname(char *vol_name);
extern int script_parser_fetch(char *main_name, char *sub_name, int value[], int count);
int axp2585_probe_battery_vol(void);

int axp2585_boost_set(void)
{
	u8    value;
	//int   pmu_boost_en;
	int   pmu_boost_cur_limit;
	int   pmu_boost_vol_limit;
	int   pmu_boost_vol_hold;
	u8    tmp[3];
#if 0	
	script_parser_fetch(PMU_SCRIPT_NAME, "pmu_boost_en", &pmu_boost_en, 1);
	if (axp_i2c_read(AXP2585_ADDR, PMU_BOOST_EN, &value)) {
		return -1;
	}
	if (pmu_boost_en) {
		value |= 0x80;
	} else {
		value &= 0x7f;
	}
	axp_i2c_write(AXP2585_ADDR, PMU_BOOST_EN, value);
#else
	if (axp_i2c_read(AXP2585_ADDR, 0x23, &value)) {
		return -1;
	}
        tick_printf("pmu 0x23 REG 1:%x\n", value);

	value &= 0xdf;
	axp_i2c_write(AXP2585_ADDR, 0x23, value);

	if (axp_i2c_read(AXP2585_ADDR, 0x23, &value)) {
		return -1;
	}
        tick_printf("pmu 0x23 REG 2:%x\n", value);


	if (axp_i2c_read(AXP2585_ADDR, 0x11, &value)) {
		return -1;
	}
        tick_printf("pmu 0x11 REG 1:%x\n", value);

	value &= 0xbf;
	axp_i2c_write(AXP2585_ADDR, 0x11, value);

	if (axp_i2c_read(AXP2585_ADDR, 0x11, &value)) {
		return -1;
	}
        tick_printf("pmu 0x11 REG 2:%x\n", value);



	if (axp_i2c_read(AXP2585_ADDR, PMU_BOOST_EN, &value)) {
		return -1;
	}
        tick_printf("pmu 0x12 REG 1:%x\n", value);

	value &= 0x7f;
	axp_i2c_write(AXP2585_ADDR, PMU_BOOST_EN, value);
	if (axp_i2c_read(AXP2585_ADDR, PMU_BOOST_EN, &value)) {
		return -1;
	}
        tick_printf("pmu 0x12 REG 2:%x\n", value);
#endif	
	script_parser_fetch(PMU_SCRIPT_NAME, "pmu_boost_cur_limit", &pmu_boost_cur_limit, 1);
	if (pmu_boost_cur_limit <= 500) {
		tmp[0] = 0x00;
	} else if (pmu_boost_cur_limit <= 900) {
		tmp[0] = 0x01;
	} else if (pmu_boost_cur_limit <= 1500) {
		tmp[0] = 0x02;
	} else {
		tmp[0] = 0x03;
	}
	script_parser_fetch(PMU_SCRIPT_NAME, "pmu_boost_vol_hold", &pmu_boost_vol_hold, 1);
	if (pmu_boost_vol_hold <= 2400) {
		tmp[1] = 0x00;
	} else if (pmu_boost_vol_hold <= 2600) {
		tmp[1] = 0x01;
	} else if (pmu_boost_vol_hold <= 2800) {
		tmp[1] = 0x02;
	} else {
		tmp[1] = 0x03;
	}
	script_parser_fetch(PMU_SCRIPT_NAME, "pmu_boost_vol_limit", &pmu_boost_vol_limit, 1);
	if (pmu_boost_vol_limit <= 4500) {
		tmp[2] = 0x0;
	} else if (pmu_boost_vol_limit <= 5510) {
		tmp[2] = (pmu_boost_vol_limit - 4500)/64;
	} else {
		tmp[2] = 0xf;
	}
	value = tmp[0] | (tmp[1]<<2) | (tmp[2]<<4);
	axp_i2c_write(AXP2585_ADDR, PMU_BOOST_CTL, value);
	return 0;

}
int axp2585_probe(void)
{
	u8    pmu_type;
	int    pmu_on_ctl;
	u8    value;
	axp_i2c_config(SUNXI_AXP_2585, AXP2585_ADDR);
	if (axp_i2c_read(AXP2585_ADDR, PMU_IC_TYPE, &pmu_type)) {
		tick_printf("axp2585 read error\n");
		return -1;
	}
	tick_printf("pmu_type = %x\n", pmu_type);
	pmu_type &= 0xCF;
	if ((pmu_type == 0x46) || (pmu_type == 0x49)) {
		/* pmu type AXP2585 */
		if (pmu_type == 0x46)
			tick_printf("BMU: AXP2585\n");
		/* pmu type AW1867 */
		if (pmu_type == 0x49)
			tick_printf("BMU: AW1867\n");
		script_parser_fetch(PMU_SCRIPT_NAME, "pmu_on_ctl", &pmu_on_ctl, 1);
		tick_printf("pmu_on_ctl:%x\n", pmu_on_ctl);
		if (axp_i2c_read(AXP2585_ADDR, PWR_ON_CTL, &value)) {
			printf("axp2585 read error\n");
			return -1;
		}
		value &= 0x0F;
		value |= pmu_on_ctl << 4;
		axp_i2c_write(AXP2585_ADDR, PWR_ON_CTL, value);

		if (axp_i2c_read(AXP2585_ADDR, 0x90, &value) == 0) {
			axp_i2c_write(AXP2585_ADDR, 0x90, 0x1f); // set LED on
		}

		axp2585_boost_set();

		//axp_i2c_write(AXP2585_ADDR, 0x11, 0x19); // force BATFET on
#if 0
		axp_i2c_write(AXP2585_ADDR, PMU_REG_EXTENSION_EN, 0x06);
		axp_i2c_write(AXP2585_ADDR, PMU_REG_LOCK, 0x04);
		axp_i2c_write(AXP2585_ADDR, PMU_ADDR_EXTENSION, 0x01);
		if (axp_i2c_read(AXP2585_ADDR, 0x03, &value)) {
			printf("axp2585 read error\n");
			return -1;
		}
		value &= 0xf7;
		axp_i2c_write(AXP2585_ADDR, 0x03, value);
		axp_i2c_write(AXP2585_ADDR, 0xff, 0x00);
#endif
		if (axp_i2c_read(AXP2585_ADDR, 0x22, &value)) {
			return -1;
		}
		if(0==(value&0x02)){
			value=value|0x02;
			axp_i2c_write(AXP2585_ADDR, 0x22, value);
			if (axp_i2c_read(AXP2585_ADDR, 0x22, &value)) {
				return -1;
			}
			tick_printf("Force set clock for BC1.2; read axp2585 reg 0x22: %x\n", value);
		}
		return 0;
	}
	return -1;
}

int axp2585_set_coulombmeter_onoff(int onoff)
{
	return 0;
}

int axp2585_set_charge_control(void)
{
	return 0;
}

int axp2585_probe_battery_exist(void)
{
	u8 reg_value, pmu_type;
	if (axp_i2c_read(AXP2585_ADDR, PMU_IC_TYPE, &pmu_type)) {
		return -1;
	}
	if (axp_i2c_read(AXP2585_ADDR, PMU_BAT_STATUS, &reg_value)) {
		return -1;
	}
	if (pmu_type == 0x56) {
		if ((reg_value & (1 << 3))) {
			return 1;
		}
	} else if ((pmu_type == 0x66) || (pmu_type == 0x49)) {
		if (axp_i2c_read(AXP2585_ADDR, PMU_CHG_STATUS, &reg_value))
			return -1;
		if (!(reg_value & 0x2))
			return 1;
		if (axp_i2c_read(AXP2585_ADDR, PMU_BAT_OCV_8H, &reg_value))
			return -1;
		if (reg_value & 0xff)
			return 1;
		if (axp_i2c_read(AXP2585_ADDR, PMU_BAT_OCV_4L, &reg_value))
			return -1;
		if (reg_value & 0xff)
			return 1;
	}
	return 0;
}

int axp2585_probe_battery_ratio(void)
{
	u8 reg_value;

	if(axp_i2c_read(AXP2585_ADDR, PMU_BAT_PERCENTAGE, &reg_value))
	{
		return -1;
	}

	//bit7-- 1:valid 0:invalid
	if(reg_value&(1<<7))
	{
		reg_value = reg_value & 0x7f;
	}
	else
	{
		reg_value = 0;
	}

	return reg_value;
}

int axp2585_probe_power_status(void)
{
	u8 reg_value,temp,k;

	if (axp_i2c_read(AXP2585_ADDR, PMU_CHG_STATUS, &reg_value)) {
		return -1;
	}
	/*bit1: 0: vbus not power,  1: power good*/
	if (reg_value & 0x2) {
		return AXP_VBUS_EXIST;
	}else{
		//if(axp2585_probe_battery_vol()<3650){//Low Voltage need check VBUS
		k=0;
		if (axp_i2c_read(AXP2585_ADDR, PMU_POWER_ON_STATUS, &temp))
		{
			return -1;
		}
		while (temp&0x40){//if power on detection vbus removal ,wait vbus power good (if connect PD adapter) or timeout (PD adapter removal)
			if (axp_i2c_read(AXP2585_ADDR, PMU_POWER_ON_STATUS, &temp))
			{
				return -1;
			}

			if (axp_i2c_read(AXP2585_ADDR, PMU_CHG_STATUS, &reg_value)) {
				return -1;
			}
			tick_printf("axp2585_probe_power_status PMU_CHG_STATUS: %x, PMU_POWER_ON_STATUS: %x, k=%d\n",reg_value, temp,k);

			if(reg_value & 0x2){
				tick_printf("axp2585_probe_power_status 222 reg_value %x\n", reg_value);
				return AXP_VBUS_EXIST;
			}
			k++;
			if(k>20){
				break;
			}
			udelay(100*1000);
		}
	}
	return 0;

}

int axp2585_probe_battery_vol(void)
{
	u8 reg_value_h = 0,reg_value_l = 0;
	int tmp_value = 0;
	int bat_vol;

	if(axp_i2c_read(AXP2585_ADDR, PMU_BAT_VOL_H, &reg_value_h))
	{
		return -1;
	}
	if(axp_i2c_read(AXP2585_ADDR, PMU_BAT_VOL_L, &reg_value_l))
	{
		return -1;
	}

	tmp_value = (reg_value_h<<4) | reg_value_l;
	bat_vol = tmp_value * 12/10;

	return bat_vol;
}

int axp2585_probe_key(void)
{
    return 0;
}

int axp2585_probe_pre_sys_mode(void)
{
	return -1;
}

int axp2585_set_next_sys_mode(int data)
{
	return -1;
}

int axp2585_probe_this_poweron_cause(void)
{
	uchar   reg_value;
	if (axp_i2c_read(AXP858_ADDR, PMU_DATA_BUFFER0, &reg_value)) {
		return -1;
	}
	if (reg_value == PMU_PRE_BOOT_MODE) {
		axp_i2c_write(AXP858_ADDR, PMU_DATA_BUFFER0, PMU_PRE_SYS_MODE);
		return AXP_POWER_ON_BY_POWER_KEY;
	}
	if (axp_i2c_read(AXP2585_ADDR, PMU_POWER_ON_STATUS, &reg_value))
	{
		return -1;
	}
	tick_printf("poweron cause %x\n", reg_value);
	/*bit7 : vbus, bit6: battery inster, bit5: battery charge to normal*/
	if(reg_value&(1<<7))
	{
		reg_value &= 0x80;
		axp_i2c_write(AXP2585_ADDR, PMU_POWER_ON_STATUS, reg_value);
		return AXP_POWER_ON_BY_POWER_TRIGGER;
	}
	else
	{
		/*need to check supply pmu*/
		return AXP_POWER_ON_BY_POWER_KEY;
	}

	return reg_value & 0x01;
}

int axp2585_set_power_off(void)
{
#if 0
	u8 reg_value;
	u32 reg_addr;
	u32 reg_val;
	if (axp_i2c_read(AXP2585_ADDR, PMU_POWER_ON_STATUS, &reg_value)) {
		return -1;
	}
	axp_i2c_write(AXP2585_ADDR, PMU_POWER_ON_STATUS, reg_value);
	if (axp_i2c_read(AXP2585_ADDR, PMU_CHG_STATUS, &reg_value)) {
		return -1;
	}
	if (reg_value & 0x02) {
		return 0;
	}
	if (axp_i2c_read(AXP2585_ADDR, PMU_BATFET_CTL, &reg_value)) {
		return -1;
	}
	reg_value &= 0x7f;
	if (axp_i2c_write(AXP2585_ADDR, PMU_BATFET_CTL, reg_value)) {
		return -1;
	}
	tick_printf("before reg[10]:%x\n", reg_value);
	mdelay(50);
	reg_value |= 1 << 7;
	if (axp_i2c_write(AXP2585_ADDR, PMU_BATFET_CTL, reg_value)) {
		return -1;
	}
	reg_addr = SUNXI_RTC_BASE + 0x160;
	reg_val = readl(reg_addr);
	reg_val &= ~(1<<1);
	writel(reg_val,reg_addr);
#endif	
	sunxi_arisc_poweroff();
	return 0;
}

int axp2585_set_power_onoff_vol(int set_vol, int stage)
{
	return 0;
}
int axp2585_set_charge_current(int current)
{
	// DmitryZ: limit charge current to 450mA during boot process
	current = 450;

	u8 reg_value;
	u8 temp;
	if (axp_i2c_read(AXP2585_ADDR, PMU_CHG_CUR_LIMIT, &reg_value)) {
		return -1;
	}
	if (current > 3072) {
		temp = 0x3F;
	} else {
		temp = current / 64;
	}
	reg_value &= 0xB0;
	reg_value |= temp;
	tick_printf("Charge current:%d ma\n", current);
	if (axp_i2c_write(AXP2585_ADDR, PMU_CHG_CUR_LIMIT, reg_value)) {
		return -1;
	}
	return 0;
}
int axp2585_probe_charge_current(void)
{
	return 0;
}
int axp2585_set_vbus_cur_limit(int current)
{
	u8 reg_value;
	u8 temp;
	if (axp_i2c_read(AXP2585_ADDR, PMU_BATFET_CTL, &reg_value)) {
		return -1;
	}
	if (current) {
		if (current > 3250) {
			temp = 0x3F;
		} else if (current >= 100) {
			temp = (current - 100)/50;
		} else  {
			temp = 0x00;
		}
	} else {
		/*default was 2500ma*/
		temp = 0x30;
	}
	reg_value &= 0xB0;
	reg_value |= temp;
	tick_printf("Input current:%d ma\n", current);
	if (axp_i2c_write(AXP2585_ADDR, PMU_BATFET_CTL, reg_value)) {
		return -1;
	}
	return 0;
}

int axp2585_probe_vbus_cur_limit(void)
{
	return  0;
}
int axp2585_set_vbus_vol_limit(int vol)
{
	return 0;
}
int axp2585_probe_int_pending(uchar *addr)
{

	return 0;
}

int axp2585_probe_int_enable(uchar *addr)
{

	return 0;

}

int axp2585_set_int_enable(uchar *addr)
{

	return 0;
}

sunxi_axp_module_init("axp2585", SUNXI_AXP_2585);




