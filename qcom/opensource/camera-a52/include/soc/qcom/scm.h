/* SPDX-License-Identifier: GPL-2.0-only */
/* The secure calls of the camera drivers, by the names of the 4.19 kernel */
#ifndef __A52_CAM_SCM_H
#define __A52_CAM_SCM_H

#include <linux/firmware/qcom/qcom_scm.h>

#define SCM_VAL		0
#define SCM_ARGS(...)	0
#define SCM_SIP_FNID(s, c)	(((s) << 8) | (c))

struct scm_desc {
	u32 arginfo;
	u64 args[10];
	u64 ret[4];
};

static inline int scm_call2(u32 fn_id, struct scm_desc *desc)
{
	switch (fn_id) {
	case SCM_SIP_FNID(0x18, 0x6):
		return qcom_scm_camera_protect_all(desc->args[0], desc->args[1]);
	case SCM_SIP_FNID(0x18, 0x7):
		return qcom_scm_camera_protect_phy_lanes(desc->args[0], desc->args[1]);
	case SCM_SIP_FNID(0x15, 0x3):
		return qcom_scm_smmu_notify_secure_lut(desc->args[0], desc->args[1]);
	}

	return -EINVAL;
}

static inline u32 scm_io_read(phys_addr_t address)
{
	unsigned int val = 0;

	qcom_scm_io_readl(address, &val);

	return val;
}

static inline int scm_io_write(phys_addr_t address, u32 val)
{
	return qcom_scm_io_writel(address, val);
}

#endif
