// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2014-2019, The Linux Foundation. All rights reserved.
 */
#include <linux/compat.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/msm_ion.h>

#include "adsprpc_compat.h"
#include "adsprpc_shared.h"

#define COMPAT_FASTRPC_IOCTL_INVOKE \
		_IOWR('R', 1, struct compat_fastrpc_ioctl_invoke)
#define COMPAT_FASTRPC_IOCTL_MMAP \
		_IOWR('R', 2, struct compat_fastrpc_ioctl_mmap)
#define COMPAT_FASTRPC_IOCTL_MUNMAP \
		_IOWR('R', 3, struct compat_fastrpc_ioctl_munmap)
#define COMPAT_FASTRPC_IOCTL_INVOKE_FD \
		_IOWR('R', 4, struct compat_fastrpc_ioctl_invoke_fd)
#define COMPAT_FASTRPC_IOCTL_INIT \
		_IOWR('R', 6, struct compat_fastrpc_ioctl_init)
#define COMPAT_FASTRPC_IOCTL_INVOKE_ATTRS \
		_IOWR('R', 7, struct compat_fastrpc_ioctl_invoke_attrs)
#define COMPAT_FASTRPC_IOCTL_GETPERF \
		_IOWR('R', 9, struct compat_fastrpc_ioctl_perf)
#define COMPAT_FASTRPC_IOCTL_INIT_ATTRS \
		_IOWR('R', 10, struct compat_fastrpc_ioctl_init_attrs)
#define COMPAT_FASTRPC_IOCTL_INVOKE_CRC \
		_IOWR('R', 11, struct compat_fastrpc_ioctl_invoke_crc)
#define COMPAT_FASTRPC_IOCTL_CONTROL \
		_IOWR('R', 12, struct compat_fastrpc_ioctl_control)
#define COMPAT_FASTRPC_IOCTL_MMAP_64 \
		_IOWR('R', 14, struct compat_fastrpc_ioctl_mmap_64)
#define COMPAT_FASTRPC_IOCTL_MUNMAP_64 \
		_IOWR('R', 15, struct compat_fastrpc_ioctl_munmap_64)
#define COMPAT_FASTRPC_IOCTL_GET_DSP_INFO \
		_IOWR('R', 16, struct compat_fastrpc_ioctl_dsp_capabilities)

struct compat_remote_buf {
	compat_uptr_t pv;	/* buffer pointer */
	compat_size_t len;	/* length of buffer */
};

union compat_remote_arg {
	struct compat_remote_buf buf;
	compat_uint_t h;
};

struct compat_fastrpc_ioctl_invoke {
	compat_uint_t handle;	/* remote handle */
	compat_uint_t sc;	/* scalars describing the data */
	compat_uptr_t pra;	/* remote arguments list */
};

struct compat_fastrpc_ioctl_invoke_fd {
	struct compat_fastrpc_ioctl_invoke inv;
	compat_uptr_t fds;	/* fd list */
};

struct compat_fastrpc_ioctl_invoke_attrs {
	struct compat_fastrpc_ioctl_invoke inv;
	compat_uptr_t fds;	/* fd list */
	compat_uptr_t attrs;	/* attribute list */
};

struct compat_fastrpc_ioctl_invoke_crc {
	struct compat_fastrpc_ioctl_invoke inv;
	compat_uptr_t fds;	/* fd list */
	compat_uptr_t attrs;	/* attribute list */
	compat_uptr_t crc;	/* crc list */
};

struct compat_fastrpc_ioctl_mmap {
	compat_int_t fd;	/* ion fd */
	compat_uint_t flags;	/* flags for dsp to map with */
	compat_uptr_t vaddrin;	/* optional virtual address */
	compat_size_t size;	/* size */
	compat_uptr_t vaddrout;	/* dsps virtual address */
};

