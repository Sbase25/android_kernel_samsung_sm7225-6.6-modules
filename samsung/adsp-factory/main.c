// SPDX-License-Identifier: GPL-2.0-only
/*
 * Samsung's link between the sensor hub's service (factory.ssc) and sysfs:
 * calibration of the accelerometer, self tests, states of charger and motor.
 */
#include "adsp.h"

static const struct {
	int (*init)(void);
	void (*exit)(void);
} parts[] = {
	{ sensors_class_init, sensors_class_exit },
	{ factory_adsp_init, factory_adsp_exit },
	{ core_factory_init, core_factory_exit },
	{ lsm6dso_accel_factory_init, lsm6dso_accel_factory_exit },
	{ lsm6dso_gyro_factory_init, lsm6dso_gyro_factory_exit },
	{ stk33617_light_factory_init, stk33617_light_factory_exit },
	{ ak09918_factory_init, ak09918_factory_exit },
	{ flip_cover_detector_factory_init, flip_cover_detector_factory_exit },
};

static int __init adsp_factory_init(void)
{
	int i, ret;

	for (i = 0; i < ARRAY_SIZE(parts); i++) {
		ret = parts[i].init();
		if (ret) {
			while (i--)
				parts[i].exit();
			return ret;
		}
	}

	return 0;
}
module_init(adsp_factory_init);

static void __exit adsp_factory_exit(void)
{
	int i = ARRAY_SIZE(parts);

	while (i--)
		parts[i].exit();
}
module_exit(adsp_factory_exit);

MODULE_DESCRIPTION("Samsung's sensor factory interface");
MODULE_LICENSE("GPL");
MODULE_IMPORT_NS(VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver);
