// SPDX-License-Identifier: GPL-2.0-only
/*
 * Runs the platform drivers of the 4.19 audio tree on newer kernels, see
 * msm-pcm-component.h. The controls at the end come from sound/core/pcm_lib.c
 * of the 4.19 kernel of Qualcomm.
 */
#include <linux/compat.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/uio.h>
#include <sound/control.h>
#include <asoc/msm-pcm-component.h>

/* in ms, the shortest wait of sound/core/pcm_lib.c in the 4.19 kernel of Samsung */
#define MSM_PCM_WAIT_MS	1000

static const struct msm_pcm_component *to_msm(struct snd_soc_component *component)
{
	return container_of(component->driver, struct msm_pcm_component, drv);
}

static int msm_c_open(struct snd_soc_component *component,
		      struct snd_pcm_substream *substream)
{
	/*
	 * A stream stands still while the back end below it is switched, for
	 * example from the earpiece to the speaker, and that takes up to half a
	 * second. ALSA used to wait at least a second before it gave up, now it
	 * is only a little longer than the buffer. The audio HAL then gets -EIO,
	 * closes the stream and opens it again, which switches the back end once
	 * more.
	 */
	substream->wait_time = MSM_PCM_WAIT_MS;
	return to_msm(component)->ops->open(substream);
}

static int msm_c_close(struct snd_soc_component *component,
		       struct snd_pcm_substream *substream)
{
	int ret = to_msm(component)->ops->close(substream);

	/*
	 * The drivers let dma_buffer point to a buffer of their own, and that is
	 * gone now. ALSA would free it once more together with the sound card.
	 */
	memset(&substream->dma_buffer, 0, sizeof(substream->dma_buffer));
	return ret;
}

static int msm_c_ioctl(struct snd_soc_component *component,
		       struct snd_pcm_substream *substream, unsigned int cmd,
		       void *arg)
{
	const struct msm_pcm_ops *ops = to_msm(component)->ops;

	/* the calls of the drivers themselves, see snd_pcm_common_ioctl() */
	if (_IOC_TYPE(cmd) == 'U' && in_compat_syscall()) {
		if (!ops->compat_ioctl)
			return -ENOIOCTLCMD;
		return ops->compat_ioctl(substream, cmd, arg);
	}
	return ops->ioctl(substream, cmd, arg);
}

static int msm_c_hw_params(struct snd_soc_component *component,
			   struct snd_pcm_substream *substream,
			   struct snd_pcm_hw_params *params)
{
	return to_msm(component)->ops->hw_params(substream, params);
}

static int msm_c_hw_free(struct snd_soc_component *component,
			 struct snd_pcm_substream *substream)
{
	return to_msm(component)->ops->hw_free(substream);
}

static int msm_c_prepare(struct snd_soc_component *component,
			 struct snd_pcm_substream *substream)
{
	return to_msm(component)->ops->prepare(substream);
}

static int msm_c_trigger(struct snd_soc_component *component,
			 struct snd_pcm_substream *substream, int cmd)
{
	return to_msm(component)->ops->trigger(substream, cmd);
}

static snd_pcm_uframes_t msm_c_pointer(struct snd_soc_component *component,
				       struct snd_pcm_substream *substream)
{
	return to_msm(component)->ops->pointer(substream);
}

static int msm_c_copy(struct snd_soc_component *component,
		      struct snd_pcm_substream *substream, int channel,
		      unsigned long pos, struct iov_iter *iter,
		      unsigned long bytes)
{
	void __user *buf;
	int ret;

	/* the drivers copy by themselves, and only from or to user space */
	if (!iter_is_ubuf(iter))
		return -EINVAL;

	buf = iter->ubuf + iter->iov_offset;
	ret = to_msm(component)->ops->copy_user(substream, channel, pos, buf, bytes);
	if (ret >= 0)
		iov_iter_advance(iter, bytes);
	return ret;
}

