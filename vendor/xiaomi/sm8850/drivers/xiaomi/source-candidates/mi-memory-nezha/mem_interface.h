/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _NEZHA_MI_MEMORY_INTERFACE_H_
#define _NEZHA_MI_MEMORY_INTERFACE_H_

#include <scsi/scsi_device.h>
#include <scsi/scsi_common.h>
#include <ufs/ufshcd.h>

#define SD_ASCII_STD true
#define SD_RAW false

int ufs_get_string_desc(struct ufs_hba *hba, void *buf, int size,
			enum device_desc_param param, bool ascii);
int ufs_read_desc_param(struct ufs_hba *hba, enum desc_idn id, u8 index,
			u8 offset, void *buf, u8 size);
int mi_memory_read_descriptor(struct ufs_hba *hba, enum desc_idn id, u8 index,
			      void *buf, int *size);
int scsi_exec_req(struct scsi_device *sdev, const unsigned char *cmd,
		  int data_direction, void *buffer, unsigned int bufflen,
		  struct scsi_sense_hdr *sshdr, int timeout, int retries,
		  int *resid);

#endif
