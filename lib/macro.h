// SPDX-FileCopyrightText: 2025-2026, Alejandro Colomar <alx@kernel.org>
// SPDX-License-Identifier: BSD-3-Clause


#ifndef SHADOW_INCLUDE_LIB_MACRO_H_
#define SHADOW_INCLUDE_LIB_MACRO_H_


#include "config.h"


// CAT - catenate
#define CAT(a, b)   CAT_(a, b)
#define CAT_(a, b)  a ## b


// ARG_1 - first argument
#define ARG_1(...)         ARG_1_(__VA_ARGS__)
#define ARG_1_(a, ...)     a
// ARG_2 - second argument
#define ARG_2(...)         ARG_2_(__VA_ARGS__)
#define ARG_2_(a, b, ...)  b


// DEFARG - default argument
#define DEFARG(def, arg)    DEFARG_(def, arg)
#define DEFARG_(def, ...)   ARG_1(__VA_ARGS__ __VA_OPT__(,) def)


#endif  // include guard
