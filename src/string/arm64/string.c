/*
 * Copyright (C) 2026 Darling Developers
 *
 * memmove, memset, memset_pattern4/8/16, bzero, memcmp, strcmp and strncmp for arm64.
 *
 * The generic versions are written for portability: memset stores four
 * bytes at a time through memmove, and like the rest of the tree they are
 * built unoptimized, so filling or copying a frame (megabytes) took
 * hundreds of milliseconds. These move 64 bytes a step with unaligned
 * 8-byte accesses, which arm64 allows on normal memory; the compiler turns
 * the steps into paired register loads and stores. This file is built
 * optimized and with -fno-builtin, so that its loops don't become calls to
 * the functions they implement.
 */

#include <platform/string.h>

#if defined(__arm64__)

typedef uint64_t __attribute__((aligned(1), may_alias)) unaligned64;
typedef uint32_t __attribute__((aligned(1), may_alias)) unaligned32;
typedef uint16_t __attribute__((aligned(1), may_alias)) unaligned16;

#define LOAD(p) (*(const unaligned64 *)(p))
#define STORE(p, v) (*(unaligned64 *)(p) = (v))
#define LOAD32(p) (*(const unaligned32 *)(p))
#define STORE32(p, v) (*(unaligned32 *)(p) = (v))
#define LOAD16(p) (*(const unaligned16 *)(p))
#define STORE16(p, v) (*(unaligned16 *)(p) = (v))

static inline int word_diff64(uint64_t a, uint64_t b)
{
	unsigned shift = (unsigned)__builtin_ctzll(a ^ b) & ~7u;
	return (int)((a >> shift) & 0xffu) - (int)((b >> shift) & 0xffu);
}

static inline int word_diff32(uint32_t a, uint32_t b)
{
	unsigned shift = (unsigned)__builtin_ctz(a ^ b) & ~7u;
	return (int)((a >> shift) & 0xffu) - (int)((b >> shift) & 0xffu);
}

static inline void copy_forward(unsigned char *d, const unsigned char *s, size_t n)
{
	while (n >= 64) {
		uint64_t a = LOAD(s), b = LOAD(s + 8), c = LOAD(s + 16), e = LOAD(s + 24);
		uint64_t f = LOAD(s + 32), g = LOAD(s + 40), h = LOAD(s + 48), i = LOAD(s + 56);
		STORE(d, a); STORE(d + 8, b); STORE(d + 16, c); STORE(d + 24, e);
		STORE(d + 32, f); STORE(d + 40, g); STORE(d + 48, h); STORE(d + 56, i);
		s += 64;
		d += 64;
		n -= 64;
	}
	while (n >= 8) {
		STORE(d, LOAD(s));
		s += 8;
		d += 8;
		n -= 8;
	}
	while (n-- > 0)
		*d++ = *s++;
}

static inline void copy_backward(unsigned char *d, const unsigned char *s, size_t n)
{
	d += n;
	s += n;
	while (n >= 64) {
		s -= 64;
		d -= 64;
		n -= 64;
		uint64_t a = LOAD(s), b = LOAD(s + 8), c = LOAD(s + 16), e = LOAD(s + 24);
		uint64_t f = LOAD(s + 32), g = LOAD(s + 40), h = LOAD(s + 48), i = LOAD(s + 56);
		STORE(d, a); STORE(d + 8, b); STORE(d + 16, c); STORE(d + 24, e);
		STORE(d + 32, f); STORE(d + 40, g); STORE(d + 48, h); STORE(d + 56, i);
	}
	while (n >= 8) {
		s -= 8;
		d -= 8;
		n -= 8;
		STORE(d, LOAD(s));
	}
	while (n-- > 0)
		*--d = *--s;
}

void *
_platform_memmove(void *dst, const void *src, size_t length)
{
	unsigned char *d = dst;
	const unsigned char *s = src;
	if (length == 0 || d == s)
		return dst;
	/* Short copies load all source bytes into registers before any store,
	   so overlap in either direction is handled without branching on order. */
	if (length <= 16) {
		if (length >= 8) {
			uint64_t a = LOAD(s), b = LOAD(s + length - 8);
			STORE(d, a);
			STORE(d + length - 8, b);
		} else if (length >= 4) {
			uint32_t a = LOAD32(s), b = LOAD32(s + length - 4);
			STORE32(d, a);
			STORE32(d + length - 4, b);
		} else if (length >= 2) {
			uint16_t a = LOAD16(s);
			unsigned char b = s[length - 1];
			STORE16(d, a);
			d[length - 1] = b;
		} else {
			d[0] = s[0];
		}
		return dst;
	}
	/* Forward unless the destination starts inside the source: each 64-byte
	   step reads all of its source before writing, so a destination below
	   the source copies forward safely. */
	if ((uintptr_t)d - (uintptr_t)s >= length)
		copy_forward(d, s, length);
	else
		copy_backward(d, s, length);
	return dst;
}

/* Fills [b, b + len) with a single repeated byte expanded across all 8 lanes of v. */
static inline void fill_byte(unsigned char *b, uint64_t v, size_t len)
{
	if (len <= 16) {
		if (len >= 8) {
			STORE(b, v);
			STORE(b + len - 8, v);
		} else if (len >= 4) {
			STORE32(b, (uint32_t)v);
			STORE32(b + len - 4, (uint32_t)v);
		} else if (len >= 2) {
			STORE16(b, (uint16_t)v);
			b[len - 1] = (unsigned char)v;
		} else if (len == 1) {
			b[0] = (unsigned char)v;
		}
		return;
	}
	while (len >= 64) {
		STORE(b, v); STORE(b + 8, v); STORE(b + 16, v); STORE(b + 24, v);
		STORE(b + 32, v); STORE(b + 40, v); STORE(b + 48, v); STORE(b + 56, v);
		b += 64;
		len -= 64;
	}
	while (len >= 16) {
		STORE(b, v);
		STORE(b + 8, v);
		b += 16;
		len -= 16;
	}
	if (len > 0) {
		STORE(b + len - 16, v);
		STORE(b + len - 8, v);
	}
}

