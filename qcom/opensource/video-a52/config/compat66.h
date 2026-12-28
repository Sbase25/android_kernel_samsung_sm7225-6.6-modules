/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * What the video driver of the 4.19 vendor kernel uses and what later kernels
 * call differently.
 */
#ifndef __A52_VID_COMPAT66_H
#define __A52_VID_COMPAT66_H

#ifndef __ASSEMBLY__
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/ktime.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <media/v4l2-dev.h>
#include <soc/qcom/of_common.h>

#define VFL_TYPE_GRABBER	VFL_TYPE_VIDEO
#endif

#endif
