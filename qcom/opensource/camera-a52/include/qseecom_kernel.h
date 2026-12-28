/* SPDX-License-Identifier: GPL-2.0-only */
/* The secure camera application is started through the qseecom driver */
#ifndef __A52_CAM_QSEECOM_KERNEL_H
#define __A52_CAM_QSEECOM_KERNEL_H

#include <linux/types.h>

struct qseecom_handle;

int qseecom_start_app(struct qseecom_handle **handle, char *app_name,
		      uint32_t size);
int qseecom_shutdown_app(struct qseecom_handle **handle);

#endif
