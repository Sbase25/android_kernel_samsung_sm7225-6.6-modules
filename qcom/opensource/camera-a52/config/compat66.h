/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * What the camera drivers of the 4.19 vendor kernel use and what later
 * kernels call differently.
 */
#ifndef __A52_CAM_COMPAT66_H
#define __A52_CAM_COMPAT66_H

#ifndef __ASSEMBLY__
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/gpio.h>
#include <linux/io.h>
#include <linux/ktime.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/pinctrl/consumer.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/timekeeping.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <soc/qcom/of_common.h>

struct timeval {
	long tv_sec;
	long tv_usec;
};

#define writel_relaxed_no_log	writel_relaxed
#define readl_relaxed_no_log	readl_relaxed

#define get_monotonic_boottime64	ktime_get_boottime_ts64
#define getnstimeofday64	ktime_get_real_ts64

#ifndef VFL_TYPE_GRABBER
#define VFL_TYPE_GRABBER	VFL_TYPE_VIDEO
#endif

#ifndef KSTAT_QUERY_FLAGS
#define KSTAT_QUERY_FLAGS	AT_STATX_SYNC_TYPE
#endif

/* files are read and written with kernel_read() and kernel_write() */
typedef int mm_segment_t;
#define KERNEL_DS	0
#define get_fs()	0
#define set_fs(fs)	do { (void)(fs); } while (0)

static inline int of_gpio_count(struct device_node *np)
{
	return of_count_phandle_with_args(np, "gpios", "#gpio-cells");
}

#include <linux/debugfs.h>
#include <linux/init.h>
#include <linux/module.h>

/* all drivers are in one module, drivers/camera_main.c starts them in order */
#undef __exit
#define __exit
#undef module_init
#undef module_exit
#undef late_initcall
#define module_init(fn) \
	int __init cam66_i_##fn(void); \
	int __init cam66_i_##fn(void) { return fn(); }
#define late_initcall(fn) \
	int __init cam66_l_##fn(void); \
	int __init cam66_l_##fn(void) { return fn(); }
#define module_exit(fn) \
	void cam66_e_##fn(void); \
	void cam66_e_##fn(void) { fn(); }

/* these have no result anymore, the drivers look at it */
#define debugfs_create_u8(...)		({ debugfs_create_u8(__VA_ARGS__); 1; })
#define debugfs_create_u32(...)		({ debugfs_create_u32(__VA_ARGS__); 1; })
#define debugfs_create_u64(...)		({ debugfs_create_u64(__VA_ARGS__); 1; })
#define debugfs_create_bool(...)	({ debugfs_create_bool(__VA_ARGS__); 1; })

#define kzfree		kfree_sensitive

unsigned int cam66_board_rev(void);

static inline int of_get_gpio(struct device_node *np, int index)
{
	return of_get_named_gpio(np, "gpios", index);
}

#endif

#endif
