/*
 * Copyright (C) 2026 Lubos Dolezel
 *
 * memmove, memcmp, memset, memset_pattern4/8/16 and bzero for the ppc slice.
 *
 * The generic versions move four bytes per loop step (memcmp compares one)
 * and build memset from memmove calls. A ppc program runs translated, where every guest
 * load and store costs a host instruction sequence of its own and every
 * loop step a compare and a branch, so they were 20 to 50 times slower
 * than the same calls of an x86_64 program. These move 32 bytes per step:
 * the destination is aligned to a word first (four byte stores at most),
 * the source is read with word loads whatever its alignment (the
 * 32-bit PowerPC loads and stores words at any address), and a zero fill
 * clears whole 32-byte cache blocks with dcbz.
 *
 * Built with -fno-builtin and without loop pattern distribution, so that
 * the loops below don't become calls to the functions they implement.
 */

#include <platform/string.h>

#if defined(__ppc__)

typedef uint32_t __attribute__((aligned(1), may_alias)) unaligned32;
typedef uint32_t __attribute__((may_alias)) word32;

#define LOAD(p) (*(const unaligned32 *)(p))
#define STORE(p, v) (*(word32 *)(p) = (v))
#define STORE_UNALIGNED(p, v) (*(unaligned32 *)(p) = (v))

// The data cache block that dcbz clears: 32 bytes on the G3 and G4 the
// commpage reports (_COMM_PAGE_CACHE_LINESIZE)
#define CACHE_BLOCK 32

/* Doublewords move through the floating-point registers: lfd and stfd copy
   the 64 bits as they are, but need a word-aligned address. */
typedef double __attribute__((may_alias)) dword;
#define DLOAD(p) (*(const dword *)(p))
#define DSTORE(p, v) (*(dword *)(p) = (v))

/* From this many bytes on, a copy or fill with word-aligned addresses
   moves doublewords: below it the extra test costs more than it saves. */
#define DOUBLEWORD_MIN 64

static inline void copy_forward(unsigned char *d, const unsigned char *s, size_t n)
{
	if (n >= 8) {
		while ((uintptr_t)d & 3) {
			*d++ = *s++;
			n--;
		}
		/* Each step reads its 32 source bytes before it writes any: a
		   destination below an overlapping source stays correct. */
		if (n >= DOUBLEWORD_MIN && ((uintptr_t)s & 3) == 0) {
			do {
				double a = DLOAD(s), b = DLOAD(s + 8), c = DLOAD(s + 16), e = DLOAD(s + 24);
				DSTORE(d, a); DSTORE(d + 8, b); DSTORE(d + 16, c); DSTORE(d + 24, e);
				s += 32;
				d += 32;
				n -= 32;
			} while (n >= 32);
		}
		while (n >= 32) {
			uint32_t a = LOAD(s), b = LOAD(s + 4), c = LOAD(s + 8), e = LOAD(s + 12);
			uint32_t f = LOAD(s + 16), g = LOAD(s + 20), h = LOAD(s + 24), i = LOAD(s + 28);
			STORE(d, a); STORE(d + 4, b); STORE(d + 8, c); STORE(d + 12, e);
			STORE(d + 16, f); STORE(d + 20, g); STORE(d + 24, h); STORE(d + 28, i);
			s += 32;
			d += 32;
			n -= 32;
		}
		while (n >= 4) {
			STORE(d, LOAD(s));
			s += 4;
			d += 4;
			n -= 4;
		}
	}
	while (n > 0) {
		*d++ = *s++;
		n--;
	}
}

static inline void copy_backward(unsigned char *d, const unsigned char *s, size_t n)
{
	d += n;
	s += n;
	if (n >= 8) {
		while ((uintptr_t)d & 3) {
			*--d = *--s;
			n--;
		}
		if (n >= DOUBLEWORD_MIN && ((uintptr_t)s & 3) == 0) {
			do {
				s -= 32;
				d -= 32;
				n -= 32;
				double a = DLOAD(s), b = DLOAD(s + 8), c = DLOAD(s + 16), e = DLOAD(s + 24);
				DSTORE(d, a); DSTORE(d + 8, b); DSTORE(d + 16, c); DSTORE(d + 24, e);
			} while (n >= 32);
		}
		while (n >= 32) {
			s -= 32;
			d -= 32;
			n -= 32;
			uint32_t a = LOAD(s), b = LOAD(s + 4), c = LOAD(s + 8), e = LOAD(s + 12);
			uint32_t f = LOAD(s + 16), g = LOAD(s + 20), h = LOAD(s + 24), i = LOAD(s + 28);
			STORE(d, a); STORE(d + 4, b); STORE(d + 8, c); STORE(d + 12, e);
			STORE(d + 16, f); STORE(d + 20, g); STORE(d + 24, h); STORE(d + 28, i);
		}
		while (n >= 4) {
			s -= 4;
			d -= 4;
			n -= 4;
			STORE(d, LOAD(s));
		}
	}
	while (n > 0) {
		*--d = *--s;
		n--;
	}
}

void *
_platform_memmove(void *dst, const void *src, size_t length)
{
	unsigned char *d = dst;
	const unsigned char *s = src;
	if (length == 0 || d == s)
		return dst;
	/* Forward unless the destination starts inside the source. */
	if (d < s || d >= s + length)
		copy_forward(d, s, length);
	else
		copy_backward(d, s, length);
	return dst;
}

/* The first bytes that differ, of two words that do; big-endian, so the
   first byte in memory is the highest. */
