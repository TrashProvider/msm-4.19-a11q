// SPDX-License-Identifier: GPL-2.0-only
/*
 * Embedded Linux 4.19 Device Tree loader for Samsung Galaxy A11 (a11q).
 *
 * Samsung's aboot enforces a SignerVer02 signature on the stock dtbo
 * partition and overlays stock 4.9 dtbo onto boot.img's dtb before jumping
 * to the kernel. To keep stock boot header v2 + stock dtb + stock dtbo
 * untouched while running the full 4.19 device tree without bloating the
 * uncompressed kernel Image:
 *
 *   1. arm64_init_embedded_dtb() runs in setup_machine_fdt() right after
 *      early_init_dt_scan(boot_fdt) has populated bootargs/initrd/memory.
 *      It reserves any /memreserve/ entries from aboot's FDT and switches
 *      initial_boot_params to the read-only embedded 4.19 DTB in
 *      .dtb.init.rodata so arm64_memblock_init() reserves the 4.19
 *      /reserved-memory regions before paging_init().
 *
 *   2. arm64_finalize_embedded_dtb() runs right after paging_init() and
 *      before unflatten_device_tree(). It allocates a permanent RAM buffer
 *      via memblock_virt_alloc() (0 bytes of static bloat in Image), copies
 *      runtime bootloader nodes (/chosen, /memory, /firmware/android,
 *      /firmware/android/vbmeta, and /memreserve/) from aboot's FDT into
 *      the embedded 4.19 DTB, packs it, and updates initial_boot_params
 *      and of_fdt_crc32 so the tree survives free_initmem().
 */

#define pr_fmt(fmt) "embedded-dtb: " fmt

#include <linux/bootmem.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/libfdt.h>
#include <linux/log2.h>
#include <linux/memblock.h>
#include <linux/of_fdt.h>
#include <linux/string.h>

extern u8 __dtb_sdm450_pmi632_a11q_merged_begin[];
extern u8 __dtb_sdm450_pmi632_a11q_merged_end[];

#define EMBEDDED_DTB_EXTRA_SPACE	(32 * 1024)

static const void *boot_fdt_virt __initdata;
static u32 embedded_dtb_size __initdata;

static int __init ensure_subnode(void *fdt, int parent, const char *name)
{
	int off = fdt_subnode_offset(fdt, parent, name);

	if (off < 0)
		off = fdt_add_subnode(fdt, parent, name);
	return off;
}

static void __init copy_node_props(void *dst, int dst_off,
				   const void *src, int src_off)
{
	int prop_off;

	fdt_for_each_property_offset(prop_off, src, src_off) {
		const char *name = NULL;
		const void *val;
		int len = 0;
		int ret;

		val = fdt_getprop_by_offset(src, prop_off, &name, &len);
		if (!val || !name)
			continue;

		/* Never transplant phandle IDs from a different DTB */
		if (!strcmp(name, "phandle") || !strcmp(name, "linux,phandle"))
			continue;

		ret = fdt_setprop(dst, dst_off, name, val, len);
		if (ret)
			pr_warn("failed to copy prop %s: %d\n", name, ret);
	}
}

static void __init copy_path_props(void *dst, const void *src,
				   const char *path, bool create_top)
{
	int src_off, dst_off;

	src_off = fdt_path_offset(src, path);
	if (src_off < 0)
		return;

	dst_off = fdt_path_offset(dst, path);
	if (dst_off < 0) {
		if (!create_top || path[0] != '/' || strchr(path + 1, '/'))
			return;
		dst_off = ensure_subnode(dst, 0, path + 1);
		if (dst_off < 0)
			return;
	}

	copy_node_props(dst, dst_off, src, src_off);
}