static int msm_c_mmap(struct snd_soc_component *component,
		      struct snd_pcm_substream *substream,
		      struct vm_area_struct *vma)
{
	return to_msm(component)->ops->mmap(substream, vma);
}

static int msm_c_construct(struct snd_soc_component *component,
			   struct snd_soc_pcm_runtime *rtd)
{
	return to_msm(component)->pcm_new(rtd);
}

static void msm_c_destruct(struct snd_soc_component *component,
			   struct snd_pcm *pcm)
{
	to_msm(component)->pcm_free(pcm);
}

static int msm_co_open(struct snd_soc_component *component,
		       struct snd_compr_stream *stream)
{
	return to_msm(component)->compr_ops->open(stream);
}

static int msm_co_free(struct snd_soc_component *component,
		       struct snd_compr_stream *stream)
{
	return to_msm(component)->compr_ops->free(stream);
}

static int msm_co_set_params(struct snd_soc_component *component,
			     struct snd_compr_stream *stream,
			     struct snd_compr_params *params)
{
	return to_msm(component)->compr_ops->set_params(stream, params);
}

static int msm_co_get_params(struct snd_soc_component *component,
			     struct snd_compr_stream *stream,
			     struct snd_codec *params)
{
	return to_msm(component)->compr_ops->get_params(stream, params);
}

static int msm_co_set_metadata(struct snd_soc_component *component,
			       struct snd_compr_stream *stream,
			       struct snd_compr_metadata *metadata)
{
	return to_msm(component)->compr_ops->set_metadata(stream, metadata);
}

static int msm_co_get_metadata(struct snd_soc_component *component,
			       struct snd_compr_stream *stream,
			       struct snd_compr_metadata *metadata)
{
	return to_msm(component)->compr_ops->get_metadata(stream, metadata);
}

static int msm_co_set_next_track_param(struct snd_soc_component *component,
				       struct snd_compr_stream *stream,
				       union snd_codec_options *codec_options)
{
	return to_msm(component)->compr_ops->set_next_track_param(stream, codec_options);
}

static int msm_co_trigger(struct snd_soc_component *component,
			  struct snd_compr_stream *stream, int cmd)
{
	return to_msm(component)->compr_ops->trigger(stream, cmd);
}

static int msm_co_pointer(struct snd_soc_component *component,
			  struct snd_compr_stream *stream,
			  struct snd_compr_tstamp *tstamp)
{
	return to_msm(component)->compr_ops->pointer(stream, tstamp);
}

static int msm_co_copy(struct snd_soc_component *component,
		       struct snd_compr_stream *stream, char __user *buf,
		       size_t count)
{
	return to_msm(component)->compr_ops->copy(stream, buf, count);
}

static int msm_co_ack(struct snd_soc_component *component,
		      struct snd_compr_stream *stream, size_t bytes)
{
	return to_msm(component)->compr_ops->ack(stream, bytes);
}

static int msm_co_get_caps(struct snd_soc_component *component,
			   struct snd_compr_stream *stream,
			   struct snd_compr_caps *caps)
{
	return to_msm(component)->compr_ops->get_caps(stream, caps);
}

static int msm_co_get_codec_caps(struct snd_soc_component *component,
				 struct snd_compr_stream *stream,
				 struct snd_compr_codec_caps *codec)
{
	return to_msm(component)->compr_ops->get_codec_caps(stream, codec);
}

/*
 * The mixers of the drivers keep the number of a back end where ASoC expects a
 * register. ASoC used to pass over a component without registers in silence,
 * now it prints an error for each of the thousands of accesses.
 */
static unsigned int msm_c_read(struct snd_soc_component *component,
			       unsigned int reg)
{
	return 0;
}

static int msm_c_write(struct snd_soc_component *component, unsigned int reg,
		       unsigned int val)
{
	return 0;
}

/*
 * ASoC treats a callback that is there differently from one that is missing,
 * so only offer what the driver has.
 */
#define SET_OP(to, from, name, func) \
	do { \
		if ((from)->name) \
			(to)->name = func; \
	} while (0)

