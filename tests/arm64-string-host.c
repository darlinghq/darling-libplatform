/*
 * Host unit test for arm64 libplatform string/memory routines
 * (_platform_memcmp, _platform_strcmp, _platform_strncmp, _platform_memmove,
 * _platform_memset, _platform_bzero).
 *
 * Includes POSIX mmap + PROT_NONE guard-page tests verifying that neither
 * strcmp, strncmp, memcmp, memmove, memset, nor bzero reads/writes past the
 * NUL terminator or requested length boundary.
 *
 * Build on an arm64 host:
 *   cc -O2 -Wall -Wextra -Werror -fno-builtin -Itests/host-inc tests/arm64-string-host.c -o /tmp/arm64-string-host
 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#ifndef MAP_ANON
#define MAP_ANON MAP_ANONYMOUS
#endif

#if !defined(__arm64__) && defined(__aarch64__)
#define __arm64__ 1
#endif

/* Provide minimal declarations via tests/host-inc/platform/string.h. */
#include "../src/string/arm64/string.c"

static int ref_memcmp(const void *a, const void *b, size_t n)
{
	const unsigned char *p = a, *q = b;
	for (size_t i = 0; i < n; i++) {
		if (p[i] != q[i])
			return (int)p[i] - (int)q[i];
	}
	return 0;
}

static int ref_strcmp(const char *a, const char *b)
{
	const unsigned char *p = (const unsigned char *)a;
	const unsigned char *q = (const unsigned char *)b;
	for (;;) {
		if (*p != *q || *p == 0)
			return (int)*p - (int)*q;
		p++;
		q++;
	}
}

static int ref_strncmp(const char *a, const char *b, size_t n)
{
	const unsigned char *p = (const unsigned char *)a;
	const unsigned char *q = (const unsigned char *)b;
	for (size_t i = 0; i < n; i++) {
		if (p[i] != q[i] || p[i] == 0)
			return (int)p[i] - (int)q[i];
	}
	return 0;
}

static int sign_of(int v)
{
	return (v > 0) - (v < 0);
}

