// SPDX-License-Identifier: GPL-2.0
/*
 * Xiaomi UFS field firmware update support.
 * Copyright (C) 2019 Xiaomi Ltd.
 * Original authors: Shane Gao <gaoshan3@xiaomi.com>, Venco Du <duwenchao@xiaomi.com>
 * Ported using the published Xiaomi implementation and Nezha OS4.0.5.0 module.
 */
#define pr_fmt(fmt) "ufs_ffu: " fmt

#include <linux/blk-mq.h>
#include <linux/blkdev.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/device/class.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/rcupdate.h>
#include <linux/reboot.h>
#include <linux/slab.h>
#include <linux/unaligned.h>
#include <linux/workqueue.h>
#include <scsi/scsi.h>
#include <scsi/scsi_device.h>
#include <scsi/scsi_host.h>

#include "nezha_ffu_table.h"

#define FFU_BLOCK_SIZE 4096U
#define FFU_HEADER_STRIDE 256U
#define FFU_EXTERNAL_MAX ((FFU_BLOCK_SIZE / FFU_HEADER_STRIDE) - 1)
#define FFU_TRANSFER_SIZE (512U * 1024U)
#define FFU_PART_TRANSFER_BLOCKS 128U
#define FFU_BOOT_REASON 0x41

/* Existing Nezha providers; these are not local substitute implementations. */
extern int mi_scsi_execute_cmd(struct scsi_device *sdev, const unsigned char *cmd,
			      blk_opf_t opf, void *buffer, unsigned int bufflen,
			      int timeout, int retries,
			      const struct scsi_exec_args *args);
extern int ufs_scsi_read_partition(struct scsi_device *sdev, void *buf,
				   u32 lba, u32 blocks);
extern int ufs_scsi_write_partition(struct scsi_device *sdev, void *buf,
				    u32 lba, u32 blocks);
extern int ufs_ffu_reboot_reason_reboot(void *command);

struct ffu_context {
	struct delayed_work work;
	struct scsi_device *sdev;
	u64 part_start;
	u64 part_blocks;
	bool attempted;
};

struct ffu_inquiry {
	char vendor[9];
	char product[17];
	char revision[5];
};

struct ffu_disk_entry {
	char vendor[9];
	char product[17];
	char revision_from[5];
	char revision_to[5];
	__le64 offset;
	__le32 size;
} __packed;

static struct ffu_context *ffu_context;

static bool ffu_range_valid(struct ffu_context *ctx, u64 first, u64 blocks)
{
	u64 relative;

	if (!blocks || first < ctx->part_start || first > U32_MAX)
		return false;
	relative = first - ctx->part_start;
	return relative <= ctx->part_blocks && blocks <= ctx->part_blocks - relative &&
	       blocks - 1 <= U32_MAX - first;
}

static int ffu_read(struct ffu_context *ctx, void *buffer, u64 first, u32 blocks)
{
	u8 *cursor = buffer;
	u32 count;
	int ret;

	if (!ffu_range_valid(ctx, first, blocks))
		return -EINVAL;
	while (blocks) {
		count = min(blocks, FFU_PART_TRANSFER_BLOCKS);
		ret = ufs_scsi_read_partition(ctx->sdev, cursor, first, count);
		if (ret)
			return ret;
		first += count;
		blocks -= count;
		cursor += count * FFU_BLOCK_SIZE;
	}
	return 0;
}

/* The original partition checksum starts at zero and has no final XOR. */
static u32 ffu_partition_crc(const u8 *buffer, u32 size)
{
	u32 crc = 0;
	int bit;

	while (size--) {
		crc ^= *buffer++;
		for (bit = 0; bit < 8; bit++)
			crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
	}
	return crc;
}

static bool ffu_string_valid(const char *string, size_t capacity)
{
	size_t length = strnlen(string, capacity);

	return length && length < capacity;
}

static bool ffu_matches(const struct ffu_inquiry *inquiry,
			const struct nezha_ffu_image *image)
{
	return ffu_string_valid(image->vendor, sizeof(image->vendor)) &&
	       ffu_string_valid(image->product, sizeof(image->product)) &&
	       ffu_string_valid(image->revision_from, sizeof(image->revision_from)) &&
	       ffu_string_valid(image->revision_to, sizeof(image->revision_to)) &&
	       !strncmp(inquiry->vendor, image->vendor, strlen(image->vendor)) &&
	       !strncmp(inquiry->product, image->product, strlen(image->product));
}