struct compat_fastrpc_ioctl_mmap_64 {
	compat_int_t fd;	/* ion fd */
	compat_uint_t flags;	/* flags for dsp to map with */
	compat_u64 vaddrin;	/* optional virtual address */
	compat_size_t size;	/* size */
	compat_u64 vaddrout;	/* dsps virtual address */
};

struct compat_fastrpc_ioctl_munmap {
	compat_uptr_t vaddrout;	/* address to unmap */
	compat_size_t size;	/* size */
};

struct compat_fastrpc_ioctl_munmap_64 {
	compat_u64 vaddrout;	/* address to unmap */
	compat_size_t size;	/* size */
};

struct compat_fastrpc_ioctl_init {
	compat_uint_t flags;	/* one of FASTRPC_INIT_* macros */
	compat_uptr_t file;	/* pointer to elf file */
	compat_int_t filelen;	/* elf file length */
	compat_int_t filefd;	/* ION fd for the file */
	compat_uptr_t mem;	/* mem for the PD */
	compat_int_t memlen;	/* mem length */
	compat_int_t memfd;	/* ION fd for the mem */
};

struct compat_fastrpc_ioctl_init_attrs {
	struct compat_fastrpc_ioctl_init init;
	compat_int_t attrs;	/* attributes to init process */
	compat_int_t siglen;	/* test signature file length */
};

struct compat_fastrpc_ioctl_perf {	/* kernel performance data */
	compat_uptr_t  data;
	compat_int_t numkeys;
	compat_uptr_t keys;
};

#define FASTRPC_CONTROL_LATENCY		(1)
struct compat_fastrpc_ctrl_latency {
	compat_uint_t enable;	/* latency control enable */
	compat_uint_t latency;	/* target latency in us */
};

#define FASTRPC_CONTROL_KALLOC		(3)
struct compat_fastrpc_ctrl_kalloc {
	compat_uint_t kalloc_support; /* Remote memory allocation from kernel */
};

struct compat_fastrpc_ctrl_wakelock {
	compat_uint_t enable;	/* wakelock control enable */
};

struct compat_fastrpc_ctrl_pm {
	compat_uint_t timeout;	/* timeout(in ms) for PM to keep system awake*/
};

struct compat_fastrpc_ioctl_control {
	compat_uint_t req;
	union {
		struct compat_fastrpc_ctrl_latency lp;
		struct compat_fastrpc_ctrl_kalloc kalloc;
		struct compat_fastrpc_ctrl_wakelock wp;
		struct compat_fastrpc_ctrl_pm pm;
	};
};

struct compat_fastrpc_ioctl_dsp_capabilities {
	compat_uint_t domain;	/* DSP domain to query capabilities */
	compat_uint_t dsp_attributes[FASTRPC_MAX_DSP_ATTRIBUTES];
};

