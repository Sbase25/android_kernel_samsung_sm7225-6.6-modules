/* SPDX-License-Identifier: GPL-2.0-only */
/* The flash light is a part of the charger chip */
#ifndef __A52_SM5714_FLED_H
#define __A52_SM5714_FLED_H

enum sm5714_fled_mode {
	SM5714_FLED_MODE_OFF = 1,
	SM5714_FLED_MODE_MAIN_FLASH,
	SM5714_FLED_MODE_TORCH_FLASH,
	SM5714_FLED_MODE_PREPARE_FLASH,
	SM5714_FLED_MODE_CLOSE_FLASH,
	SM5714_FLED_MODE_PRE_FLASH,
	SM5714_FLED_MODE_MAX,
};

int32_t sm5714_fled_mode_ctrl(int state, uint32_t brightness);

#endif
