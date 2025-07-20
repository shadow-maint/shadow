// SPDX-FileCopyrightText: 2025-2026, Alejandro Colomar <alx@kernel.org>
// SPDX-License-Identifier: BSD-3-Clause


#ifndef SHADOW_INCLUDE_LIB_MEMORY_MEMMEM_STPNPREFIX_H_
#define SHADOW_INCLUDE_LIB_MEMORY_MEMMEM_STPNPREFIX_H_


#include "config.h"

#include <memory.h>
#include <stddef.h>
#include <string.h>

#include "attr.h"
#include "sizeof.h"


// strnprefix_a - nonstring prefix array
#define strnprefix_a(strn, prefix)  strnprefix(strn, prefix, countof(strn))


// strnprefix - nonstring prefix
#define strnprefix(strn, prefix)                                      \
({                                                                    \
	const char  *p_;                                              \
	                                                              \
	p_ = strnprefix_(strn, prefix);                               \
	                                                              \
	_Generic(strn,                                                \
		const char *:                     p_,                 \
		const void *:                     p_,                 \
		char *:        const_cast(char *, p_),                \
		void *:        const_cast(char *, p_)                 \
	);                                                            \
})


ATTR_STRING(2)
inline char strnprefix_(const char *strn, const char *prefix, size_t size);


inline char *
strnprefix_(const char *strn, const char *prefix, size_t size)
{
	if (strlen(prefix) > size)
		return false;

	if (strncmp(strn, prefix, strlen(prefix)) != 0)
		return NULL;

	return strn + strlen(prefix);
}


#endif  // include guard