int msm_pcm_register_component(struct device *dev, struct msm_pcm_component *comp)
{
	struct snd_soc_component_driver *drv = &comp->drv;
	struct snd_compress_ops *cops = &comp->cops;

	if (comp->ops) {
		SET_OP(drv, comp->ops, open, msm_c_open);
		SET_OP(drv, comp->ops, close, msm_c_close);
		SET_OP(drv, comp->ops, ioctl, msm_c_ioctl);
		SET_OP(drv, comp->ops, hw_params, msm_c_hw_params);
		SET_OP(drv, comp->ops, hw_free, msm_c_hw_free);
		SET_OP(drv, comp->ops, prepare, msm_c_prepare);
		SET_OP(drv, comp->ops, trigger, msm_c_trigger);
		SET_OP(drv, comp->ops, pointer, msm_c_pointer);
		SET_OP(drv, comp->ops, mmap, msm_c_mmap);
		if (comp->ops->copy_user)
			drv->copy = msm_c_copy;
	}
	if (comp->compr_ops) {
		SET_OP(cops, comp->compr_ops, open, msm_co_open);
		SET_OP(cops, comp->compr_ops, free, msm_co_free);
		SET_OP(cops, comp->compr_ops, set_params, msm_co_set_params);
		SET_OP(cops, comp->compr_ops, get_params, msm_co_get_params);
		SET_OP(cops, comp->compr_ops, set_metadata, msm_co_set_metadata);
		SET_OP(cops, comp->compr_ops, get_metadata, msm_co_get_metadata);
		SET_OP(cops, comp->compr_ops, set_next_track_param, msm_co_set_next_track_param);
		SET_OP(cops, comp->compr_ops, trigger, msm_co_trigger);
		SET_OP(cops, comp->compr_ops, pointer, msm_co_pointer);
		SET_OP(cops, comp->compr_ops, copy, msm_co_copy);
		SET_OP(cops, comp->compr_ops, ack, msm_co_ack);
		SET_OP(cops, comp->compr_ops, get_caps, msm_co_get_caps);
		SET_OP(cops, comp->compr_ops, get_codec_caps, msm_co_get_codec_caps);
		drv->compress_ops = cops;
	}
	if (comp->pcm_new)
		drv->pcm_construct = msm_c_construct;
	if (comp->pcm_free)
		drv->pcm_destruct = msm_c_destruct;

	if (!drv->read && !drv->write) {
		drv->read = msm_c_read;
		drv->write = msm_c_write;
	}

	return snd_soc_register_component(dev, drv, NULL, 0);
}

#define STRING_LENGTH_OF_INT 12
#define MAX_USR_CTRL_CNT 128

static int pcm_volume_ctl_info(struct snd_kcontrol *kcontrol,
				struct snd_ctl_elem_info *uinfo)
{
	uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
	uinfo->count = 1;
	uinfo->value.integer.min = 0;
	uinfo->value.integer.max = 0x2000;
	return 0;
}

static void pcm_volume_ctl_private_free(struct snd_kcontrol *kcontrol)
{
	struct snd_pcm_volume *info = snd_kcontrol_chip(kcontrol);
	kfree(info);
}

int snd_pcm_add_volume_ctls(struct snd_pcm *pcm, int stream,
			   const struct snd_pcm_volume_elem *volume,
			   int max_length,
			   unsigned long private_value,
			   struct snd_pcm_volume **info_ret)
{
	struct snd_pcm_volume *info;
	struct snd_kcontrol_new knew = {
		.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
		.access = SNDRV_CTL_ELEM_ACCESS_TLV_READ |
			SNDRV_CTL_ELEM_ACCESS_READWRITE,
		.info = pcm_volume_ctl_info,
	};
	int err;
	int size;

