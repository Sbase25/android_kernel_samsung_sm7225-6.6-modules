// SPDX-License-Identifier: GPL-2.0-only
/*
 * What the camera drivers of the 4.19 vendor kernel need and later kernels no
 * longer have: bandwidth votes by client number, ION and the power switches of
 * the camera as regulators.
 */
#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#include <linux/interconnect.h>
#include <linux/ion_kernel.h>
#include <linux/iosys-map.h>
#include <linux/module.h>
#include <linux/msm-bus.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_domain.h>
#include <linux/pm_runtime.h>
#include <linux/regulator/driver.h>
#include <linux/regulator/of_regulator.h>
#include <linux/remoteproc/qcom_rproc.h>
#include "cam_cx_ipeak.h"

/* the board revision, that was an early parameter of the kernel */
unsigned int cam66_board_rev(void)
{
	static const char key[] = "androidboot.revision=";
	const char *args = NULL, *p;
	unsigned int rev = 0;

	if (!of_chosen || of_property_read_string(of_chosen, "bootargs", &args))
		return 0;
	p = strstr(args, key);
	if (p)
		rev = simple_strtoul(p + strlen(key), NULL, 0);

	return rev;
}

/* bandwidth */
#define CAM66_MAX_CLIENTS	32

static struct {
	struct msm_bus_scale_pdata *pdata;
	struct icc_path *path;
} cam66_bus[CAM66_MAX_CLIENTS];
static DEFINE_MUTEX(cam66_bus_lock);

struct msm_bus_scale_pdata *msm_bus_pdata_from_node(struct platform_device *pdev,
						    struct device_node *np)
{
	struct msm_bus_scale_pdata *pdata;
	u32 cases, paths, v[4];
	int i;

	if (of_property_read_u32(np, "qcom,msm-bus,num-cases", &cases) ||
	    of_property_read_u32(np, "qcom,msm-bus,num-paths", &paths) ||
	    !cases || paths != 1)
		return NULL;

	pdata = devm_kzalloc(&pdev->dev, sizeof(*pdata), GFP_KERNEL);
	if (!pdata)
		return NULL;

	pdata->dev = &pdev->dev;
	pdata->num_usecases = cases;
	if (of_property_read_string(np, "qcom,msm-bus,name", &pdata->name))
		return NULL;

	pdata->usecase = devm_kcalloc(&pdev->dev, cases, sizeof(*pdata->usecase),
				      GFP_KERNEL);
	if (!pdata->usecase)
		return NULL;

	for (i = 0; i < cases; i++) {
		struct msm_bus_vectors *vec;
		int k;

		vec = devm_kzalloc(&pdev->dev, sizeof(*vec), GFP_KERNEL);
		if (!vec)
			return NULL;
		for (k = 0; k < 4; k++)
			if (of_property_read_u32_index(np, "qcom,msm-bus,vectors-KBps",
						       i * 4 + k, &v[k]))
				return NULL;
		vec->src = v[0];
		vec->dst = v[1];
		vec->ab = (u64)v[2] * 1000;
		vec->ib = (u64)v[3] * 1000;
		pdata->usecase[i].num_paths = 1;
		pdata->usecase[i].vectors = vec;
	}

	return pdata;
}

uint32_t msm_bus_scale_register_client(struct msm_bus_scale_pdata *pdata)
{
	struct icc_path *path;
	int i;

	path = of_icc_get(pdata->dev, pdata->name);
	if (IS_ERR_OR_NULL(path)) {
		dev_err(pdata->dev, "no interconnect path %s: %ld\n",
			pdata->name, PTR_ERR(path));
		return 0;
	}

	mutex_lock(&cam66_bus_lock);
	for (i = 1; i < CAM66_MAX_CLIENTS; i++) {
		if (cam66_bus[i].pdata)
			continue;
		cam66_bus[i].pdata = pdata;
		cam66_bus[i].path = path;
		mutex_unlock(&cam66_bus_lock);
		return i;
	}
	mutex_unlock(&cam66_bus_lock);

	icc_put(path);
	return 0;
}

int msm_bus_scale_client_update_request(uint32_t cl, unsigned int index)
{
	struct msm_bus_vectors *vec;

	if (!cl || cl >= CAM66_MAX_CLIENTS || !cam66_bus[cl].pdata ||
	    index >= cam66_bus[cl].pdata->num_usecases)
		return -EINVAL;

	vec = cam66_bus[cl].pdata->usecase[index].vectors;
	return icc_set_bw(cam66_bus[cl].path, Bps_to_icc(vec->ab),
			  Bps_to_icc(vec->ib));
}

void msm_bus_scale_unregister_client(uint32_t cl)
{
	if (!cl || cl >= CAM66_MAX_CLIENTS || !cam66_bus[cl].pdata)
		return;

	mutex_lock(&cam66_bus_lock);
	icc_set_bw(cam66_bus[cl].path, 0, 0);
	icc_put(cam66_bus[cl].path);
	cam66_bus[cl].path = NULL;
	cam66_bus[cl].pdata = NULL;
	mutex_unlock(&cam66_bus_lock);
}

/*
 * The stabiliser of the lens gets the gyroscope from the sensor processor and
 * has to be told when that one starts again.
 */
struct ois_sensor_interface {
	void *core;
	void (*ois_func)(void *);
};

int ois_reset_register(struct ois_sensor_interface *ois);

static struct ois_sensor_interface cam66_ois;
static void *cam66_ssr;

static int cam66_ssr_event(struct notifier_block *nb, unsigned long event, void *data)
{
	if (event == QCOM_SSR_AFTER_SHUTDOWN && cam66_ois.core && cam66_ois.ois_func)
		cam66_ois.ois_func(cam66_ois.core);
	return NOTIFY_OK;
}

static struct notifier_block cam66_ssr_nb = {
	.notifier_call = cam66_ssr_event,
};

int ois_reset_register(struct ois_sensor_interface *ois)
{
	cam66_ois = *ois;
	if (!cam66_ssr) {
		cam66_ssr = qcom_register_ssr_notifier("lpass", &cam66_ssr_nb);
		if (IS_ERR(cam66_ssr))
			cam66_ssr = NULL;
	}
	return 0;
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

int cam66_buf_get_flags(struct dma_buf *buf, unsigned long *flags)
{
	/* a heap is either cached or not, and the buffer has the name of the heap */
	*flags = buf->exp_name && strstr(buf->exp_name, "uncached") ? 0 :
		ION_FLAG_CACHED;
	return 0;
}

int cam66_buf_kmap(struct dma_buf *buf, void **vaddr)
{
	struct iosys_map map;
	int rc;

	rc = dma_buf_vmap_unlocked(buf, &map);
	if (rc)
		return rc;
	*vaddr = map.vaddr;
	return 0;
}

void cam66_buf_kunmap(struct dma_buf *buf, void *vaddr)
{
	struct iosys_map map = IOSYS_MAP_INIT_VADDR(vaddr);

	dma_buf_vunmap_unlocked(buf, &map);
}

static int __init cam66_init(void)
{
	return cam_cx_init();
}

static void __exit cam66_exit(void)
{
	if (cam66_ssr)
		qcom_unregister_ssr_notifier(cam66_ssr, &cam66_ssr_nb);
	cam_cx_exit();
}

module_init(cam66_init);
module_exit(cam66_exit);
