/* Minimal host-test stub for <platform/string.h> (for arm64-string-host.c). */
#ifndef _PLATFORM_STRING_H_
#define _PLATFORM_STRING_H_

#include <stddef.h>
#include <stdint.h>

void _platform_bzero(void *s, size_t n);
void *_platform_memset(void *b, int c, size_t len);
void _platform_memset_pattern4(void *b, const void *pattern4, size_t len);
void _platform_memset_pattern8(void *b, const void *pattern8, size_t len);
void _platform_memset_pattern16(void *b, const void *pattern16, size_t len);
void *_platform_memmove(void *dst, const void *src, size_t length);
int _platform_memcmp(const void *s1, const void *s2, size_t n);
int _platform_strcmp(const char *s1, const char *s2);
int _platform_strncmp(const char *s1, const char *s2, size_t n);

#endif