static struct nezha_ffu_image *
ffu_get_images(struct ffu_context *ctx, const struct ffu_inquiry *inquiry,
	       unsigned int *nr_images)
{
	struct nezha_ffu_image *images;
	struct ffu_disk_entry entry;
	u8 *header, *payload;
	u64 offset, rounded;
	u32 count, bytes, expected;
	unsigned int i, nr = ARRAY_SIZE(nezha_ffu_images);
	int ret;

	*nr_images = nr;
	header = kzalloc(FFU_BLOCK_SIZE, GFP_KERNEL);
	if (!header)
		return ERR_PTR(-ENOMEM);
	ret = ffu_read(ctx, header, ctx->part_start, 1);
	if (ret || memcmp(header, "ffu", 4)) {
		kfree(header);
		return NULL;
	}
	count = get_unaligned_le32(header + 32);
	if (!count || count > FFU_EXTERNAL_MAX) {
		if (count > FFU_EXTERNAL_MAX)
			pr_err("invalid partition image count %u\n", count);
		kfree(header);
		return NULL;
	}
	images = kmalloc_array(nr + count, sizeof(*images), GFP_KERNEL);
	if (!images) {
		kfree(header);
		return ERR_PTR(-ENOMEM);
	}
	memcpy(images, nezha_ffu_images, sizeof(nezha_ffu_images));

	for (i = 0; i < count; i++) {
		struct nezha_ffu_image image = { 0 };

		memcpy(&entry, header + FFU_HEADER_STRIDE * (i + 1), sizeof(entry));
		memcpy(image.vendor, entry.vendor, sizeof(image.vendor));
		memcpy(image.product, entry.product, sizeof(image.product));
		memcpy(image.revision_from, entry.revision_from, sizeof(image.revision_from));
		memcpy(image.revision_to, entry.revision_to, sizeof(image.revision_to));
		if (!ffu_matches(inquiry, &image) ||
		    !strncmp(inquiry->revision, image.revision_to, strlen(image.revision_to)))
			continue;

		offset = get_unaligned_le64(&entry.offset);
		bytes = get_unaligned_le32(&entry.size);
		if (!offset || !IS_ALIGNED(offset, FFU_BLOCK_SIZE) || !bytes ||
		    bytes > 0xffffffU)
			continue;
		rounded = ALIGN((u64)bytes, FFU_BLOCK_SIZE);
		if (offset / FFU_BLOCK_SIZE >= ctx->part_blocks ||
		    rounded / FFU_BLOCK_SIZE > ctx->part_blocks - offset / FFU_BLOCK_SIZE)
			continue;

		payload = kzalloc(rounded, GFP_KERNEL);
		if (!payload)
			continue;
		ret = ffu_read(ctx, payload, ctx->part_start + offset / FFU_BLOCK_SIZE,
			       rounded / FFU_BLOCK_SIZE);
		expected = get_unaligned_le32(header + FFU_HEADER_STRIDE * (i + 1) +
					    sizeof(entry));
		if (ret || expected != ffu_partition_crc(payload, bytes)) {
			pr_err("partition image %u read/checksum failed: %d\n", i, ret);
			kfree(payload);
			continue;
		}
		image.image = payload;
		image.size = bytes;
		images[nr++] = image;
	}
	kfree(header);
	*nr_images = nr;
	return images;
}

