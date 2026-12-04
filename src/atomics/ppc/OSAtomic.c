/*
 * Copyright (C) 2026 Lubos Dolezel
 *
 * The OSAtomic functions of <libkern/OSAtomic.h> for the 32-bit PowerPC slice, written from the
 * documented behaviour of the interface.
 *
 * The 32-bit operations are the GCC __atomic builtins (lwarx/stwcx. loops), with no ordering for the
 * plain names and a full barrier for the "Barrier" names. The 32-bit PowerPC processors before the G5
 * have no 64-bit atomic instructions, so the 64-bit operations and the queues, which need to change
 * more than a word at once, run under one spin lock; that makes them atomic with respect to each
 * other, as the interface asks.
 *
 * The public header is not included: it defines some of these names as inline functions.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef int64_t OSAtomic_int64_aligned64_t __attribute__((aligned(8)));
typedef volatile struct { void *opaque1; long opaque2; } OSQueueHead;
typedef volatile struct { void *opaque1; void *opaque2; int opaque3; } OSFifoQueueHead;

#define RELAXED __ATOMIC_RELAXED
#define BARRIER __ATOMIC_SEQ_CST

/* The lock the 64-bit operations and the queues share. */
static volatile uint32_t _ppc_atomic_lock;

static inline void
_ppc_atomic_lock_acquire(void)
{
	while (__atomic_exchange_n(&_ppc_atomic_lock, 1, __ATOMIC_ACQUIRE)) {
	}
}

static inline void
_ppc_atomic_lock_release(void)
{
	__atomic_store_n(&_ppc_atomic_lock, 0, __ATOMIC_RELEASE);
}

void
OSMemoryBarrier(void)
{
	__atomic_thread_fence(BARRIER);
}

/* 32-bit arithmetic: the new value is returned */
#define ADD32(name, order) \
	int32_t name(int32_t amount, volatile int32_t *value) \
	{ return __atomic_add_fetch(value, amount, order); }
ADD32(OSAtomicAdd32, RELAXED)
ADD32(OSAtomicAdd32Barrier, BARRIER)

