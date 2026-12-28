/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef __A52_VID66_H
#define __A52_VID66_H

#include <linux/types.h>

struct device;
struct dma_buf;

#define SMEM_IMAGE_VERSION_TABLE		469
/* a system cache that this phone does not have */
#define DMA_ATTR_IOMMU_USE_UPSTREAM_HINT	0

static inline void subsystem_crashed(const char *name) { }
static inline int stm_log_inv_ts(u32 options, u8 entity, const void *data,
				 u32 size) { return 0; }
int of_fdt_get_ddrrank(int channel);

void vid66_set_device(struct device *dev);
int vid66_buf_get_flags(struct dma_buf *buf, unsigned long *flags);
void *vid66_buf_vmap(struct dma_buf *buf);
void vid66_buf_vunmap(struct dma_buf *buf, void *vaddr);

#endif