static int compat_fastrpc_invoke(struct file *filp, unsigned int cmd,
				 unsigned long arg)
{
	struct compat_fastrpc_ioctl_invoke_crc __user *inv32 = compat_ptr(arg);
	struct fastrpc_ioctl_invoke_crc inv;
	union compat_remote_arg __user *pra32;
	union remote_arg *kpra = NULL;
	compat_uint_t handle, sc;
	compat_uptr_t p;
	compat_size_t s;
	int err, len, j;

	memset(&inv, 0, sizeof(inv));

	err = get_user(sc, &inv32->inv.sc);
	err |= get_user(handle, &inv32->inv.handle);
	err |= get_user(p, &inv32->inv.pra);
	if (err)
		return -EFAULT;

	inv.inv.handle = handle;
	inv.inv.sc = sc;

	len = REMOTE_SCALARS_LENGTH(sc);
	if (len > 0) {
		kpra = kmalloc_array(len, sizeof(*kpra), GFP_KERNEL);
		if (!kpra)
			return -ENOMEM;

		pra32 = compat_ptr(p);
		for (j = 0; j < len; j++) {
			err |= get_user(p, &pra32[j].buf.pv);
			err |= get_user(s, &pra32[j].buf.len);
			if (err) {
				kfree(kpra);
				return -EFAULT;
			}
			kpra[j].buf.pv = compat_ptr(p);
			kpra[j].buf.len = s;
		}
		inv.inv.pra = kpra;
	}

	if (cmd != COMPAT_FASTRPC_IOCTL_INVOKE) {
		err = get_user(p, &inv32->fds);
		if (err) {
			kfree(kpra);
			return -EFAULT;
		}
		inv.fds = compat_ptr(p);
	}
	if ((cmd == COMPAT_FASTRPC_IOCTL_INVOKE_ATTRS) ||
	    (cmd == COMPAT_FASTRPC_IOCTL_INVOKE_CRC)) {
		err = get_user(p, &inv32->attrs);
		if (err) {
			kfree(kpra);
			return -EFAULT;
		}
		inv.attrs = compat_ptr(p);
	}
	if (cmd == COMPAT_FASTRPC_IOCTL_INVOKE_CRC) {
		err = get_user(p, &inv32->crc);
		if (err) {
			kfree(kpra);
			return -EFAULT;
		}
		inv.crc = compat_ptr(p);
	}

	err = fastrpc_device_ioctl_kernel(filp, FASTRPC_IOCTL_INVOKE_CRC,
					  &inv, true);
	kfree(kpra);
	return err;
}

static int compat_fastrpc_mmap(struct file *filp, unsigned long arg)
{
	struct compat_fastrpc_ioctl_mmap __user *map32 = compat_ptr(arg);
	struct compat_fastrpc_ioctl_mmap m32;
	struct fastrpc_ioctl_mmap map;
	long ret;

	if (copy_from_user(&m32, map32, sizeof(m32)))
		return -EFAULT;

	memset(&map, 0, sizeof(map));
	map.fd = m32.fd;
	map.flags = m32.flags;
	map.vaddrin = (uintptr_t)compat_ptr(m32.vaddrin);
	map.size = m32.size;

	ret = fastrpc_device_ioctl_kernel(filp, FASTRPC_IOCTL_MMAP,
					  &map, false);
	if (ret)
		return ret;

	if (put_user((compat_uptr_t)map.vaddrout, &map32->vaddrout))
		return -EFAULT;
	return 0;
}

static int compat_fastrpc_mmap_64(struct file *filp, unsigned long arg)
{
	struct compat_fastrpc_ioctl_mmap_64 __user *map32 = compat_ptr(arg);
	struct compat_fastrpc_ioctl_mmap_64 m32;
	struct fastrpc_ioctl_mmap map;
	long ret;

	if (copy_from_user(&m32, map32, sizeof(m32)))
		return -EFAULT;

	memset(&map, 0, sizeof(map));
	map.fd = m32.fd;
	map.flags = m32.flags;
	map.vaddrin = (uintptr_t)m32.vaddrin;
	map.size = m32.size;

	ret = fastrpc_device_ioctl_kernel(filp, FASTRPC_IOCTL_MMAP_64,
					  &map, false);
	if (ret)
		return ret;

	if (put_user((compat_u64)map.vaddrout, &map32->vaddrout))
		return -EFAULT;
	return 0;
}

static int compat_fastrpc_munmap(struct file *filp, unsigned long arg)
{
	struct compat_fastrpc_ioctl_munmap __user *unmap32 = compat_ptr(arg);
	struct compat_fastrpc_ioctl_munmap u32;
	struct fastrpc_ioctl_munmap unmap;

	if (copy_from_user(&u32, unmap32, sizeof(u32)))
		return -EFAULT;

	unmap.vaddrout = (uintptr_t)compat_ptr(u32.vaddrout);
	unmap.size = u32.size;

	return fastrpc_device_ioctl_kernel(filp, FASTRPC_IOCTL_MUNMAP,
					   &unmap, false);
}