static inline int word_difference(uint32_t a, uint32_t b)
{
	int shift = 24 - (__builtin_clz(a ^ b) & 24);
	return (int)((a >> shift) & 0xff) - (int)((b >> shift) & 0xff);
}

int
_platform_memcmp(const void *s1, const void *s2, size_t n)
{
	const unsigned char *p = s1, *q = s2;
	/* 32 bytes per step, one test for all of them; a step that finds a
	   difference leaves it to the loop below. */
	while (n >= 32) {
		uint32_t d = LOAD(p) ^ LOAD(q);
		d |= LOAD(p + 4) ^ LOAD(q + 4);
		d |= LOAD(p + 8) ^ LOAD(q + 8);
		d |= LOAD(p + 12) ^ LOAD(q + 12);
		d |= LOAD(p + 16) ^ LOAD(q + 16);
		d |= LOAD(p + 20) ^ LOAD(q + 20);
		d |= LOAD(p + 24) ^ LOAD(q + 24);
		d |= LOAD(p + 28) ^ LOAD(q + 28);
		if (d != 0)
			break;
		p += 32;
		q += 32;
		n -= 32;
	}
	while (n >= 4) {
		uint32_t a = LOAD(p), b = LOAD(q);
		if (a != b)
			return word_difference(a, b);
		p += 4;
		q += 4;
		n -= 4;
	}
	while (n > 0) {
		if (*p != *q)
			return *p - *q;
		p++;
		q++;
		n--;
	}
	return 0;
}

/* Fills [b, b + len) with the word v, whose bytes are the same: b need not
   be aligned. */
static inline void fill_bytes(unsigned char *b, uint32_t v, size_t len)
{
	if (len >= 8) {
		while ((uintptr_t)b & 3) {
			*b++ = (unsigned char)v;
			len--;
		}
		if (v == 0 && len >= 2 * CACHE_BLOCK) {
			while ((uintptr_t)b & (CACHE_BLOCK - 1)) {
				STORE(b, 0);
				b += 4;
				len -= 4;
			}
			while (len >= CACHE_BLOCK) {
				__asm__ volatile("dcbz 0,%0" : : "r"(b) : "memory");
				b += CACHE_BLOCK;
				len -= CACHE_BLOCK;
			}
		}
		if (len >= DOUBLEWORD_MIN) {
			union { uint32_t w[2]; double d; } u = { { v, v } };
			double dv = u.d;
			do {
				DSTORE(b, dv); DSTORE(b + 8, dv); DSTORE(b + 16, dv); DSTORE(b + 24, dv);
				b += 32;
				len -= 32;
			} while (len >= 32);
		}
		while (len >= 32) {
			STORE(b, v); STORE(b + 4, v); STORE(b + 8, v); STORE(b + 12, v);
			STORE(b + 16, v); STORE(b + 20, v); STORE(b + 24, v); STORE(b + 28, v);
			b += 32;
			len -= 32;
		}
		while (len >= 4) {
			STORE(b, v);
			b += 4;
			len -= 4;
		}
	}
	while (len > 0) {
		*b++ = (unsigned char)v;
		len--;
	}
}

void *
_platform_memset(void *b, int c, size_t len)
{
	fill_bytes(b, (unsigned char)c * 0x01010101u, len);
	return b;
}

void
_platform_bzero(void *s, size_t n)
{
	fill_bytes(s, 0, n);
}

/* Fills [b, b + len) with the 16 bytes p0..p3 (big-endian words, as they
   are stored) over and over, from b on, which need not be aligned. The
   pattern is read before anything is written. */
static inline void fill16(unsigned char *b, uint32_t p0, uint32_t p1, uint32_t p2, uint32_t p3, size_t len)
{
	while (len >= 32) {
		STORE_UNALIGNED(b, p0); STORE_UNALIGNED(b + 4, p1); STORE_UNALIGNED(b + 8, p2); STORE_UNALIGNED(b + 12, p3);
		STORE_UNALIGNED(b + 16, p0); STORE_UNALIGNED(b + 20, p1); STORE_UNALIGNED(b + 24, p2); STORE_UNALIGNED(b + 28, p3);
		b += 32;
		len -= 32;
	}
	if (len >= 16) {
		STORE_UNALIGNED(b, p0); STORE_UNALIGNED(b + 4, p1); STORE_UNALIGNED(b + 8, p2); STORE_UNALIGNED(b + 12, p3);
		b += 16;
		len -= 16;
	}
	/* The rest is the start of the pattern. */
	const uint32_t p[4] = { p0, p1, p2, p3 };
	for (size_t i = 0; i < len; i++)
		b[i] = (unsigned char)(p[i / 4] >> (24 - 8 * (i % 4)));
}

void
_platform_memset_pattern4(void *b, const void *pattern4, size_t len)
{
	uint32_t v = LOAD(pattern4);
	fill16(b, v, v, v, v, len);
}

void
_platform_memset_pattern8(void *b, const void *pattern8, size_t len)
{
	const unsigned char *p = pattern8;
	uint32_t v0 = LOAD(p), v1 = LOAD(p + 4);
	fill16(b, v0, v1, v0, v1, len);
}

void
_platform_memset_pattern16(void *b, const void *pattern16, size_t len)
{
	const unsigned char *p = pattern16;
	fill16(b, LOAD(p), LOAD(p + 4), LOAD(p + 8), LOAD(p + 12), len);
}

#if VARIANT_STATIC
int
memcmp(const void *s1, const void *s2, size_t n)
{
	return _platform_memcmp(s1, s2, n);
}

int
bcmp(const void *s1, const void *s2, size_t n)
{
	return _platform_memcmp(s1, s2, n);
}
#endif

#endif
