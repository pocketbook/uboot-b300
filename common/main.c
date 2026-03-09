/*
 * (C) Copyright 2000
 * Wolfgang Denk, DENX Software Engineering, wd@denx.de.
 *
 * SPDX-License-Identifier:	GPL-2.0+
 */

/* #define	DEBUG	*/

#include <common.h>
#include <autoboot.h>
#include <cli.h>
#include <version.h>

DECLARE_GLOBAL_DATA_PTR;

/*
 * Board-specific Platform code can reimplement show_boot_progress () if needed
 */
void inline __show_boot_progress (int val) {}
void show_boot_progress (int val) __attribute__((weak, alias("__show_boot_progress")));

/* We come here after U-Boot is initialised and ready to process commands */
void main_loop(void)
{
	bootstage_mark_name(BOOTSTAGE_ID_MAIN_LOOP, "main_loop");

	cli_init();

	autoboot_command();

	cli_loop();
}
