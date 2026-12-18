#include <errno.h>
#include <mach/mach_time.h>
#include <os/os_sync_wait_on_address.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL: %s (line %d, errno=%d)\n", #c, __LINE__, errno); return 1; } } while (0)

struct waiter_ctx {
	_Atomic uint32_t *word;
	_Atomic int waiting;
	_Atomic int woken;
	uint32_t expected;
};

static void *
waiter_fn(void *arg)
{
	struct waiter_ctx *ctx = arg;
	atomic_fetch_add(&ctx->waiting, 1);
	while (atomic_load(ctx->word) == ctx->expected) {
		int rc = os_sync_wait_on_address((void *)ctx->word, ctx->expected,
				sizeof(uint32_t), OS_SYNC_WAIT_ON_ADDRESS_NONE);
		if (rc < 0 && errno != EINTR) {
			return (void *)(intptr_t)1;
		}
	}
	atomic_fetch_add(&ctx->woken, 1);
	return NULL;
}

static void *
timed_waiter_fn(void *arg)
{
	struct waiter_ctx *ctx = arg;
	atomic_fetch_add(&ctx->waiting, 1);
	while (atomic_load(ctx->word) == ctx->expected) {
		int rc = os_sync_wait_on_address_with_timeout((void *)ctx->word, ctx->expected,
				sizeof(uint32_t), OS_SYNC_WAIT_ON_ADDRESS_NONE,
				OS_CLOCK_MACH_ABSOLUTE_TIME, 10ULL * NSEC_PER_SEC);
		if (rc < 0 && errno != EINTR) {
			return (void *)(intptr_t)1;
		}
	}
	atomic_fetch_add(&ctx->woken, 1);
	return NULL;
}

static uint64_t
now_ns(void)
{
	return clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
}

static uint64_t
ns_to_mach(uint64_t ns)
{
	mach_timebase_info_data_t tb;
	mach_timebase_info(&tb);
	return ns * tb.denom / tb.numer;
}

