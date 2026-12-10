/*
 * Copyright (C) 2026 Lubos Dolezel
 * SPDX-License-Identifier: Apache-2.0
 */

#include <dlfcn.h>
#include <stddef.h>
#include <stdint.h>

int
main(void)
{
	typedef unsigned long (*compare_fn)(const void *, size_t);
	compare_fn compare = (compare_fn)dlsym(RTLD_DEFAULT, "_platform_memcmp_zero_aligned8");
	if (compare == NULL) {
		return 2;
	}
	if (compare(NULL, 0) != 0) {
		return 3;
	}

	_Alignas(8) uint64_t data[25] = {0};
	for (size_t length = 1; length < sizeof(data) / sizeof(data[0]); ++length) {
		const size_t bytes = length * sizeof(data[0]);
		data[length] = UINT64_MAX;
		if (compare(data, bytes) != 0) {
			return 4;
		}
		data[length] = 0;
		for (size_t i = 0; i < length; ++i) {
			data[i] = UINT64_C(1) << 63;
			if (compare(data, bytes) != 1) {
				return 5;
			}
			data[i] = 0;
		}
	}
	return 0;
}