static int ufs_scsi_write_buf(struct scsi_device *sdev, void *buffer,
			     u32 offset, u32 length)
{
	struct Scsi_Host *host = sdev->host;
	struct scsi_sense_hdr sshdr = { 0 };
	const struct scsi_exec_args args = {
		.sshdr = &sshdr,
		.req_flags = BLK_MQ_REQ_PM,
	};
	unsigned long flags;
	bool previous_noresume;
	u8 cdb[10] = { WRITE_BUFFER, 0x0e };
	int ret;

	if (!length || offset > 0xffffffU || length > 0xffffffU - offset)
		return -EINVAL;
	spin_lock_irqsave(host->host_lock, flags);
	ret = scsi_device_get(sdev);
	if (!ret && !scsi_device_online(sdev)) {
		scsi_device_put(sdev);
		ret = -ENODEV;
	}
	previous_noresume = host->eh_noresume;
	if (!ret)
		host->eh_noresume = 1;
	spin_unlock_irqrestore(host->host_lock, flags);
	if (ret)
		return ret;

	put_unaligned_be24(offset, cdb + 3);
	put_unaligned_be24(length, cdb + 6);
	ret = mi_scsi_execute_cmd(sdev, cdb, REQ_OP_DRV_OUT, buffer, length,
				 msecs_to_jiffies(15000), 0, &args);
	if (ret)
		sdev_printk(KERN_ERR, sdev, "firmware WRITE BUFFER failed %d, sense %x/%x/%x\n",
			 ret, sshdr.sense_key, sshdr.asc, sshdr.ascq);
	spin_lock_irqsave(host->host_lock, flags);
	host->eh_noresume = previous_noresume;
	spin_unlock_irqrestore(host->host_lock, flags);
	scsi_device_put(sdev);
	return ret;
}

static int ufs_fw_update_write(struct scsi_device *sdev,
			       const struct nezha_ffu_image *image)
{
	u8 *buffer;
	u32 offset, count;
	int ret = 0;

	if (!image->image || !image->size || image->size > 0xffffffU)
		return -EINVAL;
	buffer = kmemdup(image->image, image->size, GFP_KERNEL);
	if (!buffer)
		return -ENOMEM;
	for (offset = 0; offset < image->size; offset += count) {
		count = min(image->size - offset, FFU_TRANSFER_SIZE);
		ret = ufs_scsi_write_buf(sdev, buffer + offset, offset, count);
		if (ret)
			break;
	}
	kfree(buffer);
	return ret;
}

static int ffu_disk_child(struct device *device, void *unused)
{
	return device->class && !strcmp(device->class->name, "block");
}

static bool ffu_partition_snapshot(struct gendisk *disk, unsigned int number,
				   sector_t *start, sector_t *sectors,
				   char *name, size_t name_size)
{
	struct block_device *part;
	bool found = false;

	rcu_read_lock();
	part = xa_load(&disk->part_tbl, number);
	if (part && part->bd_meta_info) {
		*start = part->bd_start_sect;
		*sectors = bdev_nr_sectors(part);
		strscpy(name, (const char *)part->bd_meta_info->volname, name_size);
		found = true;
	}
	rcu_read_unlock();
	return found;
}

static bool get_ffu_partition_info(struct ffu_context *ctx)
{
	struct device *child;
	struct gendisk *disk;
	sector_t start, sectors;
	char label[PARTITION_META_INFO_VOLNAMELTH];
	unsigned int number, tries;
	bool found = false;

	child = device_find_child(&ctx->sdev->sdev_gendev, NULL, ffu_disk_child);
	if (!child)
		return false;
	disk = dev_to_disk(child);
	for (tries = 0; tries <= 10; tries++) {
		if (ffu_partition_snapshot(disk, 1, &start, &sectors, label, sizeof(label)))
			break;
		if (tries < 10)
			msleep(200);
	}
	if (tries > 10 || strcmp(label, "switch"))
		goto out;
	for (number = 5; number < 20; number++) {
		if (!ffu_partition_snapshot(disk, number, &start, &sectors,
					    label, sizeof(label)) || strcmp(label, "ffu"))
			continue;
		if (!IS_ALIGNED(start, FFU_BLOCK_SIZE >> SECTOR_SHIFT) ||
		    !IS_ALIGNED(sectors, FFU_BLOCK_SIZE >> SECTOR_SHIFT))
			break;
		ctx->part_start = start >> (12 - SECTOR_SHIFT);
		ctx->part_blocks = sectors >> (12 - SECTOR_SHIFT);
		found = ctx->part_blocks != 0;
		break;
	}
out:
	put_device(child);
	return found;
}

