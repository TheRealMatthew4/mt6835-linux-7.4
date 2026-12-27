/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright (c) 2026 TheRealMatthew4 */
/* 5.15 vendor kernel -> 7.4: the few calls that were renamed or do not exist here. */
#pragma once
#include <linux/iosys-map.h>
#include <linux/string.h>
#include <linux/timer.h>
#include <linux/vmalloc.h>
#include <media/videobuf2-v4l2.h>
#define dma_buf_map		iosys_map
#define DMA_BUF_MAP_INIT_VADDR	IOSYS_MAP_INIT_VADDR
#define del_timer_sync		timer_delete_sync
#define from_timer		timer_container_of
/* the kernel dropped strncpy(); same behaviour for the vendor's log strings */
static inline char *vegas_strncpy(char *d, const char *s, size_t n)
{
	size_t len = strnlen(s, n);

	memcpy(d, s, len);
	memset(d + len, 0, n - len);
	return d;
}
#define strncpy(d, s, n)	vegas_strncpy(d, s, n)
/* larb power follows the device links the IOMMU driver creates */
#define mtk_smi_larb_get(d)	pm_runtime_resume_and_get(d)
#define mtk_smi_larb_put(d)	pm_runtime_put_sync(d)
#define mtk_smi_dbg_hang_detect(s)	do { } while (0)
/* vendor DMA heaps (secure and Wi-Fi display buffers) are not present */
struct dma_heap;
static inline struct dma_heap *dma_heap_find(const char *n) { return NULL; }
static inline struct dma_buf *dma_heap_buffer_alloc(struct dma_heap *h, size_t len,
		u32 fd_flags, u64 heap_flags) { return ERR_PTR(-ENODEV); }
static inline void dma_heap_buffer_free(struct dma_buf *b) { }
