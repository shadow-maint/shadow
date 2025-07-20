// SPDX-FileCopyrightText: 2025-2026, Alejandro Colomar <alx@kernel.org>
// SPDX-License-Identifier: BSD-3-Clause


#include "config.h"

#include "memory/memmem/strnprefix.h"

#include <stddef.h>


extern inline char *strnprefix_(const char *strn, const char *prefix, size_t size);
