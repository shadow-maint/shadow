// SPDX-FileCopyrightText: 1990-1994, Julianne Frances Haugh
// SPDX-FileCopyrightText: 1996-1998, Marek Michałkiewicz
// SPDX-FileCopyrightText: 2003-2006, Tomasz Kłoczko
// SPDX-FileCopyrightText: 2008, Nicolas François
// SPDX-FileCopyrightText: 2023-2026, Alejandro Colomar <alx@kernel.org>
// SPDX-License-Identifier: BSD-3-Clause


#ifndef SHADOW_INCLUDE_LIB_STRING_STRDUP_STRDUP_H_
#define SHADOW_INCLUDE_LIB_STRING_STRDUP_STRDUP_H_


#include "config.h"

#include <string.h>

#include "exit_if_null.h"


// xstrdup - exit-on-error string duplicate
#define xstrdup(s)  exit_if_null(strdup(s))


inline char *strdup_and_clear(const char *s);


// strdup_and_clear - string duplicate and clear
inline char *
strdup_and_clear(const char *s)
{
	char  *dup;

	dup = strdup(s);
	if (dup == NULL)
		return NULL;

	strcpy(dup, "");
	return dup;
}


#endif  // include guard
