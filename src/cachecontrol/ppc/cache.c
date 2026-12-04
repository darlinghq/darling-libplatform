/*
 * Copyright (C) 2026 Lubos Dolezel
 *
 * sys_icache_invalidate and sys_dcache_flush (see <libkern/OSCacheControl.h>) for PowerPC. The stride of 32 bytes is
 * the smallest cache line of the processors of the architecture, so every line of the range is reached.
 */
#include <stddef.h>
#include <stdint.h>
#include <libkern/OSCacheControl.h>

#define CACHE_LINE 32

void sys_icache_invalidate(void *start, size_t len)
{
	uintptr_t first = (uintptr_t)start & ~(uintptr_t)(CACHE_LINE - 1);
	uintptr_t end = (uintptr_t)start + len;
	uintptr_t p;

	/* the data cache lines are written back to memory, then the instruction cache lines are dropped */
	for (p = first; p < end; p += CACHE_LINE)
		__asm__ __volatile__("dcbst 0,%0" : : "r"(p) : "memory");
	__asm__ __volatile__("sync" : : : "memory");
	for (p = first; p < end; p += CACHE_LINE)
		__asm__ __volatile__("icbi 0,%0" : : "r"(p) : "memory");
	__asm__ __volatile__("sync\n\tisync" : : : "memory");
}

void sys_dcache_flush(void *start, size_t len)
{
	uintptr_t first = (uintptr_t)start & ~(uintptr_t)(CACHE_LINE - 1);
	uintptr_t end = (uintptr_t)start + len;
	uintptr_t p;

	for (p = first; p < end; p += CACHE_LINE)
		__asm__ __volatile__("dcbf 0,%0" : : "r"(p) : "memory");
	__asm__ __volatile__("sync" : : : "memory");
}
