/* SPDX-License-Identifier: GPL-2.0-only */
/* The bandwidth calls of the 4.19 kernel, done with interconnects, see drivers/cam66.c */
#ifndef __A52_CAM_MSM_BUS_H
#define __A52_CAM_MSM_BUS_H

#include <linux/platform_device.h>
#include <linux/types.h>

struct msm_bus_vectors {
	int src;
	int dst;
	uint64_t ab;	/* bytes per second */
	uint64_t ib;
};

struct msm_bus_paths {
	int num_paths;
	struct msm_bus_vectors *vectors;
};

struct msm_bus_scale_pdata {
	struct msm_bus_paths *usecase;
	int num_usecases;
	const char *name;
	struct device *dev;
};

struct msm_bus_scale_pdata *msm_bus_pdata_from_node(struct platform_device *pdev,
						    struct device_node *np);
uint32_t msm_bus_scale_register_client(struct msm_bus_scale_pdata *pdata);
int msm_bus_scale_client_update_request(uint32_t cl, unsigned int index);
void msm_bus_scale_unregister_client(uint32_t cl);

#endif
