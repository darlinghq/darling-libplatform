/*
 * Copyright (C) 2026 Lubos Dolezel
 *
 * The 8 byte atomic operations that GCC calls as functions on 32-bit PowerPC (it has no 64-bit load-reserve
 * instruction): all of them take one lock, so they are atomic with respect to each other, which is what the
 * C11 operations on 64-bit integers need in the pthread implementation.
 */
#include <stdint.h>
#include <stdbool.h>

static volatile int atomic8_lock;

static inline void atomic8_enter(void)
{
	while (__sync_lock_test_and_set(&atomic8_lock, 1)) {
	}
}

static inline void atomic8_leave(void)
{
	__sync_lock_release(&atomic8_lock);
}

uint64_t __atomic_load_8(const volatile void *ptr, int memorder)
{
	atomic8_enter();
	uint64_t value = *(const volatile uint64_t *)ptr;
	atomic8_leave();
	return value;
}

void __atomic_store_8(volatile void *ptr, uint64_t value, int memorder)
{
	atomic8_enter();
	*(volatile uint64_t *)ptr = value;
	atomic8_leave();
}

uint64_t __atomic_exchange_8(volatile void *ptr, uint64_t value, int memorder)
{
	atomic8_enter();
	uint64_t old = *(volatile uint64_t *)ptr;
	*(volatile uint64_t *)ptr = value;
	atomic8_leave();
	return old;
}

bool __atomic_compare_exchange_8(volatile void *ptr, void *expected, uint64_t desired, int success, int failure)
{
	bool exchanged;
	atomic8_enter();
	uint64_t current = *(volatile uint64_t *)ptr;
	if (current == *(uint64_t *)expected) {
		*(volatile uint64_t *)ptr = desired;
		exchanged = true;
	} else {
		*(uint64_t *)expected = current;
		exchanged = false;
	}
	atomic8_leave();
	return exchanged;
}

#define FETCH_OP(name, op) \
uint64_t __atomic_fetch_##name##_8(volatile void *ptr, uint64_t value, int memorder) \
{ \
	atomic8_enter(); \
	uint64_t old = *(volatile uint64_t *)ptr; \
	*(volatile uint64_t *)ptr = old op value; \
	atomic8_leave(); \
	return old; \
}

FETCH_OP(add, +)
FETCH_OP(sub, -)
FETCH_OP(and, &)
FETCH_OP(or, |)
FETCH_OP(xor, ^)

// The older __sync names of the same operations
uint64_t __sync_fetch_and_add_8(volatile void *ptr, uint64_t value) { return __atomic_fetch_add_8(ptr, value, 5); }
uint64_t __sync_fetch_and_sub_8(volatile void *ptr, uint64_t value) { return __atomic_fetch_sub_8(ptr, value, 5); }
uint64_t __sync_add_and_fetch_8(volatile void *ptr, uint64_t value) { return __atomic_fetch_add_8(ptr, value, 5) + value; }
uint64_t __sync_sub_and_fetch_8(volatile void *ptr, uint64_t value) { return __atomic_fetch_sub_8(ptr, value, 5) - value; }
bool __sync_bool_compare_and_swap_8(volatile void *ptr, uint64_t expected, uint64_t desired)
{
	return __atomic_compare_exchange_8(ptr, &expected, desired, 5, 5);
}