/* Fills with the 16 bytes p0, p1 over and over, from b on. */
static inline void fill16(unsigned char *b, uint64_t p0, uint64_t p1, size_t len)
{
	while (len >= 64) {
		STORE(b, p0); STORE(b + 8, p1); STORE(b + 16, p0); STORE(b + 24, p1);
		STORE(b + 32, p0); STORE(b + 40, p1); STORE(b + 48, p0); STORE(b + 56, p1);
		b += 64;
		len -= 64;
	}
	while (len >= 16) {
		STORE(b, p0);
		STORE(b + 8, p1);
		b += 16;
		len -= 16;
	}
	/* The rest is the start of the pattern (little-endian, as stored). */
	for (size_t i = 0; i < len; i++)
		b[i] = (unsigned char)(i < 8 ? p0 >> (8 * i) : p1 >> (8 * (i - 8)));
}

void *
_platform_memset(void *b, int c, size_t len)
{
	uint64_t v = (unsigned char)c * 0x0101010101010101ull;
	fill_byte(b, v, len);
	return b;
}

void
_platform_bzero(void *s, size_t n)
{
	fill_byte(s, 0, n);
}

void
_platform_memset_pattern4(void *b, const void *pattern4, size_t len)
{
	uint64_t v = *(const unaligned32 *)pattern4;
	v |= v << 32;
	fill16(b, v, v, len);
}

void
_platform_memset_pattern8(void *b, const void *pattern8, size_t len)
{
	uint64_t v = LOAD(pattern8);
	fill16(b, v, v, len);
}

void
_platform_memset_pattern16(void *b, const void *pattern16, size_t len)
{
	const unsigned char *p = pattern16;
	fill16(b, LOAD(p), LOAD(p + 8), len);
}

int
_platform_memcmp(const void *s1, const void *s2, size_t n)
{
	const unsigned char *p = s1, *q = s2;
	while (n >= 32) {
		uint64_t d = (LOAD(p) ^ LOAD(q)) | (LOAD(p + 8) ^ LOAD(q + 8))
			| (LOAD(p + 16) ^ LOAD(q + 16)) | (LOAD(p + 24) ^ LOAD(q + 24));
		if (d != 0)
			break;
		p += 32;
		q += 32;
		n -= 32;
	}
	while (n >= 8) {
		uint64_t a = LOAD(p), b = LOAD(q);
		if (a != b)
			return word_diff64(a, b);
		p += 8;
		q += 8;
		n -= 8;
	}
	if (n >= 4) {
		uint32_t a = LOAD32(p), b = LOAD32(q);
		if (a != b)
			return word_diff32(a, b);
		p += 4;
		q += 4;
		n -= 4;
	}
	while (n-- > 0) {
		if (*p != *q)
			return (int)*p - (int)*q;
		p++;
		q++;
	}
	return 0;
}

#define PLATFORM_LO_BYTES 0x0101010101010101ull
#define PLATFORM_HI_BYTES 0x8080808080808080ull

int
_platform_strcmp(const char *s1, const char *s2)
{
	const unsigned char *p = (const unsigned char *)s1;
	const unsigned char *q = (const unsigned char *)s2;
	for (;;) {
		/* Only load 8 bytes when neither pointer crosses a 4 KiB page boundary. */
		while (((uintptr_t)p & 4095u) <= 4088u && ((uintptr_t)q & 4095u) <= 4088u) {
			uint64_t a = LOAD(p), b = LOAD(q);
			uint64_t diff = a ^ b;
			uint64_t zero = (a - PLATFORM_LO_BYTES) & ~a & PLATFORM_HI_BYTES;
			if ((diff | zero) != 0) {
				unsigned shift = (unsigned)__builtin_ctzll(diff | zero) & ~7u;
				return (int)((a >> shift) & 0xffu) - (int)((b >> shift) & 0xffu);
			}
			p += 8;
			q += 8;
		}
		unsigned char ca = *p, cb = *q;
		if (ca != cb || ca == 0)
			return (int)ca - (int)cb;
		p++;
		q++;
	}
}

int
_platform_strncmp(const char *s1, const char *s2, size_t n)
{
	const unsigned char *p = (const unsigned char *)s1;
	const unsigned char *q = (const unsigned char *)s2;
	while (n > 0) {
		while (n >= 8 && ((uintptr_t)p & 4095u) <= 4088u && ((uintptr_t)q & 4095u) <= 4088u) {
			uint64_t a = LOAD(p), b = LOAD(q);
			uint64_t diff = a ^ b;
			uint64_t zero = (a - PLATFORM_LO_BYTES) & ~a & PLATFORM_HI_BYTES;
			if ((diff | zero) != 0) {
				unsigned shift = (unsigned)__builtin_ctzll(diff | zero) & ~7u;
				return (int)((a >> shift) & 0xffu) - (int)((b >> shift) & 0xffu);
			}
			p += 8;
			q += 8;
			n -= 8;
		}
		if (n == 0)
			return 0;
		unsigned char ca = *p, cb = *q;
		if (ca != cb || ca == 0)
			return (int)ca - (int)cb;
		p++;
		q++;
		n--;
	}
	return 0;
}

#endif
