// SPDX-FileCopyrightText: 2026, Alejandro Colomar <alx@kernel.org>
// SPDX-License-Identifier: BSD-3-Clause


#ifndef SHADOW_INCLUDE_LIB_GETOPT_GETOPT_H_
#define SHADOW_INCLUDE_LIB_GETOPT_GETOPT_H_


#include "config.h"

#include <errno.h>
#include <getopt.h>
#include <stddef.h>

#include "string/strcmp/streq.h"


inline int shortopt(const struct option lopts[], const char lopt[]);


// shortopt - short option (corresponding to long option)
inline int
shortopt(const struct option lopts[], const char lopt[])
{
	for (size_t i = 0; lopts[i].name != NULL; i++) {
		if (streq(lopts[i].name, lopt))
			return lopts[i].val;
	}
	errno = ENOENT;
	return -1;
}


#endif  // include guard
