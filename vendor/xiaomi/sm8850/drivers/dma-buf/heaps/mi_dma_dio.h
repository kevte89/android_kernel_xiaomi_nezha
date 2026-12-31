#ifndef _MI_DMA_DIO_H
#define _MI_DMA_DIO_H

#include <linux/types.h>

struct dma_buf;
struct dma_heap;
struct page;

struct dma_dio_file_task;
struct dma_dio_file;

struct dma_dio_operations {
	struct dma_dio_file_task *(*dma_dio_declare_file_read)(struct dma_dio_file *dio_file);
	int (*dma_dio_gather_file_page)(struct dma_dio_file_task *dio_ftask,
					struct page *page);
	void (*dma_dio_cancel_file_read)(struct dma_dio_file_task *dio_ftask);
	int (*dma_dio_end_file_read)(struct dma_dio_file_task *dio_ftask);
	size_t (*dma_dio_alloc_size)(struct dma_dio_file *dio_file);
};

struct dma_buf *system_heap_allocate_async_read(struct dma_dio_operations *ops,
		struct dma_heap *heap, struct dma_dio_file *dio_file,
		u32 fd_flags, u64 heap_flags);

#endif /* _MI_DMA_DIO_H */
