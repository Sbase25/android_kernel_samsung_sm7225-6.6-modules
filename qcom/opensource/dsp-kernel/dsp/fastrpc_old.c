// SPDX-License-Identifier: GPL-2.0-only
/*
 * /dev/adsprpc-smd for vendor software from the days of kernel 4.19
 *
 * The libadsprpc.so of those phones speaks the language of the old
 * downstream driver only. Translate its calls to those of this driver.
 * Part of fastrpc.c, which has everything that is needed for it.
 */

#include <linux/ptrace.h>

/* numbers and structures of the old driver, on 64 bit */
#define OLD_INVOKE		1
#define OLD_MMAP		2
#define OLD_MUNMAP		3
#define OLD_INVOKE_FD		4
#define OLD_SETMODE		5
#define OLD_INIT		6
#define OLD_INVOKE_ATTRS	7
#define OLD_GETINFO		8
#define OLD_GETPERF		9
#define OLD_INIT_ATTRS		10
#define OLD_INVOKE_CRC		11
#define OLD_CONTROL		12
#define OLD_MUNMAP_FD		13
#define OLD_MMAP_64		14
#define OLD_MUNMAP_64		15
#define OLD_GET_DSP_INFO	16

#define OLD_ATTR_NOVA		1

struct old_remote_arg {
	__u64 pv;
	__u64 len;
};

struct old_invoke {
	__u32 handle;
	__u32 sc;
	__u64 pra;
	__u64 fds;
	__u64 attrs;
	__u64 crc;
};

struct old_init {
	__u32 flags;
	__u64 file;
	__u32 filelen;
	__s32 filefd;
	__u64 mem;
	__u32 memlen;
	__s32 memfd;
	__s32 attrs;
	__u32 siglen;
};

struct old_mmap {
	__s32 fd;
	__u32 flags;
	__u64 vaddrin;
	__u64 size;
	__u64 vaddrout;
};

struct old_control {
	__u32 req;
	__u32 value[2];
};

struct old_dsp_info {
	__u32 domain;
	__u32 attributes[7];
};

struct old_user {
	struct mutex lock;
	struct file *file;	/* stand-in: only its private_data counts */
	bool secure;
};

static DEFINE_MUTEX(old_lock);
static struct fastrpc_device_node *old_nodes[16];

static void fastrpc_old_remember(struct fastrpc_device_node *node)
{
	int i;

	mutex_lock(&old_lock);
	for (i = 0; i < ARRAY_SIZE(old_nodes); i++) {
		if (!old_nodes[i]) {
			old_nodes[i] = node;
			break;
		}
	}
	mutex_unlock(&old_lock);
}

void fastrpc_old_forget(struct fastrpc_channel_ctx *cctx)
{
	int i;

	mutex_lock(&old_lock);
	for (i = 0; i < ARRAY_SIZE(old_nodes); i++)
		if (old_nodes[i] && old_nodes[i]->cctx == cctx)
			old_nodes[i] = NULL;
	mutex_unlock(&old_lock);
}

/* The old driver learned only now, not when opened, which DSP is meant */
static long old_getinfo(struct old_user *ou, u32 __user *argp)
{
	struct fastrpc_device_node *node = NULL;
	struct file *file;
	int i, ret = 0;
	u32 domain;

	if (get_user(domain, argp))
		return -EFAULT;

	mutex_lock(&ou->lock);
	if (ou->file)
		goto out;

	file = kzalloc(sizeof(*file), GFP_KERNEL);
	if (!file) {
		ret = -ENOMEM;
		goto out;
	}

	mutex_lock(&old_lock);
	ret = -ENODEV;
	for (i = 0; i < ARRAY_SIZE(old_nodes); i++) {
		if (!old_nodes[i] || old_nodes[i]->cctx->domain_id != domain)
			continue;
		/* the open device must not give more than the DSP allows it */
		if (old_nodes[i]->secure && !ou->secure) {
			ret = -EACCES;
			continue;
		}
		node = old_nodes[i];
		if (node->secure == ou->secure)
			break;
	}
	if (node) {
		file->private_data = &node->miscdev;
		ret = fastrpc_device_open(NULL, file);
	}
	mutex_unlock(&old_lock);

	if (ret)
		kfree(file);
	else
		WRITE_ONCE(ou->file, file);
out:
	mutex_unlock(&ou->lock);
	if (!ret && put_user(1, argp))	/* behind an SMMU */
		ret = -EFAULT;
	return ret;
}

