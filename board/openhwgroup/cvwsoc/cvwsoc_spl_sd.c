// SPDX-License-Identifier: GPL-2.0+

#include <asm/byteorder.h>
#include <blk.h>
#include <dm.h>
#include <linux/errno.h>
#include <linux/string.h>
#include <memalign.h>
#include <mmc.h>
#include <part.h>
#include <part_efi.h>
#include <stdio.h>

#include "cvwsoc_spl.h"

static struct udevice *get_boot_dev(void)
{
	struct udevice *dev;
	struct mmc *mmc;
	int ret;

	ret = uclass_get_device_by_seq(UCLASS_MMC, 0, &dev);
	if (ret)
		return NULL;

	mmc = mmc_get_mmc_dev(dev);
	if (!mmc)
		return NULL;

	ret = mmc_init(mmc);
	if (ret)
		return NULL;

	return dev;
}

/* Compare an ASCII name against a GPT UTF-16LE name. */
static bool gpt_name_matches(const u8 *entry_name, const char *name)
{
	unsigned int i;

	for (i = 0; i < 36; i++) {
		if (entry_name[2 * i] != (u8)name[i] ||
		    entry_name[2 * i + 1] != 0)
			return false;

		if (!name[i])
			return true;
	}

	return name[36] == '\0';
}

#define GPT_BLOCK_SIZE 512
#define GPT_ENTRIES_PER_BLOCK (GPT_BLOCK_SIZE / sizeof(gpt_entry))

// FIXME: CRC validation and backup GPT header support
static int cvwsoc_part_get_info_by_name(struct blk_desc *desc, const char *name,
					struct disk_partition *info)
{
	ALLOC_CACHE_ALIGN_BUFFER(u8, buf, GPT_BLOCK_SIZE);
	const gpt_header *header = (const gpt_header *)buf;
	const gpt_entry *entries = (const gpt_entry *)buf;
	const gpt_entry *entry;
	u64 table_lba, first, last;
	u32 num_entries;
	u32 i;

	if (desc->blksz != GPT_BLOCK_SIZE || !name || !*name)
		return -EINVAL;

	/* Read GPT header. */
	if (blk_dread(desc, GPT_PRIMARY_PARTITION_TABLE_LBA, 1, buf) != 1)
		return -EIO;

	if (le64_to_cpu(header->signature) != GPT_HEADER_SIGNATURE_UBOOT)
		return -EINVAL;

	table_lba = le64_to_cpu(header->partition_entry_lba);
	num_entries = le32_to_cpu(header->num_partition_entries);

	if (le32_to_cpu(header->sizeof_partition_entry) != sizeof(gpt_entry) ||
	    !num_entries)
		return -EINVAL;

	if (!table_lba || table_lba >= desc->lba ||
	    DIV_ROUND_UP((u64)num_entries, GPT_ENTRIES_PER_BLOCK) >
		    desc->lba - table_lba)
		return -EINVAL;

	/* Search partition entries, one block at a time. */
	for (i = 0; i < num_entries; i++) {
		if (i % GPT_ENTRIES_PER_BLOCK == 0) {
			if (blk_dread(desc,
				      table_lba + i / GPT_ENTRIES_PER_BLOCK, 1,
				      buf) != 1)
				return -EIO;
		}

		entry = &entries[i % GPT_ENTRIES_PER_BLOCK];

		if (!gpt_name_matches((const u8 *)entry->partition_name, name))
			continue;

		first = le64_to_cpu(entry->starting_lba);
		last = le64_to_cpu(entry->ending_lba);

		if (!first || last < first || last >= desc->lba)
			return -EINVAL;

		memset(info, 0, sizeof(*info));
		info->start = first;
		info->size = last - first + 1;
		info->blksz = desc->blksz;

		return i + 1;
	}

	return -ENOENT;
}

static int load_partition(void *load_addr, const char *partition_name,
			  size_t max_size)
{

	char part_name[PART_NAME_LEN];
	struct disk_partition info;
	struct blk_desc *desc;
	struct udevice *dev;
	lbaint_t blkcnt;
	lbaint_t start;
	int ret;

	strncpy(part_name, partition_name, sizeof(part_name) - 1);
	part_name[sizeof(part_name) - 1] = '\0';

	dev = get_boot_dev();
	if (!dev)
		return -1;
	desc = blk_get_by_device(dev);
	if (!desc)
		return -1;

	ret = cvwsoc_part_get_info_by_name(desc, part_name, &info);
	if (ret > 0) {
		start = info.start;
	} else {
		log_debug("Partition %s not found\n", part_name);
		return -1;
	}

	// Check if it fits
	if (info.size > max_size / info.blksz) {
		log_debug("Partition %s is too large\n", part_name);
		return -1;
	}

	blkcnt = info.size;
	if (blk_dread(desc, start, blkcnt, load_addr) != blkcnt)
		return -EIO;

	return 0;
}

void cvwsoc_spl_sd(void)
{
	/* Preserve the SD boot order: OpenSBI, DTB, then U-Boot. */
	if (load_partition((void *)CVWSOC_OPENSBI_LOAD_ADDR,
			   CVWSOC_OPENSBI_PARTITION, CVWSOC_OPENSBI_SIZE)) {
		puts("CVWSoC SPL: failed to load OpenSBI\n");
		return;
	}
	if (load_partition((void *)CVWSOC_DTB_LOAD_ADDR, CVWSOC_DTB_PARTITION,
			   CVWSOC_DTB_SIZE)) {
		puts("CVWSoC SPL: failed to load DTB\n");
		return;
	}
	if (load_partition((void *)CVWSOC_UBOOT_LOAD_ADDR,
			   CVWSOC_UBOOT_PARTITION, CVWSOC_UBOOT_SIZE)) {
		puts("CVWSoC SPL: failed to load U-Boot\n");
		return;
	}

	cvwsoc_spl_jump();
}
