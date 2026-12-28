/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * The platform drivers of the 4.19 audio tree hang their work on the PCM and
 * compress ops of ALSA and on calls that ASoC no longer has. This brings those
 * over to the calls of a component, so that the drivers can stay as they are.
 */
#ifndef _MSM_PCM_COMPONENT_H
#define _MSM_PCM_COMPONENT_H

#include <linux/device.h>
#include <sound/pcm.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>
#include <sound/compress_driver.h>

#ifndef PCM_RUNTIME_CHECK
#define PCM_RUNTIME_CHECK(sub) snd_BUG_ON(!(sub) || !(sub)->runtime)
#endif

struct msm_pcm_ops {
	int (*open)(struct snd_pcm_substream *substream);
	int (*close)(struct snd_pcm_substream *substream);
	int (*ioctl)(struct snd_pcm_substream *substream, unsigned int cmd,
		     void *arg);
	int (*compat_ioctl)(struct snd_pcm_substream *substream,
			    unsigned int cmd, void *arg);
	int (*hw_params)(struct snd_pcm_substream *substream,
			 struct snd_pcm_hw_params *params);
	int (*hw_free)(struct snd_pcm_substream *substream);
	int (*prepare)(struct snd_pcm_substream *substream);
	int (*trigger)(struct snd_pcm_substream *substream, int cmd);
	snd_pcm_uframes_t (*pointer)(struct snd_pcm_substream *substream);
	int (*copy_user)(struct snd_pcm_substream *substream, int channel,
			 unsigned long pos, void __user *buf,
			 unsigned long bytes);
	int (*mmap)(struct snd_pcm_substream *substream,
		    struct vm_area_struct *vma);
};

struct msm_compr_ops {
	int (*open)(struct snd_compr_stream *stream);
	int (*free)(struct snd_compr_stream *stream);
	int (*set_params)(struct snd_compr_stream *stream,
			  struct snd_compr_params *params);
	int (*get_params)(struct snd_compr_stream *stream,
			  struct snd_codec *params);
	int (*set_metadata)(struct snd_compr_stream *stream,
			    struct snd_compr_metadata *metadata);
	int (*get_metadata)(struct snd_compr_stream *stream,
			    struct snd_compr_metadata *metadata);
	int (*set_next_track_param)(struct snd_compr_stream *stream,
				    union snd_codec_options *codec_options);
	int (*trigger)(struct snd_compr_stream *stream, int cmd);
	int (*pointer)(struct snd_compr_stream *stream,
		       struct snd_compr_tstamp *tstamp);
	int (*copy)(struct snd_compr_stream *stream, char __user *buf,
		    size_t count);
	int (*ack)(struct snd_compr_stream *stream, size_t bytes);
	int (*get_caps)(struct snd_compr_stream *stream,
			struct snd_compr_caps *caps);
	int (*get_codec_caps)(struct snd_compr_stream *stream,
			      struct snd_compr_codec_caps *codec);
};

struct msm_pcm_component {
	struct snd_soc_component_driver drv;
	const struct msm_pcm_ops *ops;
	const struct msm_compr_ops *compr_ops;
	int (*pcm_new)(struct snd_soc_pcm_runtime *rtd);
	void (*pcm_free)(struct snd_pcm *pcm);
	snd_pcm_sframes_t (*delay_blk)(struct snd_pcm_substream *substream,
				       struct snd_soc_dai *dai);

	struct snd_compress_ops cops;	/* filled in on registering */
};

int msm_pcm_register_component(struct device *dev, struct msm_pcm_component *comp);

/* PCM volume control */
struct snd_pcm_volume_elem {
	int volume;
};

struct snd_pcm_volume {
	struct snd_pcm *pcm;
	int stream;
	struct snd_kcontrol *kctl;
	const struct snd_pcm_volume_elem *volume;
	int max_length;
	void *private_data;
};

int snd_pcm_add_volume_ctls(struct snd_pcm *pcm, int stream,
			    const struct snd_pcm_volume_elem *volume,
			    int max_length, unsigned long private_value,
			    struct snd_pcm_volume **info_ret);

/* PCM user control */
struct snd_pcm_usr_elem {
	int val[128];
};

struct snd_pcm_usr {
	struct snd_pcm *pcm;
	int stream;
	struct snd_kcontrol *kctl;
	const struct snd_pcm_usr_elem *usr;
	int max_length;
	void *private_data;
};

int snd_pcm_add_usr_ctls(struct snd_pcm *pcm, int stream,
			 const struct snd_pcm_usr_elem *usr,
			 int max_length, int max_control_str_len,
			 unsigned long private_value,
			 struct snd_pcm_usr **info_ret);

#endif