/* Room for a translated structure, below the stack of the caller */
static void __user *old_scratch(size_t size)
{
	return (void __user *)round_down(user_stack_pointer(current_pt_regs()) - 512 - size, 16);
}

static long old_call(struct old_user *ou, unsigned int cmd, void *data, size_t size)
{
	void __user *p = old_scratch(size);
	long ret;

	if (size && copy_to_user(p, data, size))
		return -EFAULT;
	ret = fastrpc_device_ioctl(ou->file, cmd, (unsigned long)p);
	if (!ret && size && (_IOC_DIR(cmd) & _IOC_READ) && copy_from_user(data, p, size))
		return -EFAULT;
	return ret;
}

static long old_invoke(struct old_user *ou, void __user *argp, size_t size)
{
	struct fastrpc_invoke_args *args = NULL;
	struct old_remote_arg *pra = NULL;
	u32 *attrs = NULL;
	s32 *fds = NULL;
	struct old_invoke old = {};
	struct {
		struct fastrpc_invoke inv;
		struct fastrpc_invoke_args args[];
	} *new = NULL;
	int i, n;
	long ret;

	if (copy_from_user(&old, argp, min(size, sizeof(old))))
		return -EFAULT;

	n = REMOTE_SCALARS_LENGTH(old.sc);
	if (n) {
		pra = vmemdup_user(u64_to_user_ptr(old.pra), n * sizeof(*pra));
		if (IS_ERR(pra))
			return PTR_ERR(pra);
		if (old.fds) {
			fds = vmemdup_user(u64_to_user_ptr(old.fds), n * sizeof(*fds));
			if (IS_ERR(fds)) {
				ret = PTR_ERR(fds);
				fds = NULL;
				goto out;
			}
		}
		if (old.attrs) {
			attrs = vmemdup_user(u64_to_user_ptr(old.attrs), n * sizeof(*attrs));
			if (IS_ERR(attrs)) {
				ret = PTR_ERR(attrs);
				attrs = NULL;
				goto out;
			}
		}
	}

	new = kvzalloc(struct_size(new, args, n), GFP_KERNEL);
	if (!new) {
		ret = -ENOMEM;
		goto out;
	}
	args = new->args;
	for (i = 0; i < n; i++) {
		args[i].ptr = pra[i].pv;
		args[i].length = pra[i].len;
		args[i].fd = fds ? fds[i] : -1;
		if (attrs && (attrs[i] & OLD_ATTR_NOVA))
			args[i].attr = FASTRPC_ATTR_NOVA;
	}
	new->inv.handle = old.handle;
	new->inv.sc = old.sc;
	new->inv.args = (u64)(uintptr_t)(old_scratch(struct_size(new, args, n)) + sizeof(new->inv));
	ret = old_call(ou, FASTRPC_IOCTL_INVOKE, new, struct_size(new, args, n));
out:
	kvfree(new);
	kvfree(attrs);
	kvfree(fds);
	kvfree(pra);
	return ret;
}

static long old_init(struct old_user *ou, void __user *argp, size_t size)
{
	struct fastrpc_init_create_static fixed = {};
	struct fastrpc_init_create create = {};
	struct old_init old = {};

	if (copy_from_user(&old, argp, min(size, sizeof(old))))
		return -EFAULT;

	switch (old.flags) {
	case 0:
		return fastrpc_device_ioctl(ou->file, FASTRPC_IOCTL_INIT_ATTACH, 0);
	case 1:
		create.filelen = old.filelen;
		create.filefd = old.filefd;
		create.attrs = old.attrs;
		create.siglen = old.siglen;
		create.file = old.file;
		return old_call(ou, FASTRPC_IOCTL_INIT_CREATE, &create, sizeof(create));
	case 2:
		fixed.namelen = old.filelen;
		fixed.memlen = old.memlen;
		fixed.name = old.file;
		return old_call(ou, FASTRPC_IOCTL_INIT_CREATE_STATIC, &fixed, sizeof(fixed));
	case 3:
		/* the processes of the sensors share a context bank */
		((struct fastrpc_user *)ou->file->private_data)->sharedcb = true;
		return fastrpc_device_ioctl(ou->file, FASTRPC_IOCTL_INIT_ATTACH_SNS, 0);
	default:
		return -ENOTTY;
	}
}

