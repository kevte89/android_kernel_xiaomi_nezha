// SPDX-License-Identifier: GPL-2.0
/*
 * Xiaomi memory descriptor and SCSI transport, ported to Linux 6.12.
 * Based on MiCode erhu-w-oss drivers/scsi/mi_ufs/mi-memory/mem_interface.c
 * and the Linux SCSI queueing library:
 * Copyright (C) 1999 Eric Youngdale
 * Copyright (C) 2014 Christoph Hellwig
 */
#include <linux/blk-mq.h>
#include <linux/blkdev.h>
#include <linux/kernel.h>
#include <linux/nls.h>
#include <linux/pm_runtime.h>
#include <linux/slab.h>
#include <linux/unaligned.h>
#include <scsi/scsi.h>
#include <scsi/scsi_cmnd.h>
#include <scsi/scsi_host.h>

#include "mem_interface.h"
#include "../../../ufs/host/ufs-qcom.h"

static int mi_memory_pm_get(struct ufs_hba *hba, struct scsi_device **out)
{
	struct scsi_device *sdev;
	unsigned long flags;
	int ret;

	if (!hba || !hba->host || !out)
		return -EINVAL;
	spin_lock_irqsave(hba->host->host_lock, flags);
	sdev = hba->ufs_device_wlun;
	ret = sdev ? scsi_device_get(sdev) : -ENODEV;
	spin_unlock_irqrestore(hba->host->host_lock, flags);
	if (ret)
		return ret;
	ret = scsi_autopm_get_device(sdev);
	if (ret) {
		scsi_device_put(sdev);
		return ret;
	}
	*out = sdev;
	return 0;
}

static void mi_memory_pm_put(struct scsi_device *sdev)
{
	scsi_autopm_put_device(sdev);
	scsi_device_put(sdev);
}

int mi_memory_read_descriptor(struct ufs_hba *hba, enum desc_idn id, u8 index,
			      void *buf, int *size)
{
	struct scsi_device *sdev;
	u8 *bytes = buf;
	int capacity, ret;

	if (!buf || !size || *size < QUERY_DESC_HDR_SIZE ||
	    *size > QUERY_DESC_MAX_SIZE)
		return -EINVAL;
	capacity = *size;
	ret = mi_memory_pm_get(hba, &sdev);
	if (ret)
		return ret;
	ret = mi_ufshcd_query_descriptor_retry(hba, UPIU_QUERY_OPCODE_READ_DESC,
					       id, index, 0, buf, size);
	mi_memory_pm_put(sdev);
	if (ret)
		return ret;
	if (*size < QUERY_DESC_HDR_SIZE || *size > capacity ||
	    bytes[QUERY_DESC_LENGTH_OFFSET] < QUERY_DESC_HDR_SIZE ||
	    bytes[QUERY_DESC_LENGTH_OFFSET] > *size ||
	    bytes[QUERY_DESC_DESC_TYPE_OFFSET] != id)
		return -EPROTO;
	*size = bytes[QUERY_DESC_LENGTH_OFFSET];
	return 0;
}

int ufs_read_desc_param(struct ufs_hba *hba, enum desc_idn id, u8 index,
			u8 offset, void *buf, u8 size)
{
	u8 *descriptor;
	int length = QUERY_DESC_MAX_SIZE;
	int ret;

	if (!buf || (size != 1 && size != 2 && size != 4 && size != 8))
		return -EINVAL;
	descriptor = kmalloc(length, GFP_KERNEL);
	if (!descriptor)
		return -ENOMEM;
	ret = mi_memory_read_descriptor(hba, id, index, descriptor, &length);
	if (ret)
		goto out;
	if ((unsigned int)offset + size > length) {
		ret = -EPROTO;
		goto out;
	}
	switch (size) {
	case 1:
		*(u8 *)buf = descriptor[offset];
		break;
	case 2:
		put_unaligned(get_unaligned_be16(descriptor + offset), (u16 *)buf);
		break;
	case 4:
		put_unaligned(get_unaligned_be32(descriptor + offset), (u32 *)buf);
		break;
	case 8:
		put_unaligned(get_unaligned_be64(descriptor + offset), (u64 *)buf);
		break;
	}
out:
	kfree(descriptor);
	return ret;
}

int ufs_get_string_desc(struct ufs_hba *hba, void *buf, int size,
			enum device_desc_param param, bool ascii)
{
	u8 *descriptor, *output = buf;
	u8 *converted = NULL;
	int length = QUERY_DESC_MAX_SIZE;
	int ret, index, payload, pos, count;

