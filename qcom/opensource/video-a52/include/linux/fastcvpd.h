/* SPDX-License-Identifier: GPL-2.0-only */
/* The DSP takes no part in the video work on this phone */
#ifndef __A52_FASTCVPD_H
#define __A52_FASTCVPD_H

#include <linux/errno.h>
#include <linux/types.h>

static inline int fastcvpd_video_send_cmd_hfi_queue(phys_addr_t *phys_addr,
						    uint32_t size_in_bytes)
{
	return -ENODEV;
}
static inline int fastcvpd_video_suspend(uint32_t session_flag) { return -ENODEV; }
static inline int fastcvpd_video_resume(uint32_t session_flag) { return -ENODEV; }
static inline int fastcvpd_video_shutdown(uint32_t session_flag) { return -ENODEV; }

#endif
