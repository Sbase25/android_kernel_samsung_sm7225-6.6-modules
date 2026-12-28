/* SPDX-License-Identifier: GPL-2.0-only */
/* Loading of the firmware of the video core */
#ifndef __A52_SUBSYSTEM_RESTART_H
#define __A52_SUBSYSTEM_RESTART_H

void *subsystem_get_with_fwname(const char *name, const char *fw_name);
void subsystem_put(void *subsystem);

#endif
