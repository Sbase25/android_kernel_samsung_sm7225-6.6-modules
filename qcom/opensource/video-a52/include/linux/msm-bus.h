/* SPDX-License-Identifier: GPL-2.0-only */
/* The bandwidth votes of the 4.19 vendor kernel on top of the interconnect framework */
#ifndef __A52_MSM_BUS_H
#define __A52_MSM_BUS_H

#include <linux/types.h>

struct device;
struct msm_bus_client_handle;

struct msm_bus_client_handle *vid66_bus_get(struct device *dev, const char *name);
int msm_bus_scale_update_bw(struct msm_bus_client_handle *cl, u64 ab, u64 ib);
void msm_bus_scale_unregister(struct msm_bus_client_handle *cl);

#endif
