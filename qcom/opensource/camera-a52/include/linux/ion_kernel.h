/* SPDX-License-Identifier: GPL-2.0-only */
/* The ION calls of the 4.19 kernel, done with DMA-BUF heaps, see drivers/cam66.c */
#ifndef __A52_CAM_ION_KERNEL_H
#define __A52_CAM_ION_KERNEL_H

#include <linux/dma-buf.h>
#include <linux/msm_ion.h>

#ifndef ION_FLAG_CACHED
#define ION_FLAG_CACHED		1
#endif
#ifndef ION_HEAP
#define ION_HEAP(bit)		(1UL << (bit))
#endif

struct dma_buf *ion_alloc(size_t len, unsigned int heap_id_mask,
			  unsigned int flags);
int cam66_buf_get_flags(struct dma_buf *buf, unsigned long *flags);
int cam66_buf_kmap(struct dma_buf *buf, void **vaddr);
void cam66_buf_kunmap(struct dma_buf *buf, void *vaddr);

#endif