	if (!buf || size <= 0)
		return -EINVAL;
	descriptor = kmalloc(length, GFP_KERNEL);
	if (!descriptor)
		return -ENOMEM;
	ret = mi_memory_read_descriptor(hba, QUERY_DESC_IDN_DEVICE, 0,
					descriptor, &length);
	if (ret)
		goto out;
	if ((unsigned int)param >= length) {
		ret = -EPROTO;
		goto out;
	}
	index = descriptor[param];
	if (!index) {
		ret = -ENODATA;
		goto out;
	}
	length = QUERY_DESC_MAX_SIZE;
	ret = mi_memory_read_descriptor(hba, QUERY_DESC_IDN_STRING, index,
					descriptor, &length);
	if (ret)
		goto out;
	payload = length - QUERY_DESC_HDR_SIZE;
	if (!payload && param != DEVICE_DESC_PARAM_SN) {
		output[0] = '\0';
		ret = 0;
		goto out;
	}
	if (ascii) {
		int capacity;

		if (payload & 1) {
			ret = -EPROTO;
			goto out;
		}
		capacity = payload / 2 * 3 + 1;
		converted = kmalloc(capacity, GFP_KERNEL);
		if (!converted) {
			ret = -ENOMEM;
			goto out;
		}
		ret = utf16s_to_utf8s((wchar_t *)(descriptor + QUERY_DESC_HDR_SIZE),
				      payload / 2, UTF16_BIG_ENDIAN, converted, capacity - 1);
		if (ret < 0)
			goto out;
		if (ret >= size) {
			ret = -ENOSPC;
			goto out;
		}
		memcpy(output, converted, ret);
		for (pos = 0; pos < ret; pos++)
			if (output[pos] < 0x20 || output[pos] > 0x7e)
				output[pos] = ' ';
		output[ret] = '\0';
		ret = 0;
	} else if (param == DEVICE_DESC_PARAM_SN) {
		/* "serial:" + two hex digits per payload byte + newline and NUL. */
		if (size < 9 + payload * 2) {
			ret = -ENOSPC;
			goto out;
		}
		count = scnprintf(buf, size, "serial:");
		for (pos = QUERY_DESC_HDR_SIZE; pos < length && count < size; pos++)
			count += scnprintf(output + count, size - count, "%02x",
					   descriptor[pos]);
		if (count < size)
			count += scnprintf(output + count, size - count, "\n");
		ret = count;
	} else {
		if (length > size) {
			ret = -ENOSPC;
			goto out;
		}
		memcpy(buf, descriptor, length);
		ret = 0;
	}
out:
	kfree(converted);
	kfree(descriptor);
	return ret;
}

int scsi_exec_req(struct scsi_device *sdev, const unsigned char *cmd,
		  int data_direction, void *buffer, unsigned int bufflen,
		  struct scsi_sense_hdr *sshdr, int timeout, int retries,
		  int *resid)
{
	struct request *req;
	struct scsi_cmnd *scmd;
	blk_opf_t opf;
	unsigned int command_len;
	int ret;

	if (!sdev || !cmd || (!buffer && bufflen))
		return -EINVAL;
	if (data_direction != DMA_TO_DEVICE && data_direction != DMA_FROM_DEVICE &&
	    data_direction != DMA_NONE)
		return -EINVAL;
	opf = data_direction == DMA_TO_DEVICE ? REQ_OP_DRV_OUT : REQ_OP_DRV_IN;
	req = scsi_alloc_request(sdev->request_queue, opf, BLK_MQ_REQ_PM);
	if (IS_ERR(req))
		return PTR_ERR(req);
	if (bufflen) {
		ret = blk_rq_map_kern(sdev->request_queue, req, buffer, bufflen,
				      GFP_NOIO);
		if (ret)
			goto out;
	}
	scmd = blk_mq_rq_to_pdu(req);
	command_len = cmd[0] == 0xc0 || cmd[0] == 0xd0 ? 16 : COMMAND_SIZE(cmd[0]);
	if (command_len > sizeof(scmd->cmnd)) {
		ret = -EINVAL;
		goto out;
	}
	scmd->cmd_len = command_len;
	memcpy(scmd->cmnd, cmd, command_len);
	scmd->allowed = retries;
	req->timeout = timeout;
	req->rq_flags |= RQF_QUIET | RQF_PM;
	blk_execute_rq(req, true);
	if (scmd->resid_len > 0 && scmd->resid_len <= bufflen)
		memset((u8 *)buffer + bufflen - scmd->resid_len, 0, scmd->resid_len);
	if (resid)
		*resid = scmd->resid_len;
	if (sshdr)
		scsi_normalize_sense(scmd->sense_buffer, scmd->sense_len, sshdr);
	ret = scmd->result;
out:
	blk_mq_free_request(req);
	return ret;
}