static unsigned char *alloc_guarded(size_t page_sz)
{
	unsigned char *p = mmap(NULL, 2 * page_sz, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
	assert(p != MAP_FAILED);
	assert(mprotect(p + page_sz, page_sz, PROT_NONE) == 0);
	return p;
}

static void test_memcmp(size_t page_sz)
{
	unsigned char *g1 = alloc_guarded(page_sz);
	unsigned char *g2 = alloc_guarded(page_sz);

	for (size_t len = 0; len <= 96; len++) {
		unsigned char *a = g1 + page_sz - len;
		unsigned char *b = g2 + page_sz - len;
		for (size_t i = 0; i < len; i++) {
			a[i] = (unsigned char)((i * 37u + 13u) & 0xffu);
			b[i] = a[i];
		}
		assert(_platform_memcmp(a, b, len) == 0);
		for (size_t pos = 0; pos < len; pos++) {
			unsigned char orig = b[pos];
			b[pos] = (unsigned char)(orig ^ 0x01u);
			assert(sign_of(_platform_memcmp(a, b, len)) == sign_of(ref_memcmp(a, b, len)));
			b[pos] = 0xffu;
			a[pos] = 0x7fu;
			assert(_platform_memcmp(a, b, len) == (int)0x7f - (int)0xff);
			a[pos] = 0x80u;
			b[pos] = 0x00u;
			assert(_platform_memcmp(a, b, len) == (int)0x80 - (int)0x00);
			a[pos] = orig;
			b[pos] = orig;
		}
	}

	/* Unequal alignments between a and b, with b flush against PROT_NONE. */
	for (size_t off1 = 0; off1 < 16; off1++) {
		for (size_t len = 0; len <= 48; len++) {
			unsigned char *a = g1 + page_sz - len - off1;
			unsigned char *b = g2 + page_sz - len;
			for (size_t i = 0; i < len; i++) {
				a[i] = (unsigned char)(0x81u + (i & 0x3fu));
				b[i] = a[i];
			}
			assert(_platform_memcmp(a, b, len) == 0);
			if (len > 0) {
				b[len - 1] ^= 0x80u;
				assert(_platform_memcmp(a, b, len) == ref_memcmp(a, b, len));
			}
		}
	}

	assert(munmap(g1, 2 * page_sz) == 0);
	assert(munmap(g2, 2 * page_sz) == 0);
}

static void test_strcmp_and_strncmp(size_t page_sz)
{
	unsigned char *g1 = alloc_guarded(page_sz);
	unsigned char *g2 = alloc_guarded(page_sz);

	/* Strings ending right at the PROT_NONE guard page, across all alignments and lengths 0..80.
	   Include high-bit equal bytes (0x81..0xff) so dropping `& ~a` in the zero-byte mask fails. */
	for (size_t len = 0; len <= 80; len++) {
		char *a = (char *)(g1 + page_sz - (len + 1));
		char *b = (char *)(g2 + page_sz - (len + 1));
		for (size_t i = 0; i < len; i++) {
			unsigned char ch = (i & 1u) ? (unsigned char)(0x81u + (i % 126u)) : (unsigned char)((i % 120u) + 1u);
			a[i] = (char)ch;
			b[i] = (char)ch;
		}
		a[len] = '\0';
		b[len] = '\0';
		assert(_platform_strcmp(a, b) == 0);
		assert(_platform_strncmp(a, b, len + 16) == 0);
		assert(_platform_strncmp(a, b, len) == 0);
		assert(_platform_strncmp(a, b, 0) == 0);

		/* Mismatch at every position: high-bit diff, a[pos]=='\0', and b[pos]=='\0'. */
		for (size_t pos = 0; pos < len; pos++) {
			unsigned char saved_a = (unsigned char)a[pos];
			unsigned char saved_b = (unsigned char)b[pos];

			a[pos] = (char)0x80;
			b[pos] = (char)0x7f;
			assert(_platform_strcmp(a, b) == (int)0x80 - (int)0x7f);
			assert(_platform_strncmp(a, b, len + 5) == (int)0x80 - (int)0x7f);
			assert(_platform_strncmp(a, b, pos) == 0);
			assert(_platform_strncmp(a, b, pos + 1) == (int)0x80 - (int)0x7f);

			a[pos] = '\0';
			b[pos] = (char)saved_b;
			assert(_platform_strcmp(a, b) == -(int)saved_b);
			assert(_platform_strncmp(a, b, len + 5) == -(int)saved_b);
			assert(_platform_strncmp(a, b, pos) == 0);

			a[pos] = (char)saved_a;
			b[pos] = '\0';
			assert(_platform_strcmp(a, b) == (int)saved_a);
			assert(_platform_strncmp(a, b, len + 5) == (int)saved_a);
			assert(_platform_strncmp(a, b, pos) == 0);

			a[pos] = (char)saved_a;
			b[pos] = (char)saved_b;
		}
	}

	/* Equal high-bit prefix (0x81..0xfe) followed by a later mismatch (kills missing `& ~a`). */
	{
		unsigned char p1[32], p2[32];
		for (size_t i = 0; i < 24; i++) {
			p1[i] = (unsigned char)(0x81u + i);
			p2[i] = p1[i];
		}
		p1[24] = 0x90u; p2[24] = 0x91u;
		p1[25] = 0; p2[25] = 0;
		assert(_platform_strcmp((const char *)p1, (const char *)p2) == (int)0x90 - (int)0x91);
		assert(_platform_strncmp((const char *)p1, (const char *)p2, 30) == (int)0x90 - (int)0x91);
		assert(_platform_strncmp((const char *)p1, (const char *)p2, 24) == 0);
	}

	/* Unterminated buffers right against PROT_NONE with exact length n (strncmp must not read byte n). */
	for (size_t n = 0; n <= 40; n++) {
		char *a = (char *)(g1 + page_sz - n);
		char *b = (char *)(g2 + page_sz - n);
		for (size_t i = 0; i < n; i++) {
			a[i] = (char)0x85;
			b[i] = (char)0x85;
		}
		assert(_platform_strncmp(a, b, n) == 0);
		if (n > 0) {
			b[n - 1] = (char)0x86;
			assert(_platform_strncmp(a, b, n) == (int)0x85 - (int)0x86);
			assert(_platform_strncmp(a, b, n - 1) == 0);
		}
	}

	/* Cross-offset pairs where shorter string terminates at the last byte before PROT_NONE. */
	for (size_t off1 = 0; off1 < 16; off1++) {
		for (size_t off2 = 0; off2 < 16; off2++) {
			size_t len_a = 16 + off1;
			size_t len_b = 16 + off2;
			char *a = (char *)(g1 + page_sz - (len_a + 1));
			char *b = (char *)(g2 + page_sz - (len_b + 1));
			for (size_t i = 0; i < len_a; i++)
				a[i] = (char)(0xc0u + (i % 26u));
			for (size_t i = 0; i < len_b; i++)
				b[i] = (char)(0xc0u + (i % 26u));
			a[len_a] = '\0';
			b[len_b] = '\0';
			assert(_platform_strcmp(a, b) == ref_strcmp(a, b));
			assert(_platform_strncmp(a, b, 64) == ref_strncmp(a, b, 64));
		}
	}

	assert(munmap(g1, 2 * page_sz) == 0);
	assert(munmap(g2, 2 * page_sz) == 0);
}

static void test_memset_bzero_memmove(size_t page_sz)
{
	unsigned char *g = alloc_guarded(page_sz);
	unsigned char sentinel[320];
	unsigned char expected[320];
	const int fill_vals[] = { 0x5c, 0xff, -1, 0x15c, 0x00 };

	/* Guarded memset / bzero for every length 0..140 right against PROT_NONE. */
	for (size_t fv = 0; fv < sizeof(fill_vals) / sizeof(fill_vals[0]); fv++) {
		int c = fill_vals[fv];
		unsigned char want = (unsigned char)c;
		for (size_t len = 0; len <= 140; len++) {
			unsigned char *dst = g + page_sz - len;
			if (len > 0)
				dst[-1] = 0xa5;
			void *ret = _platform_memset(dst, c, len);
			assert(ret == dst);
			if (len > 0)
				assert(dst[-1] == 0xa5);
			for (size_t i = 0; i < len; i++)
				assert(dst[i] == want);

			_platform_bzero(dst, len);
			if (len > 0)
				assert(dst[-1] == 0xa5);
			for (size_t i = 0; i < len; i++)
				assert(dst[i] == 0);
		}
	}

	/* Overlapping memmove in both directions for lengths 0..160 including >16-byte shifts (64B loops). */
	const int shifts[] = { -48, -32, -16, -9, -8, -7, -4, -1, 0, 1, 4, 7, 8, 9, 16, 32, 48 };
	for (size_t len = 0; len <= 160; len++) {
		for (size_t si = 0; si < sizeof(shifts) / sizeof(shifts[0]); si++) {
			int shift = shifts[si];
			for (size_t i = 0; i < sizeof(sentinel); i++) {
				sentinel[i] = (unsigned char)(i * 17u + 3u);
				expected[i] = sentinel[i];
			}
			size_t src_off = 64;
			size_t dst_off = (size_t)((int)src_off + shift);
			if (len > 0) {
				unsigned char tmp[160];
				memcpy(tmp, expected + src_off, len);
				memcpy(expected + dst_off, tmp, len);
			}
			void *ret = _platform_memmove(sentinel + dst_off, sentinel + src_off, len);
			assert(ret == sentinel + dst_off);
			assert(memcmp(sentinel, expected, sizeof(sentinel)) == 0);
		}
	}

	/* Guarded memmove ending exactly at PROT_NONE. */
	unsigned char *gsrc = alloc_guarded(page_sz);
	for (size_t len = 0; len <= 96; len++) {
		unsigned char *src = gsrc + page_sz - len;
		unsigned char *dst = g + page_sz - len;
		for (size_t i = 0; i < len; i++)
			src[i] = (unsigned char)(i + 1u);
		void *ret = _platform_memmove(dst, src, len);
		assert(ret == dst);
		for (size_t i = 0; i < len; i++)
			assert(dst[i] == (unsigned char)(i + 1u));
	}

	assert(munmap(gsrc, 2 * page_sz) == 0);
	assert(munmap(g, 2 * page_sz) == 0);
}

int main(void)
{
	long ps = sysconf(_SC_PAGESIZE);
	assert(ps > 0);
	size_t page_sz = (size_t)ps;
	test_memcmp(page_sz);
	test_strcmp_and_strncmp(page_sz);
	test_memset_bzero_memmove(page_sz);
	printf("arm64-string-host: PASS\n");
	return 0;
}
