// SPDX-FileCopyrightText: 2024-2025, Jens Gustedt
// SPDX-FileCopyrightText: 2026, Alejandro Colomar <alx@kernel.org>
// SPDX-License-Identifier: CC-BY-4.0


#ifndef SHADOW_INCLUDE_LIB_MACRO_DEFER_H_
#define SHADOW_INCLUDE_LIB_MACRO_DEFER_H_


#include "config.h"

#include "attr.h"

#if __has_include(<stddefer.h>)
# include <stddefer.h>
#endif


#if !defined(defer)
# if !__has_c_attribute(gnu::cleanup)
#  error "[[gnu::cleanup()]] is needed for implementing 'defer'"
# endif
# define defer       DEFER_(__COUNTER__)
# define DEFER_(n)   DEFER__(n)
# define DEFER__(n)  DEFER___(defer__func__ ## n, defer__aux_var__ ## n)
# define DEFER___(f, aux)                                              \
	auto void f(int *);                                           \
	MAYBE_UNUSED [[gnu::cleanup(f)]] int aux;                     \
	auto void f(int *)
#endif


#endif  // include guard
