// SPDX-License-Identifier: GPL-2.0-only
/*
 * One module out of the camera drivers of the 4.19 vendor kernel. Generated in
 * the order in which that kernel started them.
 */
#include <linux/init.h>
#include <linux/device/driver.h>
#include <linux/module.h>
#include <linux/dma-buf.h>

#undef module_init
#undef module_exit
#define module_init(initfn) \
	static inline initcall_t __maybe_unused __inittest(void) { return initfn; } \
	int init_module(void) __copy(initfn) __attribute__((alias(#initfn))); \
	___ADDRESSABLE(init_module, __initdata);
#define module_exit(exitfn) \
	static inline exitcall_t __maybe_unused __exittest(void) { return exitfn; } \
	void cleanup_module(void) __copy(exitfn) __attribute__((alias(#exitfn))); \
	___ADDRESSABLE(cleanup_module, __exitdata);

int __init cam66_i_cam66_init(void);
int __init cam66_i_cam_req_mgr_init(void);
int __init cam66_i_cam_sync_init(void);
int __init cam66_i_cam_smmu_init_module(void);
int __init cam66_i_cam_cpas_dev_init_module(void);
int __init cam66_i_cam_cdm_intf_init_module(void);
int __init cam66_i_cam_hw_cdm_init_module(void);
int __init cam66_i_cam_ife_csid17x_init_module(void);
int __init cam66_i_cam_ife_csid_lite_init_module(void);
int __init cam66_i_cam_vfe_init_module(void);
int __init cam66_i_cam_isp_dev_init_module(void);
int __init cam66_i_cam_res_mgr_init(void);
int __init cam66_i_cam_sysfs_init(void);
int __init cam66_i_cam_cci_init_module(void);
int __init cam66_i_cam_csiphy_init_module(void);
int __init cam66_i_cam_actuator_driver_init(void);
int __init cam66_i_cam_sensor_driver_init(void);
int __init cam66_i_cam_eeprom_driver_init(void);
int __init cam66_i_cam_ois_driver_init(void);
int __init cam66_i_cam66_fled_init(void);
int __init cam66_i_cam_flash_init_module(void);
int __init cam66_i_cam_a5_init_module(void);
int __init cam66_i_cam_ipe_init_module(void);
int __init cam66_i_cam_bps_init_module(void);
int __init cam66_i_cam_icp_init_module(void);
int __init cam66_i_cam_jpeg_enc_init_module(void);
int __init cam66_i_cam_jpeg_dma_init_module(void);
int __init cam66_i_cam_jpeg_dev_init_module(void);
int __init cam66_i_cam_fd_hw_init_module(void);
int __init cam66_i_cam_fd_dev_init_module(void);
int __init cam66_i_cam_lrme_hw_init_module(void);
int __init cam66_i_cam_lrme_dev_init_module(void);
int __init cam66_i_cam_custom_hw_sub_module_init(void);
int __init cam66_i_cam_custom_csid_driver_init(void);
int __init cam66_i_cam_custom_dev_init_module(void);
int __init cam66_l_cam_req_mgr_late_init(void);
int __init cam66_l_cam_cci_late_init(void);
void cam66_e_cam66_exit(void);
void cam66_e_cam_req_mgr_exit(void);
void cam66_e_cam_sync_exit(void);
void cam66_e_cam_smmu_exit_module(void);
void cam66_e_cam_cpas_dev_exit_module(void);
void cam66_e_cam_cdm_intf_exit_module(void);
void cam66_e_cam_hw_cdm_exit_module(void);
void cam66_e_cam_ife_csid17x_exit_module(void);
void cam66_e_cam_ife_csid_lite_exit_module(void);
void cam66_e_cam_vfe_exit_module(void);
void cam66_e_cam_isp_dev_exit_module(void);
void cam66_e_cam_res_mgr_exit(void);
void cam66_e_cam_cci_exit_module(void);
void cam66_e_cam_csiphy_exit_module(void);
void cam66_e_cam_actuator_driver_exit(void);
void cam66_e_cam_sensor_driver_exit(void);
void cam66_e_cam_eeprom_driver_exit(void);
void cam66_e_cam_ois_driver_exit(void);
void cam66_e_cam66_fled_exit(void);
void cam66_e_cam_flash_exit_module(void);
void cam66_e_cam_a5_exit_module(void);
void cam66_e_cam_ipe_exit_module(void);
void cam66_e_cam_bps_exit_module(void);
void cam66_e_cam_icp_exit_module(void);
void cam66_e_cam_jpeg_enc_exit_module(void);
void cam66_e_cam_jpeg_dma_exit_module(void);
void cam66_e_cam_jpeg_dev_exit_module(void);
void cam66_e_cam_fd_hw_exit_module(void);
void cam66_e_cam_fd_dev_exit_module(void);
void cam66_e_cam_lrme_hw_exit_module(void);
void cam66_e_cam_lrme_dev_exit_module(void);
void cam66_e_cam_custom_hw_sub_module_exit(void);
void cam66_e_cam_custom_csid_driver_exit(void);
void cam66_e_cam_custom_dev_exit_module(void);

static const struct {
	int (*init)(void);
	void (*exit)(void);
} cam_drivers[] = {
	{ cam66_i_cam66_init, cam66_e_cam66_exit },
	{ cam66_i_cam_req_mgr_init, cam66_e_cam_req_mgr_exit },
	{ cam66_i_cam_sync_init, cam66_e_cam_sync_exit },
	{ cam66_i_cam_smmu_init_module, cam66_e_cam_smmu_exit_module },
	{ cam66_i_cam_cpas_dev_init_module, cam66_e_cam_cpas_dev_exit_module },
	{ cam66_i_cam_cdm_intf_init_module, cam66_e_cam_cdm_intf_exit_module },
	{ cam66_i_cam_hw_cdm_init_module, cam66_e_cam_hw_cdm_exit_module },
	{ cam66_i_cam_ife_csid17x_init_module, cam66_e_cam_ife_csid17x_exit_module },
	{ cam66_i_cam_ife_csid_lite_init_module, cam66_e_cam_ife_csid_lite_exit_module },
	{ cam66_i_cam_vfe_init_module, cam66_e_cam_vfe_exit_module },
	{ cam66_i_cam_isp_dev_init_module, cam66_e_cam_isp_dev_exit_module },
	{ cam66_i_cam_res_mgr_init, cam66_e_cam_res_mgr_exit },
	{ cam66_i_cam_sysfs_init, NULL },
	{ cam66_i_cam_cci_init_module, cam66_e_cam_cci_exit_module },
	{ cam66_i_cam_csiphy_init_module, cam66_e_cam_csiphy_exit_module },
	{ cam66_i_cam_actuator_driver_init, cam66_e_cam_actuator_driver_exit },
	{ cam66_i_cam_sensor_driver_init, cam66_e_cam_sensor_driver_exit },
	{ cam66_i_cam_eeprom_driver_init, cam66_e_cam_eeprom_driver_exit },
	{ cam66_i_cam_ois_driver_init, cam66_e_cam_ois_driver_exit },
	{ cam66_i_cam66_fled_init, cam66_e_cam66_fled_exit },
	{ cam66_i_cam_flash_init_module, cam66_e_cam_flash_exit_module },
	{ cam66_i_cam_a5_init_module, cam66_e_cam_a5_exit_module },
	{ cam66_i_cam_ipe_init_module, cam66_e_cam_ipe_exit_module },
	{ cam66_i_cam_bps_init_module, cam66_e_cam_bps_exit_module },
	{ cam66_i_cam_icp_init_module, cam66_e_cam_icp_exit_module },
	{ cam66_i_cam_jpeg_enc_init_module, cam66_e_cam_jpeg_enc_exit_module },
	{ cam66_i_cam_jpeg_dma_init_module, cam66_e_cam_jpeg_dma_exit_module },
	{ cam66_i_cam_jpeg_dev_init_module, cam66_e_cam_jpeg_dev_exit_module },
	{ cam66_i_cam_fd_hw_init_module, cam66_e_cam_fd_hw_exit_module },
	{ cam66_i_cam_fd_dev_init_module, cam66_e_cam_fd_dev_exit_module },
	{ cam66_i_cam_lrme_hw_init_module, cam66_e_cam_lrme_hw_exit_module },
	{ cam66_i_cam_lrme_dev_init_module, cam66_e_cam_lrme_dev_exit_module },
	{ cam66_i_cam_custom_hw_sub_module_init, cam66_e_cam_custom_hw_sub_module_exit },
	{ cam66_i_cam_custom_csid_driver_init, cam66_e_cam_custom_csid_driver_exit },
	{ cam66_i_cam_custom_dev_init_module, cam66_e_cam_custom_dev_exit_module },
};

static void cam_stop(int n)
{
	while (--n >= 0)
		if (cam_drivers[n].exit)
			cam_drivers[n].exit();
}

static int cam_tot = ARRAY_SIZE(cam_drivers);
module_param_named(tot, cam_tot, int, 0444);

static int __init camera_init(void)
{
	int i, rc;

	/* the clocks and power switches may have been added just now */
	wait_for_device_probe();

	for (i = 0; i < min_t(int, cam_tot, ARRAY_SIZE(cam_drivers)); i++) {
		if (cam_tot < 100 && cam_tot != ARRAY_SIZE(cam_drivers))
			pr_info("camera: %d %ps\n", i, cam_drivers[i].init);
		rc = cam_drivers[i].init();
		if (rc) {
			pr_err("camera: %ps failed: %d\n", cam_drivers[i].init, rc);
			cam_stop(i);
			return rc;
		}
	}

	if (i < ARRAY_SIZE(cam_drivers))
		return 0;

	/* the drivers above make their devices when this is called */
	rc = cam66_l_cam_req_mgr_late_init();
	if (rc)
		pr_err("camera: cam_req_mgr_late_init: %d\n", rc);
	rc = cam66_l_cam_cci_late_init();
	if (rc)
		pr_err("camera: cam_cci_late_init: %d\n", rc);

	return 0;
}

static void __exit camera_exit(void)
{
	cam_stop(ARRAY_SIZE(cam_drivers));
}

module_init(camera_init);
module_exit(camera_exit);
MODULE_DESCRIPTION("Camera drivers of the Galaxy A52 5G");
MODULE_LICENSE("GPL");
MODULE_IMPORT_NS(DMA_BUF);
MODULE_IMPORT_NS(VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver);