static void __init copy_memory_node(void *dst, const void *src)
{
	const __be32 *s_ac, *s_sc, *d_ac, *d_sc;
	int s_ac_len = 0, s_sc_len = 0, d_ac_len = 0, d_sc_len = 0;
	int node, dst_mem;

	s_ac = fdt_getprop(src, 0, "#address-cells", &s_ac_len);
	s_sc = fdt_getprop(src, 0, "#size-cells", &s_sc_len);
	d_ac = fdt_getprop(dst, 0, "#address-cells", &d_ac_len);
	d_sc = fdt_getprop(dst, 0, "#size-cells", &d_sc_len);

	if (!s_ac || !s_sc || !d_ac || !d_sc ||
	    s_ac_len != sizeof(__be32) || s_sc_len != sizeof(__be32) ||
	    d_ac_len != sizeof(__be32) || d_sc_len != sizeof(__be32) ||
	    *s_ac != *d_ac || *s_sc != *d_sc) {
		pr_warn("root #address-cells/#size-cells mismatch, skipping /memory copy\n");
		return;
	}

	fdt_for_each_subnode(node, src, 0) {
		const char *type = fdt_getprop(src, node, "device_type", NULL);
		const void *reg;
		int reg_len = 0;

		if (!type || strcmp(type, "memory") != 0)
			continue;

		reg = fdt_getprop(src, node, "reg", &reg_len);
		if (!reg || reg_len <= 0)
			continue;

		dst_mem = fdt_path_offset(dst, "/memory");
		if (dst_mem < 0)
			dst_mem = ensure_subnode(dst, 0, "memory");
		if (dst_mem < 0)
			return;

		fdt_setprop_string(dst, dst_mem, "device_type", "memory");
		fdt_setprop(dst, dst_mem, "reg", reg, reg_len);
		break;
	}
}

static void __init copy_mem_rsv(void *dst, const void *src)
{
	int i, n = fdt_num_mem_rsv(src);

	for (i = 0; i < n; i++) {
		u64 addr = 0, size = 0;

		if (fdt_get_mem_rsv(src, i, &addr, &size) == 0 && size)
			fdt_add_mem_rsv(dst, addr, size);
	}
}

bool __init arm64_init_embedded_dtb(const void *boot_fdt)
{
	const void *src_dtb = __dtb_sdm450_pmi632_a11q_merged_begin;
	size_t raw_size = __dtb_sdm450_pmi632_a11q_merged_end -
			  __dtb_sdm450_pmi632_a11q_merged_begin;
	u32 dtb_size;
	int i, n, ret;

	if (!boot_fdt || raw_size < sizeof(struct fdt_header))
		return false;

	ret = fdt_check_header(src_dtb);
	if (ret) {
		pr_err("embedded DTB header invalid: %d\n", ret);
		return false;
	}

	dtb_size = fdt_totalsize(src_dtb);
	if (dtb_size > raw_size) {
		pr_err("embedded DTB size %u exceeds section %zu\n",
		       dtb_size, raw_size);
		return false;
	}

	/* Preserve any bootloader /memreserve/ regions before arm64_memblock_init() */
	n = fdt_num_mem_rsv(boot_fdt);
	for (i = 0; i < n; i++) {
		u64 addr = 0, size = 0;

		if (fdt_get_mem_rsv(boot_fdt, i, &addr, &size) == 0 && size)
			memblock_reserve(addr, size);
	}

	if (!early_init_dt_verify((void *)src_dtb)) {
		pr_err("early_init_dt_verify failed on embedded DTB\n");
		return false;
	}

	boot_fdt_virt = boot_fdt;
	embedded_dtb_size = dtb_size;

	pr_info("staged embedded 4.19 DTB (%u bytes)\n", dtb_size);
	return true;
}

bool __init arm64_finalize_embedded_dtb(void)
{
	const void *src_dtb = __dtb_sdm450_pmi632_a11q_merged_begin;
	size_t buf_size;
	void *buf;
	int ret;

	if (!boot_fdt_virt || !embedded_dtb_size)
		return false;

	buf_size = ALIGN(embedded_dtb_size + EMBEDDED_DTB_EXTRA_SPACE, 8);
	buf = memblock_virt_alloc(buf_size, roundup_pow_of_two(FDT_V17_SIZE));
	if (!buf) {
		pr_err("failed to allocate %zu bytes for embedded DTB\n",
		       buf_size);
		return false;
	}

	ret = fdt_open_into(src_dtb, buf, buf_size);
	if (ret) {
		pr_err("fdt_open_into failed: %d\n", ret);
		return false;
	}

	copy_mem_rsv(buf, boot_fdt_virt);
	copy_path_props(buf, boot_fdt_virt, "/chosen", true);
	copy_memory_node(buf, boot_fdt_virt);
	copy_path_props(buf, boot_fdt_virt, "/firmware/android", false);
	copy_path_props(buf, boot_fdt_virt, "/firmware/android/vbmeta", false);

	ret = fdt_pack(buf);
	if (ret) {
		pr_err("fdt_pack failed: %d\n", ret);
		return false;
	}

	if (!early_init_dt_verify(buf)) {
		pr_err("early_init_dt_verify failed on finalized embedded DTB\n");
		return false;
	}

	pr_info("finalized embedded 4.19 DTB (packed %u bytes)\n",
		fdt_totalsize(buf));
	return true;
}
