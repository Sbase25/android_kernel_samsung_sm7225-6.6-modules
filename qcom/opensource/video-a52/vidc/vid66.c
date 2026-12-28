// SPDX-License-Identifier: GPL-2.0-only
/*
 * What the video codec driver of the 4.19 vendor kernel gets from other
 * vendor drivers, on top of what later kernels have for it.
 */

#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#include <linux/err.h>
#include <linux/fcntl.h>
#include <linux/firmware.h>
#include <linux/firmware/qcom/qcom_scm.h>
#include <linux/interconnect.h>
#include <linux/iosys-map.h>
#include <linux/memremap.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/soc/qcom/mdt_loader.h>

#include <linux/ion_kernel.h>
#include <linux/msm-bus.h>
#include <soc/qcom/subsystem_restart.h>

#include "msm_vidc_debug.h"
#include "vid66.h"

#define VENUS_PAS_ID	9

/* memory chips, from the boot loader */
int of_fdt_get_ddrrank(int channel)
{
	struct device_node *np = of_find_node_by_path("/memory");
	char name[] = "ddr_device_rank_ch ";
	u32 rank;
	int rc;

	if (!np)
		return -ENOENT;
	snprintf(name, sizeof(name), "ddr_device_rank_ch%d", channel);
	rc = of_property_read_u32(np, name, &rank);
	of_node_put(np);

	return rc ? -ENOENT : rank;
}

/* bandwidth */
struct msm_bus_client_handle {
	struct icc_path *path;
};

struct msm_bus_client_handle *vid66_bus_get(struct device *dev, const char *name)
{
	struct msm_bus_client_handle *cl;
	struct icc_path *path;

	path = of_icc_get(dev, name);
	if (IS_ERR_OR_NULL(path))
		return ERR_PTR(path ? PTR_ERR(path) : -ENODEV);

	cl = kzalloc(sizeof(*cl), GFP_KERNEL);
	if (!cl) {
		icc_put(path);
		return ERR_PTR(-ENOMEM);
	}
	cl->path = path;

	return cl;
}

int msm_bus_scale_update_bw(struct msm_bus_client_handle *cl, u64 ab, u64 ib)
{
	if (!cl)
		return -EINVAL;

	return icc_set_bw(cl->path, Bps_to_icc(ab), Bps_to_icc(ib));
}

void msm_bus_scale_unregister(struct msm_bus_client_handle *cl)
{
	if (IS_ERR_OR_NULL(cl))
		return;

	icc_put(cl->path);
	kfree(cl);
}

/* firmware */
static struct device *vid66_dev;

void vid66_set_device(struct device *dev)
{
	vid66_dev = dev;
}

void *subsystem_get_with_fwname(const char *name, const char *fw_name)
{
	const struct firmware *mdt;
	struct device_node *np;
	struct resource r;
	char file[32];
	void *va;
	int rc;

	if (!vid66_dev)
		return ERR_PTR(-ENODEV);

	np = of_parse_phandle(vid66_dev->of_node, "memory-region", 0);
	if (!np)
		return ERR_PTR(-ENODEV);
	rc = of_address_to_resource(np, 0, &r);
	of_node_put(np);
	if (rc)
		return ERR_PTR(rc);

	snprintf(file, sizeof(file), "%s.mdt", fw_name);
	rc = request_firmware(&mdt, file, vid66_dev);
	if (rc)
		return ERR_PTR(rc);

	va = memremap(r.start, resource_size(&r), MEMREMAP_WC);
	if (!va) {
		rc = -ENOMEM;
		goto release;
	}

	rc = qcom_mdt_load(vid66_dev, mdt, file, VENUS_PAS_ID, va, r.start,
			   resource_size(&r), NULL);
	memunmap(va);
	if (rc)
		goto release;

	rc = qcom_scm_pas_auth_and_reset(VENUS_PAS_ID);
	if (!rc)
		dev_info(vid66_dev, "%s is running\n", name);
release:
	release_firmware(mdt);
	if (rc) {
		dev_err(vid66_dev, "%s did not start: %d\n", name, rc);
		return ERR_PTR(rc);
	}

	return vid66_dev;
}

void subsystem_put(void *subsystem)
{
	int rc;

	if (IS_ERR_OR_NULL(subsystem))
		return;

	rc = qcom_scm_pas_shutdown(VENUS_PAS_ID);
	if (rc)
		dev_err(vid66_dev, "the firmware did not stop: %d\n", rc);
}

/* buffers */
struct dma_buf *ion_alloc(size_t len, unsigned int heap_id_mask,
			  unsigned int flags)
{
	const char *name = "qcom,system";
	struct dma_heap *heap;
	struct dma_buf *buf;

	if (flags & ION_FLAG_SECURE)
		return ERR_PTR(-EOPNOTSUPP);
	if (!(flags & ION_FLAG_CACHED))
		name = "qcom,system-uncached";

	heap = dma_heap_find(name);
	if (!heap)
		return ERR_PTR(-ENODEV);
	buf = dma_heap_buffer_alloc(heap, PAGE_ALIGN(len), O_RDWR | O_CLOEXEC, 0);
	dma_heap_put(heap);

	return buf;
}

int vid66_buf_get_flags(struct dma_buf *buf, unsigned long *flags)
{
	/* a heap is either cached or not, and the buffer has the name of the heap */
	*flags = buf->exp_name && strstr(buf->exp_name, "uncached") ? 0 :
		ION_FLAG_CACHED;
	return 0;
}

void *vid66_buf_vmap(struct dma_buf *buf)
{
	struct iosys_map map;

	if (dma_buf_vmap_unlocked(buf, &map))
		return NULL;

	return map.vaddr;
}

void vid66_buf_vunmap(struct dma_buf *buf, void *vaddr)
{
	struct iosys_map map = IOSYS_MAP_INIT_VADDR(vaddr);

	dma_buf_vunmap_unlocked(buf, &map);
}
