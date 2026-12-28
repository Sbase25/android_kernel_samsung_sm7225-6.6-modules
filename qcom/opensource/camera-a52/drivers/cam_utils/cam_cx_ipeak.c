// SPDX-License-Identifier: GPL-2.0-only
/*
 * Voltage of the camera clocks.
 *
 * The clock driver of the 4.19 kernel raised the voltage of the CX rail for each
 * clock rate, later kernels leave that to the user of a clock. The rates in the
 * device tree come with the voltage level they are made for, so ask for the
 * highest level any of the camera blocks runs at.
 *
 * It takes the place of the peak current vote of the 4.19 driver, which is
 * called with the level of each block already.
 */

#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_domain.h>
#include <linux/pm_runtime.h>
#include <dt-bindings/power/qcom-rpmpd.h>

#include "cam_cx_ipeak.h"
#include "cam_soc_util.h"
#include "cam_debug_util.h"

static const unsigned int cx_corner[CAM_MAX_VOTE] = {
	[CAM_MINSVS_VOTE] = RPMH_REGULATOR_LEVEL_MIN_SVS,
	[CAM_LOWSVS_VOTE] = RPMH_REGULATOR_LEVEL_LOW_SVS,
	[CAM_SVS_VOTE] = RPMH_REGULATOR_LEVEL_SVS,
	[CAM_SVSL1_VOTE] = RPMH_REGULATOR_LEVEL_SVS_L1,
	[CAM_NOMINAL_VOTE] = RPMH_REGULATOR_LEVEL_NOM,
	[CAM_NOMINALL1_VOTE] = RPMH_REGULATOR_LEVEL_NOM_L1,
	[CAM_TURBO_VOTE] = RPMH_REGULATOR_LEVEL_TURBO,
};

static DEFINE_MUTEX(cx_lock);
static struct device *cx_dev;
static int cx_users[CAM_MAX_VOTE];
static int cx_level;

static int cam_cx_apply(void)
{
	int level = CAM_MAX_VOTE - 1, rc = 0;

	while (level > CAM_SUSPEND_VOTE && !cx_users[level])
		level--;
	/* PLL1 needs this much as soon as anything runs from it */
	if (level > CAM_SUSPEND_VOTE && level < CAM_SVS_VOTE)
		level = CAM_SVS_VOTE;
	if (level == cx_level || !cx_dev)
		return 0;

	if (!cx_level) {
		rc = pm_runtime_resume_and_get(cx_dev);
		if (rc)
			goto err;
	}
	rc = dev_pm_genpd_set_performance_state(cx_dev, cx_corner[level]);
	if (!level)
		pm_runtime_put_sync(cx_dev);
	if (rc)
		goto err;
	CAM_DBG(CAM_UTIL, "CX level %d -> %d", cx_level, level);
	cx_level = level;

	return 0;
err:
	CAM_ERR(CAM_UTIL, "CX level %d -> %d failed: %d", cx_level, level, rc);
	return rc;
}

static int cam_cx_vote(struct cam_hw_soc_info *soc_info, int level)
{
	int rc = 0;

	if (level < CAM_SUSPEND_VOTE || level >= CAM_MAX_VOTE)
		return -EINVAL;

	mutex_lock(&cx_lock);
	if (level != soc_info->cam_cx_ipeak_bit) {
		cx_users[soc_info->cam_cx_ipeak_bit]--;
		cx_users[level]++;
		soc_info->cam_cx_ipeak_bit = level;
		rc = cam_cx_apply();
	}
	mutex_unlock(&cx_lock);

	return rc;
}

int cam_cx_ipeak_register_cx_ipeak(struct cam_hw_soc_info *soc_info)
{
	soc_info->cam_cx_ipeak_enable = true;
	soc_info->cam_cx_ipeak_bit = CAM_SUSPEND_VOTE;

	return 0;
}

/* before the clocks change: only a higher level counts yet */
int cam_cx_ipeak_update_vote_cx_ipeak(struct cam_hw_soc_info *soc_info,
	int32_t apply_level)
{
	if (apply_level <= soc_info->cam_cx_ipeak_bit)
		return 0;

	return cam_cx_vote(soc_info, apply_level);
}

/* after the clocks changed */
int cam_cx_ipeak_settle_cx_ipeak(struct cam_hw_soc_info *soc_info,
	int32_t apply_level)
{
	return cam_cx_vote(soc_info, apply_level);
}

int cam_cx_ipeak_unvote_cx_ipeak(struct cam_hw_soc_info *soc_info)
{
	return cam_cx_vote(soc_info, CAM_SUSPEND_VOTE);
}

static int cam_cx_probe(struct platform_device *pdev)
{
	if (!pdev->dev.pm_domain)
		return dev_err_probe(&pdev->dev, -EPROBE_DEFER,
				     "no power domain\n");

	pm_runtime_enable(&pdev->dev);
	mutex_lock(&cx_lock);
	cx_dev = &pdev->dev;
	cam_cx_apply();
	mutex_unlock(&cx_lock);

	return 0;
}

static int cam_cx_remove(struct platform_device *pdev)
{
	mutex_lock(&cx_lock);
	if (cx_level) {
		dev_pm_genpd_set_performance_state(cx_dev, 0);
		pm_runtime_put_sync(cx_dev);
		cx_level = 0;
	}
	cx_dev = NULL;
	mutex_unlock(&cx_lock);
	pm_runtime_disable(&pdev->dev);

	return 0;
}

static const struct of_device_id cam_cx_match[] = {
	{ .compatible = "samsung,a52-cam-cx" },
	{ }
};

static struct platform_driver cam_cx_driver = {
	.probe = cam_cx_probe,
	.remove = cam_cx_remove,
	.driver = {
		.name = "cam-cx",
		.of_match_table = cam_cx_match,
	},
};

int cam_cx_init(void)
{
	return platform_driver_register(&cam_cx_driver);
}

void cam_cx_exit(void)
{
	platform_driver_unregister(&cam_cx_driver);
}
