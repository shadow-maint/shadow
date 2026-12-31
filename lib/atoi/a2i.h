// SPDX-FileCopyrightText: 2023-2026, Alejandro Colomar <alx@kernel.org>
// SPDX-License-Identifier: BSD-3-Clause


#ifndef SHADOW_INCLUDE_LIB_ATOI_A2I_H_
#define SHADOW_INCLUDE_LIB_ATOI_A2I_H_


#include "config.h"

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>

#include "atoi/strtoi/strtoi.h"
#include "atoi/strtoi/strtou_noneg.h"
#include "cast.h"
#include "macro.h"
#include "string/strcmp/streq.h"
#include "typetraits.h"


// a2i - alpha to integer
#define a2i(T, n, s, endp, base, min, max)                            \
({                                                                    \
	T            *n_ = n;                                         \
	QChar_of(s)  **endp_ = endp;                                  \
	T            min_ = DEFARG(minof(T), min);                    \
	T            max_ = DEFARG(maxof(T), max);                    \
	                                                              \
	int  status;                                                  \
	                                                              \
	*n_ = _Generic((T){0},                                        \
		short:              strtoi_,                          \
		int:                strtoi_,                          \
		long:               strtoi_,                          \
		long long:          strtoi_,                          \
		unsigned short:     strtou_noneg,                     \
		unsigned int:       strtou_noneg,                     \
		unsigned long:      strtou_noneg,                     \
		unsigned long long: strtou_noneg                      \
	)(s, const_cast(char **, endp_), base, min_, max_, &status);  \
	                                                              \
	if (status != 0)                                              \
		errno = status;                                       \
	-!!status;                                                    \
})


inline bool strisinteger(const char *s);


// strisinteger - string is integer
inline bool
strisinteger(const char *s)
{
	const char  *end;

	if (streq(s, ""))
		return false;

	a2i(int, &(int){0}, s, &end, 10, default, default);
	if (streq(end, ""))
		return true;

	a2i(int, &(int){0}, s, &end, 0, default, default);
	if (streq(end, ""))
		return true;

	return false;
}


#endif  // include guard