static int compat_fastrpc_munmap_64(struct file *filp, unsigned long arg)
{
	struct compat_fastrpc_ioctl_munmap_64 __user *unmap32 = compat_ptr(arg);
	struct compat_fastrpc_ioctl_munmap_64 u32;
	struct fastrpc_ioctl_munmap unmap;

	if (copy_from_user(&u32, unmap32, sizeof(u32)))
		return -EFAULT;

	unmap.vaddrout = (uintptr_t)u32.vaddrout;
	unmap.size = u32.size;

	return fastrpc_device_ioctl_kernel(filp, FASTRPC_IOCTL_MUNMAP_64,
					   &unmap, false);
}

static int compat_fastrpc_init(struct file *filp, unsigned int cmd,
			       unsigned long arg)
{
	struct compat_fastrpc_ioctl_init_attrs __user *init32 = compat_ptr(arg);
	struct compat_fastrpc_ioctl_init i32;
	struct fastrpc_ioctl_init_attrs init;
	compat_int_t attrs = 0, siglen = 0;

	if (copy_from_user(&i32, &init32->init, sizeof(i32)))
		return -EFAULT;

	if (cmd == COMPAT_FASTRPC_IOCTL_INIT_ATTRS) {
		if (get_user(attrs, &init32->attrs) ||
		    get_user(siglen, &init32->siglen))
			return -EFAULT;
	}

	if (i32.filelen < 0 || i32.memlen < 0)
		return -EINVAL;

	memset(&init, 0, sizeof(init));
	init.init.flags = i32.flags;
	init.init.file = (uintptr_t)compat_ptr(i32.file);
	init.init.filelen = i32.filelen;
	init.init.filefd = i32.filefd;
	init.init.mem = (uintptr_t)compat_ptr(i32.mem);
	init.init.memlen = i32.memlen;
	init.init.memfd = i32.memfd;
	init.attrs = attrs;
	init.siglen = siglen;

	return fastrpc_device_ioctl_kernel(filp, FASTRPC_IOCTL_INIT_ATTRS,
					   &init, false);
}

static int fastrpc_setmode(struct file *filp, unsigned int cmd,
		unsigned long arg)
{
	return filp->f_op->unlocked_ioctl(filp, cmd,
					(unsigned long)compat_ptr(arg));
}

static int compat_fastrpc_control(struct file *filp, unsigned long arg)
{
	struct compat_fastrpc_ioctl_control __user *ctrl32 = compat_ptr(arg);
	struct fastrpc_ioctl_control ctrl;
	compat_uint_t req, u1, u2;
	long ret;

	memset(&ctrl, 0, sizeof(ctrl));
	if (get_user(req, &ctrl32->req))
		return -EFAULT;
	ctrl.req = req;

	if (req == FASTRPC_CONTROL_LATENCY) {
		if (get_user(u1, &ctrl32->lp.enable) ||
		    get_user(u2, &ctrl32->lp.latency))
			return -EFAULT;
		ctrl.lp.enable = u1;
		ctrl.lp.latency = u2;
	} else if (req == FASTRPC_CONTROL_WAKELOCK) {
		if (get_user(u1, &ctrl32->wp.enable))
			return -EFAULT;
		ctrl.wp.enable = u1;
	} else if (req == FASTRPC_CONTROL_PM) {
		if (get_user(u1, &ctrl32->pm.timeout))
			return -EFAULT;
		ctrl.pm.timeout = u1;
	}

	ret = fastrpc_device_ioctl_kernel(filp, FASTRPC_IOCTL_CONTROL,
					  &ctrl, false);
	if (ret)
		return ret;

	if (req == FASTRPC_CONTROL_KALLOC) {
		if (put_user(ctrl.kalloc.kalloc_support,
			     &ctrl32->kalloc.kalloc_support))
			return -EFAULT;
	}
	return 0;
}

