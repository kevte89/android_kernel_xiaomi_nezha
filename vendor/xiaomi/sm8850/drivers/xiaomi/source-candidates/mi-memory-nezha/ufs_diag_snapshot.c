// SPDX-License-Identifier: GPL-2.0-only
/* Nezha OS4.0.5.0 diagnostic snapshot format; see provenance.json. */
#include <linux/errno.h>
#include <linux/types.h>

#ifdef __KERNEL__
#include <linux/string.h>
#else
#include <string.h>
#endif

#define MI_UFS_SNAPSHOT_SIZE	0xa68U
#define MI_UFS_COUNTER_BYTES	0x8a0U
#define MI_UFS_RECORD_OFFSET	0x8a0U
#define MI_UFS_RECORD_SIZE	12U
#define MI_UFS_COUNT_OFFSET	0xa20U
#define MI_UFS_NATIVE_RECORD_MAX	33U

static __u32 mi_ufs_load_le32(const __u8 *p)
{
	return (__u32)p[0] | (__u32)p[1] << 8 |
	       (__u32)p[2] << 16 | (__u32)p[3] << 24;
}

static __u64 mi_ufs_load_le64(const __u8 *p)
{
	return (__u64)mi_ufs_load_le32(p) |
	       (__u64)mi_ufs_load_le32(p + 4) << 32;
}

static void mi_ufs_store_le64(__u8 *p, __u64 value)
{
	unsigned int i;

	for (i = 0; i < 8; i++)
		p[i] = value >> (i * 8);
}

/* Buffers contain native serialized data, never a private ufs_hba layout. */
int mi_ufs_diag_snapshot_merge(void *destination, unsigned int destination_size,
			       const void *source, unsigned int source_size)
{
	__u8 *dst = destination;
	const __u8 *src = source;
	unsigned long d = (unsigned long)destination;
	unsigned long s = (unsigned long)source;
	unsigned int count, offset;
	__u32 native_count;

	if (!dst || !src)
		return -EINVAL;
	if (destination_size < MI_UFS_SNAPSHOT_SIZE ||
	    source_size < MI_UFS_SNAPSHOT_SIZE)
		return -EMSGSIZE;
	if ((d < s && s - d < MI_UFS_SNAPSHOT_SIZE) ||
	    (s < d && d - s < MI_UFS_SNAPSHOT_SIZE))
		return -EINVAL;

	native_count = mi_ufs_load_le32(src + MI_UFS_COUNT_OFFSET);
	/* The native loop skips non-positive signed counts and permits entry32. */
	count = native_count & 0x80000000U ? 0 : native_count;
	if (count > MI_UFS_NATIVE_RECORD_MAX)
		return -EBADMSG;

	/* Native unsigned additions wrap; snapshot metadata is not copied wholesale. */
	for (offset = 0; offset < MI_UFS_COUNTER_BYTES; offset += 8)
		mi_ufs_store_le64(dst + offset,
				 mi_ufs_load_le64(dst + offset) +
				 mi_ufs_load_le64(src + offset));
	memmove(dst + MI_UFS_RECORD_OFFSET, src + MI_UFS_RECORD_OFFSET,
		count * MI_UFS_RECORD_SIZE);
	return 0;
}
