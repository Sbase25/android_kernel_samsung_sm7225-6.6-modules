/* SPDX-License-Identifier: GPL-2.0-only */
/* This phone has no smart amplifiers of Qualcomm on its SoundWire bus. */
#ifndef _WSA_NONE_H
#define _WSA_NONE_H

#define WSA881X_MAX_SWR_PORTS	4

static inline int wsa881x_set_channel_map(struct snd_soc_component *component,
					  u8 *port, u8 num_port, unsigned int *ch_mask,
					  unsigned int *ch_rate, u8 *port_type)
{
	return -ENODEV;
}

static inline int wsa883x_set_channel_map(struct snd_soc_component *component,
					  u8 *port, u8 num_port, unsigned int *ch_mask,
					  unsigned int *ch_rate, u8 *port_type)
{
	return -ENODEV;
}

static inline int wsa881x_codec_info_create_codec_entry(struct snd_info_entry *root,
							struct snd_soc_component *component)
{
	return -ENODEV;
}

static inline int wsa883x_codec_info_create_codec_entry(struct snd_info_entry *root,
							struct snd_soc_component *component)
{
	return -ENODEV;
}

static inline int wsa883x_codec_get_dev_num(struct snd_soc_component *component)
{
	return -ENODEV;
}

#endif