static long old_mmap(struct old_user *ou, struct old_mmap __user *argp)
{
	struct fastrpc_req_mmap new = {};
	struct old_mmap old;
	long ret;

	if (copy_from_user(&old, argp, sizeof(old)))
		return -EFAULT;
	new.fd = old.fd;
	new.flags = old.flags;
	new.vaddrin = old.vaddrin;
	new.size = old.size;
	ret = old_call(ou, FASTRPC_IOCTL_MMAP, &new, sizeof(new));
	if (!ret && put_user(new.vaddrout, &argp->vaddrout))
		ret = -EFAULT;
	return ret;
}

static long fastrpc_old_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct old_user *ou = filp->private_data;
	void __user *argp = (void __user *)arg;
	struct fastrpc_req_munmap unmap;
	struct old_dsp_info info = {};
	struct old_control control;

	if (_IOC_TYPE(cmd) != 'R')
		return -ENOTTY;
	if (_IOC_NR(cmd) == OLD_GETINFO)
		return old_getinfo(ou, argp);
	if (!READ_ONCE(ou->file))
		return -EBADFD;

	switch (_IOC_NR(cmd)) {
	case OLD_INVOKE:
	case OLD_INVOKE_FD:
	case OLD_INVOKE_ATTRS:
	case OLD_INVOKE_CRC:
		return old_invoke(ou, argp, _IOC_SIZE(cmd));
	case OLD_INIT:
	case OLD_INIT_ATTRS:
		return old_init(ou, argp, _IOC_SIZE(cmd));
	case OLD_MMAP:
	case OLD_MMAP_64:
		return old_mmap(ou, argp);
	case OLD_MUNMAP:
	case OLD_MUNMAP_64:
		if (copy_from_user(&unmap, argp, sizeof(unmap)))
			return -EFAULT;
		return old_call(ou, FASTRPC_IOCTL_MUNMAP, &unmap, sizeof(unmap));
	case OLD_CONTROL:
		if (copy_from_user(&control, argp, min_t(size_t, _IOC_SIZE(cmd), sizeof(control))))
			return -EFAULT;
		/* memory for a DSP process comes from the kernel */
		if (control.req == FASTRPC_CONTROL_KALLOC &&
		    put_user(1, (u32 __user *)argp + 1))
			return -EFAULT;
		return 0;
	case OLD_GET_DSP_INFO:
		if (get_user(info.domain, (u32 __user *)argp) ||
		    copy_to_user(argp, &info, sizeof(info)))
			return -EFAULT;
		return 0;
	case OLD_SETMODE:
	case OLD_GETPERF:
	case OLD_MUNMAP_FD:	/* goes with the process */
		return 0;
	default:
		return -ENOTTY;
	}
}

static int fastrpc_old_open(struct inode *inode, struct file *filp);

static int fastrpc_old_release(struct inode *inode, struct file *filp)
{
	struct old_user *ou = filp->private_data;

	if (ou->file) {
		fastrpc_device_release(NULL, ou->file);
		kfree(ou->file);
	}
	mutex_destroy(&ou->lock);
	kfree(ou);
	return 0;
}

static const struct file_operations fastrpc_old_fops = {
	.owner = THIS_MODULE,
	.open = fastrpc_old_open,
	.release = fastrpc_old_release,
	.unlocked_ioctl = fastrpc_old_ioctl,
};

static struct miscdevice fastrpc_old_devices[] = {
	{ .minor = MISC_DYNAMIC_MINOR, .name = "adsprpc-smd", .fops = &fastrpc_old_fops },
	{ .minor = MISC_DYNAMIC_MINOR, .name = "adsprpc-smd-secure", .fops = &fastrpc_old_fops },
};

static int fastrpc_old_open(struct inode *inode, struct file *filp)
{
	struct old_user *ou = kzalloc(sizeof(*ou), GFP_KERNEL);

	if (!ou)
		return -ENOMEM;
	mutex_init(&ou->lock);
	ou->secure = filp->private_data == &fastrpc_old_devices[1];
	filp->private_data = ou;
	return nonseekable_open(inode, filp);
}

static int fastrpc_old_init(void)
{
	int ret = misc_register(&fastrpc_old_devices[0]);

	if (ret)
		return ret;
	ret = misc_register(&fastrpc_old_devices[1]);
	if (ret)
		misc_deregister(&fastrpc_old_devices[0]);
	return ret;
}

static void fastrpc_old_exit(void)
{
	misc_deregister(&fastrpc_old_devices[1]);
	misc_deregister(&fastrpc_old_devices[0]);
}
