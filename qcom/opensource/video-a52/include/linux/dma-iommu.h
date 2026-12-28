/* SPDX-License-Identifier: GPL-2.0-only */
/* The regions to leave out are in qcom,iommu-dma-addr-pool, nothing to do here */
#ifndef __A52_VID_DMA_IOMMU_H
#define __A52_VID_DMA_IOMMU_H
static inline void iommu_dma_enable_best_fit_algo(struct device *dev) { }
static inline int iommu_dma_reserve_iova(struct device *dev, dma_addr_t base,
					 u64 size) { return 0; }
#endif