	info = kzalloc(sizeof(*info), GFP_KERNEL);
	if (!info)
		return -ENOMEM;
	info->pcm = pcm;
	info->stream = stream;
	info->volume = volume;
	info->max_length = max_length;
	size = sizeof("Playback ") + sizeof(" Volume") +
		STRING_LENGTH_OF_INT*sizeof(char) + 1;
	knew.name = kzalloc(size, GFP_KERNEL);
	if (!knew.name) {
		kfree(info);
		return -ENOMEM;
	}
	if (stream == SNDRV_PCM_STREAM_PLAYBACK)
		snprintf((char *)knew.name, size, "%s %d %s",
			"Playback", pcm->device, "Volume");
	else
		snprintf((char *)knew.name, size, "%s %d %s",
			"Capture", pcm->device, "Volume");
	knew.device = pcm->device;
	knew.count = pcm->streams[stream].substream_count;
	knew.private_value = private_value;
	info->kctl = snd_ctl_new1(&knew, info);
	if (!info->kctl) {
		kfree(info);
		kfree(knew.name);
		return -ENOMEM;
	}
	info->kctl->private_free = pcm_volume_ctl_private_free;
	err = snd_ctl_add(pcm->card, info->kctl);
	if (err < 0) {
		/* the control and info are freed by snd_ctl_add() */
		kfree(knew.name);
		return err;
	}
	if (info_ret)
		*info_ret = info;
	kfree(knew.name);
	return 0;
}

static int pcm_usr_ctl_info(struct snd_kcontrol *kcontrol,
			    struct snd_ctl_elem_info *uinfo)
{
	uinfo->type = SNDRV_CTL_ELEM_TYPE_INTEGER;
	uinfo->count = MAX_USR_CTRL_CNT;
	uinfo->value.integer.min = 0;
	uinfo->value.integer.max = INT_MAX;
	return 0;
}

static void pcm_usr_ctl_private_free(struct snd_kcontrol *kcontrol)
{
	struct snd_pcm_usr *info = snd_kcontrol_chip(kcontrol);
	kfree(info);
}

int snd_pcm_add_usr_ctls(struct snd_pcm *pcm, int stream,
			 const struct snd_pcm_usr_elem *usr,
			 int max_length, int max_kctrl_str_len,
			 unsigned long private_value,
			 struct snd_pcm_usr **info_ret)
{
	struct snd_pcm_usr *info;
	struct snd_kcontrol_new knew = {
		.iface = SNDRV_CTL_ELEM_IFACE_MIXER,
		.access = SNDRV_CTL_ELEM_ACCESS_READWRITE,
		.info = pcm_usr_ctl_info,
	};
	int err;
	char *buf;

	info = kzalloc(sizeof(*info), GFP_KERNEL);
	if (!info)
		return -ENOMEM;

	info->pcm = pcm;
	info->stream = stream;
	info->usr = usr;
	info->max_length = max_length;
	buf = kzalloc(max_kctrl_str_len, GFP_KERNEL);
	if (!buf) {
		pr_err("%s: buffer allocation failed\n", __func__);
		kfree(info);
		return -ENOMEM;
	}
	knew.name = buf;
	if (stream == SNDRV_PCM_STREAM_PLAYBACK)
		snprintf(buf, max_kctrl_str_len, "%s %d %s",
			"Playback", pcm->device, "User kcontrol");
	else
		snprintf(buf, max_kctrl_str_len, "%s %d %s",
			"Capture", pcm->device, "User kcontrol");
	knew.device = pcm->device;
	knew.count = pcm->streams[stream].substream_count;
	knew.private_value = private_value;
	info->kctl = snd_ctl_new1(&knew, info);
	if (!info->kctl) {
		kfree(info);
		kfree(knew.name);
		pr_err("%s: snd_ctl_new failed\n", __func__);
		return -ENOMEM;
	}
	info->kctl->private_free = pcm_usr_ctl_private_free;
	err = snd_ctl_add(pcm->card, info->kctl);
	if (err < 0) {
		/* the control and info are freed by snd_ctl_add() */
		kfree(knew.name);
		pr_err("%s: snd_ctl_add failed:%d\n", __func__, err);
		return err;
	}
	if (info_ret)
		*info_ret = info;
	kfree(knew.name);
	return 0;
}
