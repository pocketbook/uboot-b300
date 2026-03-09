#include "default_eink.h"

#ifdef CONFIG_SUNXI_MODULE_TPS6515
#include <power/tps65185.h>
struct ebc_pwr_ops g_tps65185_ops;
extern int register_ebc_pwr_ops(struct ebc_pwr_ops *ops);
#endif

#ifdef CONFIG_RICOH_PMU
int ricoh_set_ldo_output(int sppply_index, int vol_value, int onoff);
#endif


static void EINK_power_on(u32 sel);
static void EINK_power_off(u32 sel);

static void EINK_cfg_panel_info(panel_extend_para *info)
{
	u32 i = 0, j = 0;
	u32 items;
	u8 lcd_gamma_tbl[][2] = {

		/*{input value, corrected value}*/
		{0, 0},
		{15, 15},
		{30, 30},
		{45, 45},
		{60, 60},
		{75, 75},
		{90, 90},
		{105, 105},
		{120, 120},
		{135, 135},
		{150, 150},
		{165, 165},
		{180, 180},
		{195, 195},
		{210, 210},
		{225, 225},
		{240, 240},
		{255, 255},
	};

	u32 lcd_cmap_tbl[2][3][4] = {
	{
		{LCD_CMAP_G0, LCD_CMAP_B1, LCD_CMAP_G2, LCD_CMAP_B3},
		{LCD_CMAP_B0, LCD_CMAP_R1, LCD_CMAP_B2, LCD_CMAP_R3},
		{LCD_CMAP_R0, LCD_CMAP_G1, LCD_CMAP_R2, LCD_CMAP_G3},
		},
		{
		{LCD_CMAP_B3, LCD_CMAP_G2, LCD_CMAP_B1, LCD_CMAP_G0},
		{LCD_CMAP_R3, LCD_CMAP_B2, LCD_CMAP_R1, LCD_CMAP_B0},
		{LCD_CMAP_G3, LCD_CMAP_R2, LCD_CMAP_G1, LCD_CMAP_R0},
		},
	};

	items = sizeof(lcd_gamma_tbl)/2;
	for (i = 0; i < items-1; i++) {
		u32 num = lcd_gamma_tbl[i+1][0] - lcd_gamma_tbl[i][0];

		for (j = 0; j < num; j++) {
			u32 value = 0;

			value = lcd_gamma_tbl[i][1] + ((lcd_gamma_tbl[i+1][1] - lcd_gamma_tbl[i][1]) * j)/num;
			info->lcd_gamma_tbl[lcd_gamma_tbl[i][0] + j] = (value<<16) + (value<<8) + value;
		}
	}
	info->lcd_gamma_tbl[255] = (lcd_gamma_tbl[items-1][1]<<16) + (lcd_gamma_tbl[items-1][1]<<8) + lcd_gamma_tbl[items-1][1];

	memcpy(info->lcd_cmap_tbl, lcd_cmap_tbl, sizeof(lcd_cmap_tbl));

}

static void Eink_int_panel(u32 sel)
{
	//printk("%s: register tps65185 ops\n", __func__);
	register_ebc_pwr_ops(&g_tps65185_ops);
}

static void Eink_uninit_panel(u32 sel)
{
	//printk("%s: unregister tps65185 ops\n", __func__);
	g_tps65185_ops.power_down = NULL;
	g_tps65185_ops.power_on = NULL;
}


static s32 EINK_open_flow(u32 sel)
{
#ifdef CONFIG_SUNXI_MODULE_TPS6515
	LCD_OPEN_FUNC(sel, Eink_int_panel, 0);
#endif
	LCD_OPEN_FUNC(sel, EINK_power_on, 0);
	LCD_OPEN_FUNC(sel, sunxi_lcd_tcon_enable, 0);
	return 0;
}

static s32 EINK_close_flow(u32 sel)
{
	LCD_CLOSE_FUNC(sel, sunxi_lcd_tcon_disable, 0);
	LCD_CLOSE_FUNC(sel, EINK_power_off, 0);
#ifdef CONFIG_SUNXI_MODULE_TPS6515
	LCD_CLOSE_FUNC(sel, Eink_uninit_panel, 0);
#endif
	return 0;
}

static void LCD_power_on(u32 sel)
{
	sunxi_lcd_power_enable(sel, 0);//config lcd_power pin to open lcd power0	
	sunxi_lcd_pin_cfg(sel, 1);
}

static void LCD_power_off(u32 sel)
{
	sunxi_lcd_pin_cfg(sel, 0);
	sunxi_lcd_power_disable(sel, 0);//config lcd_power pin to close lcd power0	
}


static void EINK_power_on(u32 sel)
{
//	tick_printf("EINK_power_on\n");
#ifdef CONFIG_RICOH_PMU
       ricoh_set_ldo_output(4,3300,1); 	
#endif

#ifdef CONFIG_SUNXI_MODULE_TPS6515
	if (g_tps65185_ops.power_on) {
		g_tps65185_ops.power_on();
	} else {
		tick_printf("%s: tps65185 power on func has not been registed yet\n", __func__);
	}
	LCD_power_on(sel);
#else
	/* pwr3 pb2 */
	sunxi_lcd_gpio_set_value(sel, 0, 1);
	sunxi_lcd_delay_ms(1);
	/* pwr0 pb0 */
	sunxi_lcd_gpio_set_value(sel, 1, 1);
	sunxi_lcd_delay_ms(1);
	/* pb1 */
	sunxi_lcd_gpio_set_value(sel, 2, 1);
	sunxi_lcd_delay_ms(1);
	/* pwr2 pd6 */
	sunxi_lcd_gpio_set_value(sel, 3, 1);
	sunxi_lcd_delay_ms(1);
	/* pwr com pd7 */
	sunxi_lcd_gpio_set_value(sel, 4, 1);

	sunxi_lcd_pin_cfg(sel, 1);
#endif
}

static void EINK_power_off(u32 sel)
{
#ifdef CONFIG_SUNXI_MODULE_TPS6515
	if (g_tps65185_ops.power_down) {
		g_tps65185_ops.power_down(); 
	} else {
		tick_printf("%s: tps65185 power down func has not been registed yet\n", __func__);
	}
	LCD_power_off(sel);
#else
	sunxi_lcd_pin_cfg(sel, 0);

	sunxi_lcd_gpio_set_value(sel, 4, 0);
	sunxi_lcd_delay_ms(1);
	sunxi_lcd_gpio_set_value(sel, 3, 0);
	sunxi_lcd_delay_ms(1);
	sunxi_lcd_gpio_set_value(sel, 2, 0);
	sunxi_lcd_delay_ms(1);
	sunxi_lcd_gpio_set_value(sel, 1, 0);
	sunxi_lcd_delay_ms(1);
	sunxi_lcd_gpio_set_value(sel, 0, 0);
#endif

#ifdef CONFIG_RICOH_PMU
       ricoh_set_ldo_output(4,3300,0); 	
#endif
}

/*sel: 0:lcd0; 1:lcd1*/
static s32 EINK_user_defined_func(u32 sel, u32 para1, u32 para2, u32 para3)
{
	return 0;
}

__lcd_panel_t default_eink = {
	/* panel driver name, must mach the name of lcd_drv_name in sys_config.fex */
	.name = "default_eink",
	.func = {
		.cfg_panel_info = EINK_cfg_panel_info,
		.cfg_open_flow = EINK_open_flow,
		.cfg_close_flow = EINK_close_flow,
		.lcd_user_defined_func = EINK_user_defined_func,
	},
};