int
main(void)
{
	/* A wait that never ends (a lost deadline or timeout) kills the test instead of hanging it. */
	alarm(30);
	uint32_t val32 = 42;
	uint64_t val64 = (1ULL << 32) | 42U;
	uint64_t misalign_buf[2] = {0, 0};
	void *misalign4 = (char *)&misalign_buf[0] + 2;
	void *misalign8 = (char *)&misalign_buf[0] + 4;

	/* Value mismatch returns >= 0 (including 64-bit high-half mismatch). */
	CHECK(os_sync_wait_on_address(&val32, 0, sizeof(val32), OS_SYNC_WAIT_ON_ADDRESS_NONE) >= 0);
	CHECK(os_sync_wait_on_address(&val64, 42U, sizeof(val64), OS_SYNC_WAIT_ON_ADDRESS_NONE) >= 0);

	/* Validation errors return -1 with errno == EINVAL. */
	CHECK(os_sync_wait_on_address(NULL, 0, 4, 0) == -1 && errno == EINVAL);
	CHECK(os_sync_wait_on_address(&val32, 42, 2, 0) == -1 && errno == EINVAL);
	CHECK(os_sync_wait_on_address(&val32, 42, 4, 0x2) == -1 && errno == EINVAL);
	CHECK(os_sync_wait_on_address(misalign4, 0, 4, 0) == -1 && errno == EINVAL);
	CHECK(os_sync_wait_on_address(misalign8, 0, 8, 0) == -1 && errno == EINVAL);

	CHECK(os_sync_wake_by_address_any(NULL, 4, 0) == -1 && errno == EINVAL);
	CHECK(os_sync_wake_by_address_any(&val32, 2, 0) == -1 && errno == EINVAL);
	CHECK(os_sync_wake_by_address_any(&val32, 4, 0x2) == -1 && errno == EINVAL);
	CHECK(os_sync_wake_by_address_any(misalign4, 4, 0) == -1 && errno == EINVAL);
	CHECK(os_sync_wake_by_address_any(misalign8, 8, 0) == -1 && errno == EINVAL);

	CHECK(os_sync_wake_by_address_all(NULL, 4, 0) == -1 && errno == EINVAL);
	CHECK(os_sync_wake_by_address_all(&val32, 2, 0) == -1 && errno == EINVAL);
	CHECK(os_sync_wake_by_address_all(&val32, 4, 0x2) == -1 && errno == EINVAL);
	CHECK(os_sync_wake_by_address_all(misalign4, 4, 0) == -1 && errno == EINVAL);
	CHECK(os_sync_wake_by_address_all(misalign8, 8, 0) == -1 && errno == EINVAL);

	/* Zero waiters returns -1 with errno == ENOENT. */
	CHECK(os_sync_wake_by_address_any(&val32, sizeof(val32), OS_SYNC_WAKE_BY_ADDRESS_NONE) == -1 && errno == ENOENT);
	CHECK(os_sync_wake_by_address_all(&val64, sizeof(val64), OS_SYNC_WAKE_BY_ADDRESS_SHARED) == -1 && errno == ENOENT);

	/* Single waiter + wake_any. */
	_Atomic uint32_t word = 0;
	struct waiter_ctx ctx1 = { .word = &word, .waiting = 0, .woken = 0, .expected = 0 };
	pthread_t t1;
	CHECK(pthread_create(&t1, NULL, waiter_fn, &ctx1) == 0);
	while (atomic_load(&ctx1.waiting) < 1) {
		usleep(1000);
	}
	usleep(10000);
	atomic_store(&word, 1);
	CHECK(os_sync_wake_by_address_any((void *)&word, sizeof(uint32_t), OS_SYNC_WAKE_BY_ADDRESS_NONE) == 0);
	void *r1 = NULL;
	CHECK(pthread_join(t1, &r1) == 0 && r1 == NULL);
	CHECK(atomic_load(&ctx1.woken) == 1);

	/* Two waiters + wake_all. */
	struct waiter_ctx ctx2 = { .word = &word, .waiting = 0, .woken = 0, .expected = 1 };
	pthread_t t2, t3;
	CHECK(pthread_create(&t2, NULL, waiter_fn, &ctx2) == 0);
	CHECK(pthread_create(&t3, NULL, waiter_fn, &ctx2) == 0);
	while (atomic_load(&ctx2.waiting) < 2) {
		usleep(1000);
	}
	usleep(10000);
	atomic_store(&word, 2);
	CHECK(os_sync_wake_by_address_all((void *)&word, sizeof(uint32_t), OS_SYNC_WAKE_BY_ADDRESS_NONE) == 0);
	void *r2 = NULL, *r3 = NULL;
	CHECK(pthread_join(t2, &r2) == 0 && r2 == NULL);
	CHECK(pthread_join(t3, &r3) == 0 && r3 == NULL);
	CHECK(atomic_load(&ctx2.woken) == 2);

	/* #3957: a value mismatch returns at once, with or without a timeout or deadline. */
	uint32_t zero = 0;
	CHECK(os_sync_wait_on_address_with_timeout(&zero, 1, sizeof(zero),
			OS_SYNC_WAIT_ON_ADDRESS_NONE, OS_CLOCK_MACH_ABSOLUTE_TIME, 1000000) >= 0);
	CHECK(os_sync_wait_on_address_with_deadline(&zero, 1, sizeof(zero),
			OS_SYNC_WAIT_ON_ADDRESS_NONE, OS_CLOCK_MACH_ABSOLUTE_TIME,
			mach_absolute_time() + ns_to_mach(NSEC_PER_SEC)) >= 0);

	/* A zero timeout or deadline and an unknown clock are EINVAL. */
	/* (A mismatched value, so a missing check returns at once instead of blocking.) */
	CHECK(os_sync_wait_on_address_with_timeout(&zero, 1, 4, 0, OS_CLOCK_MACH_ABSOLUTE_TIME, 0) == -1 && errno == EINVAL);
	CHECK(os_sync_wait_on_address_with_deadline(&zero, 1, 4, 0, OS_CLOCK_MACH_ABSOLUTE_TIME, 0) == -1 && errno == EINVAL);
	CHECK(os_sync_wait_on_address_with_timeout(&zero, 1, 4, 0, (os_clockid_t)0, 1000000) == -1 && errno == EINVAL);
	CHECK(os_sync_wait_on_address_with_deadline(&zero, 1, 4, 0, (os_clockid_t)0, 1) == -1 && errno == EINVAL);
	CHECK(os_sync_wait_on_address_with_timeout(misalign4, 0, 4, 0, OS_CLOCK_MACH_ABSOLUTE_TIME, 1000000) == -1 && errno == EINVAL);

	/* With no waker, a matching value times out after about the timeout. */
	uint64_t t0 = now_ns();
	CHECK(os_sync_wait_on_address_with_timeout(&zero, 0, sizeof(zero), 0,
			OS_CLOCK_MACH_ABSOLUTE_TIME, 200 * NSEC_PER_MSEC) == -1 && errno == ETIMEDOUT);
	CHECK(now_ns() - t0 >= 150 * NSEC_PER_MSEC);
	CHECK(now_ns() - t0 < 2 * NSEC_PER_SEC);

	/* A deadline already in the past times out without blocking. */
	t0 = now_ns();
	CHECK(os_sync_wait_on_address_with_deadline(&zero, 0, sizeof(zero), 0,
			OS_CLOCK_MACH_ABSOLUTE_TIME, 1) == -1 && errno == ETIMEDOUT);
	CHECK(now_ns() - t0 < NSEC_PER_SEC);

	/* A wake ends a timed wait before its timeout. */
	_Atomic uint32_t tword = 0;
	struct waiter_ctx tctx = { .word = &tword, .waiting = 0, .woken = 0, .expected = 0 };
	pthread_t tt;
	t0 = now_ns();
	CHECK(pthread_create(&tt, NULL, timed_waiter_fn, &tctx) == 0);
	while (atomic_load(&tctx.waiting) < 1) {
		usleep(1000);
	}
	usleep(10000);
	atomic_store(&tword, 1);
	/* ENOENT: the waiter saw the new value before it slept; the join below still checks it ends. */
	CHECK(os_sync_wake_by_address_any((void *)&tword, sizeof(uint32_t), OS_SYNC_WAKE_BY_ADDRESS_NONE) == 0 || errno == ENOENT);
	void *rt = NULL;
	CHECK(pthread_join(tt, &rt) == 0 && rt == NULL);
	CHECK(atomic_load(&tctx.woken) == 1);
	CHECK(now_ns() - t0 < 5 * NSEC_PER_SEC);

	/* A deadline in the future times out at the deadline (needs darling-xnu with ULF_DEADLINE). */
	uint64_t zero64 = 0;
	t0 = now_ns();
	CHECK(os_sync_wait_on_address_with_deadline(&zero64, 0, sizeof(zero64), 0,
			OS_CLOCK_MACH_ABSOLUTE_TIME, mach_absolute_time() + ns_to_mach(200 * NSEC_PER_MSEC)) == -1 && errno == ETIMEDOUT);
	CHECK(now_ns() - t0 >= 150 * NSEC_PER_MSEC);
	CHECK(now_ns() - t0 < 2 * NSEC_PER_SEC);

	puts("PASS");
	return 0;
}
