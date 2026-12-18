#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/ulock.h>

#include "os/os_sync_wait_on_address.h"

static bool
ulock_op(void *addr, size_t size, uint32_t flags, uint32_t *op)
{
	if (addr == NULL || (size != 4 && size != 8) ||
			((uintptr_t)addr & (size - 1)) != 0 ||
			(flags & ~OS_SYNC_WAIT_ON_ADDRESS_SHARED) != 0) {
		errno = EINVAL;
		return false;
	}
	if (flags & OS_SYNC_WAIT_ON_ADDRESS_SHARED) {
		*op = (size == 8) ? UL_COMPARE_AND_WAIT64_SHARED : UL_COMPARE_AND_WAIT_SHARED;
	} else {
		*op = (size == 8) ? UL_COMPARE_AND_WAIT64 : UL_COMPARE_AND_WAIT;
	}
	return true;
}

static int
wait_on_address(void *addr, uint64_t value, size_t size,
		os_sync_wait_on_address_flags_t flags, uint32_t extra_op, uint64_t timeout)
{
	uint32_t op;
	if (!ulock_op(addr, size, flags, &op)) {
		return -1;
	}
	int ret = __ulock_wait2(op | extra_op | ULF_NO_ERRNO, addr, value, timeout, 0);
	if (ret < 0) {
		errno = -ret;
		return -1;
	}
	return ret;
}

int
os_sync_wait_on_address(void *addr, uint64_t value, size_t size,
		os_sync_wait_on_address_flags_t flags)
{
	return wait_on_address(addr, value, size, flags, 0, 0);
}

int
os_sync_wait_on_address_with_timeout(void *addr, uint64_t value, size_t size,
		os_sync_wait_on_address_flags_t flags, os_clockid_t clockid, uint64_t timeout_ns)
{
	if (clockid != OS_CLOCK_MACH_ABSOLUTE_TIME || timeout_ns == 0) {
		errno = EINVAL;
		return -1;
	}
	return wait_on_address(addr, value, size, flags, 0, timeout_ns);
}

int
os_sync_wait_on_address_with_deadline(void *addr, uint64_t value, size_t size,
		os_sync_wait_on_address_flags_t flags, os_clockid_t clockid, uint64_t deadline)
{
	if (clockid != OS_CLOCK_MACH_ABSOLUTE_TIME || deadline == 0) {
		errno = EINVAL;
		return -1;
	}
	return wait_on_address(addr, value, size, flags, ULF_DEADLINE, deadline);
}

static int
wake_by_address(void *addr, size_t size, os_sync_wake_by_address_flags_t flags,
		uint32_t extra_op)
{
	uint32_t op;
	if (!ulock_op(addr, size, flags, &op)) {
		return -1;
	}
	int ret = __ulock_wake(op | extra_op | ULF_NO_ERRNO, addr, 0);
	if (ret < 0) {
		errno = -ret;
		return -1;
	}
	return 0;
}

int
os_sync_wake_by_address_any(void *addr, size_t size,
		os_sync_wake_by_address_flags_t flags)
{
	return wake_by_address(addr, size, flags, 0);
}

int
os_sync_wake_by_address_all(void *addr, size_t size,
		os_sync_wake_by_address_flags_t flags)
{
	return wake_by_address(addr, size, flags, ULF_WAKE_ALL);
}
