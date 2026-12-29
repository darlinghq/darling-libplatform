/*
 * Copyright (C) 2026 Darling Developers
 *
 * The plain names for the static library (dyld links it), as the generic
 * versions give them in theirs. src/string/arm64/string.c (and
 * src/string/ppc/string.c) are built without VARIANT_STATIC, so these
 * live here.
 */

#include <platform/string.h>

#if (defined(__arm64__) || defined(__ppc__)) && VARIANT_STATIC

void *
memmove(void *dst, const void *src, size_t length)
{
	return _platform_memmove(dst, src, length);
}

void *
memcpy(void *dst, const void *src, size_t length)
{
	return _platform_memmove(dst, src, length);
}

void *
memset(void *b, int c, size_t len)
{
	return _platform_memset(b, c, len);
}

void
bzero(void *s, size_t n)
{
	_platform_bzero(s, n);
}

void
__bzero(void *s, size_t n)
{
	_platform_bzero(s, n);
}

void
memset_pattern4(void *b, const void *pattern4, size_t len)
{
	_platform_memset_pattern4(b, pattern4, len);
}

void
memset_pattern8(void *b, const void *pattern8, size_t len)
{
	_platform_memset_pattern8(b, pattern8, len);
}

void
memset_pattern16(void *b, const void *pattern16, size_t len)
{
	_platform_memset_pattern16(b, pattern16, len);
}

#if defined(__arm64__)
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

int
strcmp(const char *s1, const char *s2)
{
	return _platform_strcmp(s1, s2);
}

int
strncmp(const char *s1, const char *s2, size_t n)
{
	return _platform_strncmp(s1, s2, n);
}
#endif

#endif