#define STEP32(name, op, order) \
	int32_t name(volatile int32_t *value) \
	{ return __atomic_##op##_fetch(value, 1, order); }
STEP32(OSAtomicIncrement32, add, RELAXED)
STEP32(OSAtomicIncrement32Barrier, add, BARRIER)
STEP32(OSAtomicDecrement32, sub, RELAXED)
STEP32(OSAtomicDecrement32Barrier, sub, BARRIER)

/* Bitwise operations: the new value, or for the Orig variants the old one */
#define BITOP32_NEW(name, op, order) \
	int32_t name(uint32_t mask, volatile uint32_t *value) \
	{ return (int32_t)__atomic_##op##_fetch(value, mask, order); }
#define BITOP32_ORIG(name, op, order) \
	int32_t name(uint32_t mask, volatile uint32_t *value) \
	{ return (int32_t)__atomic_fetch_##op(value, mask, order); }
BITOP32_NEW(OSAtomicOr32, or, RELAXED)
BITOP32_NEW(OSAtomicOr32Barrier, or, BARRIER)
BITOP32_NEW(OSAtomicAnd32, and, RELAXED)
BITOP32_NEW(OSAtomicAnd32Barrier, and, BARRIER)
BITOP32_NEW(OSAtomicXor32, xor, RELAXED)
BITOP32_NEW(OSAtomicXor32Barrier, xor, BARRIER)
BITOP32_ORIG(OSAtomicOr32Orig, or, RELAXED)
BITOP32_ORIG(OSAtomicOr32OrigBarrier, or, BARRIER)
BITOP32_ORIG(OSAtomicAnd32Orig, and, RELAXED)
BITOP32_ORIG(OSAtomicAnd32OrigBarrier, and, BARRIER)
BITOP32_ORIG(OSAtomicXor32Orig, xor, RELAXED)
BITOP32_ORIG(OSAtomicXor32OrigBarrier, xor, BARRIER)

/* Compare and swap: true when the swap was made */
#define CAS(name, type, order) \
	bool name(type old_value, type new_value, volatile type *value) \
	{ return __atomic_compare_exchange_n(value, &old_value, new_value, 0, order, __ATOMIC_RELAXED); }
CAS(OSAtomicCompareAndSwap32, int32_t, RELAXED)
CAS(OSAtomicCompareAndSwap32Barrier, int32_t, BARRIER)
CAS(OSAtomicCompareAndSwapInt, int, RELAXED)
CAS(OSAtomicCompareAndSwapIntBarrier, int, BARRIER)
CAS(OSAtomicCompareAndSwapLong, long, RELAXED)
CAS(OSAtomicCompareAndSwapLongBarrier, long, BARRIER)
CAS(OSAtomicCompareAndSwapPtr, void *, RELAXED)
CAS(OSAtomicCompareAndSwapPtrBarrier, void *, BARRIER)

/* Bit operations: bit 0 is the most significant bit of the byte at the address, bit 8 the one of the next byte */
#define BITTEST(name, setting, order) \
	bool name(uint32_t n, volatile void *address) \
	{ \
		volatile uint8_t *byte = (volatile uint8_t *)address + (n >> 3); \
		uint8_t mask = (uint8_t)(0x80u >> (n & 7)); \
		uint8_t old_byte = setting ? __atomic_fetch_or(byte, mask, order) \
		                           : __atomic_fetch_and(byte, (uint8_t)~mask, order); \
		return (old_byte & mask) != 0; \
	}
BITTEST(OSAtomicTestAndSet, 1, RELAXED)
BITTEST(OSAtomicTestAndSetBarrier, 1, BARRIER)
BITTEST(OSAtomicTestAndClear, 0, RELAXED)
BITTEST(OSAtomicTestAndClearBarrier, 0, BARRIER)

/* 64-bit operations, under the lock */
#define ADD64(name) \
	int64_t name(int64_t amount, volatile OSAtomic_int64_aligned64_t *value) \
	{ \
		_ppc_atomic_lock_acquire(); \
		int64_t result = *value += amount; \
		_ppc_atomic_lock_release(); \
		return result; \
	}
ADD64(OSAtomicAdd64)
ADD64(OSAtomicAdd64Barrier)

#define STEP64(name, delta) \
	int64_t name(volatile OSAtomic_int64_aligned64_t *value) \
	{ \
		_ppc_atomic_lock_acquire(); \
		int64_t result = *value += (delta); \
		_ppc_atomic_lock_release(); \
		return result; \
	}
STEP64(OSAtomicIncrement64, 1)
STEP64(OSAtomicIncrement64Barrier, 1)
STEP64(OSAtomicDecrement64, -1)
STEP64(OSAtomicDecrement64Barrier, -1)

#define CAS64(name) \
	bool name(int64_t old_value, int64_t new_value, volatile OSAtomic_int64_aligned64_t *value) \
	{ \
		bool swapped = false; \
		_ppc_atomic_lock_acquire(); \
		if (*value == old_value) { \
			*value = new_value; \
			swapped = true; \
		} \
		_ppc_atomic_lock_release(); \
		return swapped; \
	}
CAS64(OSAtomicCompareAndSwap64)
CAS64(OSAtomicCompareAndSwap64Barrier)

/* The lock-free LIFO queue: the head and a count of the changes. The link of an element is at the offset. */
void
OSAtomicEnqueue(OSQueueHead *list, void *element, size_t offset)
{
	_ppc_atomic_lock_acquire();
	*(void * volatile *)((char *)element + offset) = list->opaque1;
	list->opaque1 = element;
	list->opaque2++;
	_ppc_atomic_lock_release();
}

void *
OSAtomicDequeue(OSQueueHead *list, size_t offset)
{
	_ppc_atomic_lock_acquire();
	void *element = list->opaque1;
	if (element) {
		list->opaque1 = *(void * volatile *)((char *)element + offset);
		list->opaque2++;
	}
	_ppc_atomic_lock_release();
	return element;
}

/* The FIFO queue: the head and the tail */
void
OSAtomicFifoEnqueue(OSFifoQueueHead *list, void *element, size_t offset)
{
	_ppc_atomic_lock_acquire();
	*(void * volatile *)((char *)element + offset) = NULL;
	if (list->opaque2) {
		*(void * volatile *)((char *)list->opaque2 + offset) = element;
	} else {
		list->opaque1 = element;
	}
	list->opaque2 = element;
	_ppc_atomic_lock_release();
}

void *
OSAtomicFifoDequeue(OSFifoQueueHead *list, size_t offset)
{
	_ppc_atomic_lock_acquire();
	void *element = list->opaque1;
	if (element) {
		list->opaque1 = *(void * volatile *)((char *)element + offset);
		if (!list->opaque1) {
			list->opaque2 = NULL;
		}
	}
	_ppc_atomic_lock_release();
	return element;
}