static int compat_fastrpc_getperf(struct file *filp, unsigned long arg)
{
	struct compat_fastrpc_ioctl_perf __user *perf32 = compat_ptr(arg);
	struct compat_fastrpc_ioctl_perf p32;
	struct fastrpc_ioctl_perf perf;
	long ret;

	if (copy_from_user(&p32, perf32, sizeof(p32)))
		return -EFAULT;

	memset(&perf, 0, sizeof(perf));
	perf.data = (uintptr_t)compat_ptr(p32.data);
	perf.keys = (uintptr_t)compat_ptr(p32.keys);

	ret = fastrpc_device_ioctl_kernel(filp, FASTRPC_IOCTL_GETPERF,
					  &perf, false);
	if (ret)
		return ret;

	if (put_user(perf.numkeys, &perf32->numkeys))
		return -EFAULT;
	return 0;
}

static int compat_fastrpc_get_dsp_info(struct file *filp, unsigned long arg)
{
	struct compat_fastrpc_ioctl_dsp_capabilities __user *info32 =
							compat_ptr(arg);
	struct fastrpc_ioctl_dsp_capabilities info;
	compat_uint_t domain;
	long ret;

	memset(&info, 0, sizeof(info));
	if (get_user(domain, &info32->domain))
		return -EFAULT;
	info.domain = domain;

	ret = fastrpc_device_ioctl_kernel(filp, FASTRPC_IOCTL_GET_DSP_INFO,
					  &info, false);
	if (ret)
		return ret;

	if (copy_to_user(info32->dsp_attributes, info.dsp_attributes,
			 sizeof(info.dsp_attributes)))
		return -EFAULT;
	return 0;
}

long compat_fastrpc_device_ioctl(struct file *filp, unsigned int cmd,
				unsigned long arg)
{
	if (!filp->f_op || !filp->f_op->unlocked_ioctl)
		return -ENOTTY;

	switch (cmd) {
	case COMPAT_FASTRPC_IOCTL_INVOKE:
	case COMPAT_FASTRPC_IOCTL_INVOKE_FD:
	case COMPAT_FASTRPC_IOCTL_INVOKE_ATTRS:
	case COMPAT_FASTRPC_IOCTL_INVOKE_CRC:
		return compat_fastrpc_invoke(filp, cmd, arg);
	case COMPAT_FASTRPC_IOCTL_MMAP:
		return compat_fastrpc_mmap(filp, arg);
	case COMPAT_FASTRPC_IOCTL_MMAP_64:
		return compat_fastrpc_mmap_64(filp, arg);
	case COMPAT_FASTRPC_IOCTL_MUNMAP:
		return compat_fastrpc_munmap(filp, arg);
	case COMPAT_FASTRPC_IOCTL_MUNMAP_64:
		return compat_fastrpc_munmap_64(filp, arg);
	case COMPAT_FASTRPC_IOCTL_INIT:
	case COMPAT_FASTRPC_IOCTL_INIT_ATTRS:
		return compat_fastrpc_init(filp, cmd, arg);
	case FASTRPC_IOCTL_GETINFO:
	{
		compat_uint_t __user *info32 = compat_ptr(arg);
		uint32_t info;
		long ret;

		if (get_user(info, info32))
			return -EFAULT;
		ret = fastrpc_device_ioctl_kernel(filp, FASTRPC_IOCTL_GETINFO,
						  &info, false);
		if (ret)
			return ret;
		if (put_user(info, info32))
			return -EFAULT;
		return 0;
	}
	case FASTRPC_IOCTL_SETMODE:
		return fastrpc_setmode(filp, cmd, arg);
	case COMPAT_FASTRPC_IOCTL_CONTROL:
		return compat_fastrpc_control(filp, arg);
	case COMPAT_FASTRPC_IOCTL_GETPERF:
		return compat_fastrpc_getperf(filp, arg);
	case COMPAT_FASTRPC_IOCTL_GET_DSP_INFO:
		return compat_fastrpc_get_dsp_info(filp, arg);
	default:
		return -ENOIOCTLCMD;
	}
}