static void check_ffu_partition_fw_error(struct ffu_context *ctx,
					 unsigned int index)
{
	void *header;
	int ret;

	if (index < ARRAY_SIZE(nezha_ffu_images) ||
	    !ffu_range_valid(ctx, ctx->part_start, 1))
		return;
	header = kzalloc(FFU_BLOCK_SIZE, GFP_KERNEL);
	if (!header)
		return;
	ret = ufs_scsi_write_partition(ctx->sdev, header, ctx->part_start, 1);
	if (ret)
		pr_err("failed to invalidate failed partition image: %d\n", ret);
	kfree(header);
}

static void start_ffu(struct ffu_context *ctx)
{
	struct ffu_inquiry inquiry = { 0 };
	struct nezha_ffu_image *allocated;
	const struct nezha_ffu_image *images;
	const u8 *data;
	unsigned int i, nr_images;
	int ret;

	if (!ctx->sdev->inquiry || ctx->sdev->inquiry_len < 36)
		return;
	data = ctx->sdev->inquiry;
	memcpy(inquiry.vendor, data + 8, 8);
	memcpy(inquiry.product, data + 16, 16);
	memcpy(inquiry.revision, data + 32, 4);
	allocated = ffu_get_images(ctx, &inquiry, &nr_images);
	if (IS_ERR(allocated)) {
		pr_err("cannot prepare firmware checklist: %ld\n", PTR_ERR(allocated));
		return;
	}
	images = allocated ? allocated : nezha_ffu_images;
	for (i = 0; i < nr_images; i++) {
		if (!ffu_matches(&inquiry, &images[i]) ||
		    strncmp(inquiry.revision, images[i].revision_from,
			    strlen(images[i].revision_from)))
			continue;
		ret = ufs_fw_update_write(ctx->sdev, &images[i]);
		if (ret)
			check_ffu_partition_fw_error(ctx, i);
		msleep(20);
		ufs_ffu_reboot_reason_reboot(ret ? "ffuf" : "ffus");
		kernel_restart("ufs_ffu reboot");
		break;
	}
	if (allocated) {
		for (i = ARRAY_SIZE(nezha_ffu_images); i < nr_images; i++)
			kfree(allocated[i].image);
		kfree(allocated);
	}
}

static void ffu_delayed_work(struct work_struct *work)
{
	struct ffu_context *ctx = container_of(to_delayed_work(work),
					     struct ffu_context, work);
	struct device_node *memory;
	struct Scsi_Host *host;
	u32 battery_status = 0, boot_reason = 0;
	unsigned int lun;

	if (ctx->attempted)
		return;
	ctx->attempted = true;
	memory = of_find_node_by_path("/memory");
	if (!memory)
		return;
	of_property_read_u32(memory, "ufs_ffu_batterystatus", &battery_status);
	of_property_read_u32(memory, "ufs_ffu_bootreason", &boot_reason);
	of_node_put(memory);
	if (battery_status == 1 || boot_reason == FFU_BOOT_REASON)
		return;

	for (lun = 0; lun < 6; lun++) {
		host = scsi_host_lookup(0);
		if (!host)
			continue;
		ctx->sdev = scsi_device_lookup(host, 0, 0, lun);
		scsi_host_put(host);
		if (!ctx->sdev)
			continue;
		if (!ctx->sdev->host->hostt->proc_name ||
		    strncmp(ctx->sdev->host->hostt->proc_name, "ufshcd", 6)) {
			scsi_device_put(ctx->sdev);
			ctx->sdev = NULL;
			return;
		}
		if (get_ffu_partition_info(ctx)) {
			start_ffu(ctx);
			scsi_device_put(ctx->sdev);
			ctx->sdev = NULL;
			break;
		}
		scsi_device_put(ctx->sdev);
		ctx->sdev = NULL;
	}
}

static int __init ufs_ffu_init(void)
{
	ffu_context = kzalloc(sizeof(*ffu_context), GFP_KERNEL);
	if (!ffu_context)
		return -ENOMEM;
	INIT_DELAYED_WORK(&ffu_context->work, ffu_delayed_work);
	/* Original Nezha delay: three jiffies, not the older driver's 200 ms. */
	schedule_delayed_work(&ffu_context->work, 3);
	return 0;
}

static void __exit ufs_ffu_exit(void)
{
	cancel_delayed_work_sync(&ffu_context->work);
	kfree(ffu_context);
}

module_init(ufs_ffu_init);
module_exit(ufs_ffu_exit);
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Xiaomi Nezha UFS firmware update source candidate");
