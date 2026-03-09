/*
 * (C) Copyright 2000
 * Wolfgang Denk, DENX Software Engineering, wd@denx.de.
 *
 * SPDX-License-Identifier:	GPL-2.0+
 */

#include <common.h>
#include <bootretry.h>
#include <cli.h>
#include <fdtdec.h>
#include <menu.h>
#include <post.h>
#include <sys_config.h>
#include <sys_config_old.h>
#include <power/sunxi/pmu.h>
#include <asm/arch/key.h>
#include <fs.h>
#include <sunxi_board.h>

DECLARE_GLOBAL_DATA_PTR;

#define SUNXI_RTC_USER(n) (0x07000000 + 0x100 + (n) * 4)

#define GPIO_BASE(n) ((n) < 8 ? 0x0300b000+(n)*24 : 0x07022000)

#define SUNXI_GPIO_CFG(port, pin, cfg) do { \
        uint32_t a = GPIO_BASE(port) + ((pin) / 8) * 4; \
        uint32_t sh = (((pin) & 7) * 4); \
        writel((readl(a) & ~(0xf << sh)) | ((cfg) << sh), a); \
} while(0)

#define SUNXI_GPIO_IN(port) readl(GPIO_BASE(port)+0x10)
#define SUNXI_GPIO_OUT(port, value) writel(value, GPIO_BASE(port)+0x10)

#define KEY_PORT      8  //PL

#define HOME_KEY_GPIO 10
#define FWD_KEY_GPIO  11
#define BACK_KEY_GPIO 12
#define MENU_KEY_GPIO 3

#define KEY_DOWN(key_gpio) (((SUNXI_GPIO_IN(KEY_PORT) >> key_gpio) & 1) ^ 1)

#define BOOTPART  2  // boot:  /dev/mmcblk0p2
#define SLOT1PART 5  // slot1: /dev/mmcblk0p5
#define SLOT2PART 6  // slot2: /dev/mmcblk0p6

#define BOOTFLAG_UPDATE   0x23456789

#define __STR(s) #s
#define STR(s) __STR(s)

struct sw_version {
	int major;
	int minor;
	int revision;
};

static int abortboot(int bootdelay)
{
	int abort = 0;
	unsigned long ts;

	if (bootdelay >= 0)
		printf("Hit any key to stop autoboot: %2d ", bootdelay);

	while ((bootdelay > 0) && (!abort)) {
		--bootdelay;
		/* delay 1000 ms */
		ts = get_timer(0);
		do {
			if (tstc()) {   /* we got a key press   */
				int key = getc();  /* consume input */
				if (key == ' ' || key == '\r' || key == '\n') {
					 abort  = 1;     /* don't auto boot      */
					 break;
				}
			}
			udelay(10000);
		} while (!abort && get_timer(ts) < 100);

		printf("\b\b\b%2d ", bootdelay);
	}

	putc('\n');
	return abort;
}

void autoboot_command(void)
{
	int sw_fel_delay = 20;
	int recovery_delay = 5;
	int key_home, key_back, key_fwd, key_menu, vbus;
	uint32_t bootflag = 0;
	char *bootcmd = "run boot_normal";

        SUNXI_GPIO_CFG(KEY_PORT, HOME_KEY_GPIO, 0);
        SUNXI_GPIO_CFG(KEY_PORT, MENU_KEY_GPIO, 0);
        SUNXI_GPIO_CFG(KEY_PORT, FWD_KEY_GPIO, 0);
        SUNXI_GPIO_CFG(KEY_PORT, BACK_KEY_GPIO, 0);

	bootflag = readl(SUNXI_RTC_USER(7));
	writel(0, SUNXI_RTC_USER(7));

	key_home = KEY_DOWN(HOME_KEY_GPIO);
	key_back = KEY_DOWN(BACK_KEY_GPIO);
	key_fwd  = KEY_DOWN(FWD_KEY_GPIO);
	key_menu = KEY_DOWN(MENU_KEY_GPIO);

	vbus = axp_probe_power_source();

	printf("Bootflag:   %08x\n", bootflag);
	printf("KeyStatus:  %04x\n", (key_home<<12)|(key_back<<8)|(key_fwd<<4)|key_menu);
	printf("VBUS:       %d\n", vbus);

	// if powered on by usb insert, VBUS is read as 1 during ~1sec, then drops to 0!
	// so we're using cached value

	while (vbus) {
		if (! KEY_DOWN(HOME_KEY_GPIO)) break;
		if (--sw_fel_delay == 0) {
			printf("Entering FEL\n");
			__msdelay(100);
			sunxi_board_run_fel();
		}
		__msdelay(100);
	}

	while (vbus) {
		if (! (KEY_DOWN(FWD_KEY_GPIO) && KEY_DOWN(BACK_KEY_GPIO))) break;
		if (--recovery_delay == 0) {
			printf("Entering RECOVERY\n");
			bootcmd = "run boot_recovery";
			break;
		}
		__msdelay(100);
	}

	if (bootflag == 0x12345678) bootcmd = "run boot_recovery";

	// default boot command when typing 'boot' in u-boot console
	setenv("bootcmd", bootcmd);

	if (! abortboot(CONFIG_BOOTDELAY)) {
		printf("\nBootcmd: \"%s\"\n", bootcmd);
		run_command_list(bootcmd, -1, 0);
	}
}

