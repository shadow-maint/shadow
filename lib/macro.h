// SPDX-FileCopyrightText: 2025-2026, Alejandro Colomar <alx@kernel.org>
// SPDX-FileCopyrightText: 2026, Gabriel Ravier <gabravier@gmail.com>
// SPDX-License-Identifier: 0BSD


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


// IS_PAREN - argument is parenthesized?
#define IS_PAREN(x)           ARG_2(IS_PAREN_PROBE_ x, 0)
#define IS_PAREN_PROBE_(...)  ,1


// DEFARG - default argument
#define DEFARG(def, arg)      DEFARG_(def, arg)
#define DEFARG_(def, arg)     CAT(ARG_, DEFARG_SELECT_(arg))(def, arg)
#define DEFARG_SELECT_(x)     CAT(DEFARG_SELECT__, IS_PAREN(x))(x)
#define DEFARG_SELECT__1(x)   2
#define DEFARG_SELECT__0(x)   ARG_2(DEFARG_PROBE_ ## x, 2)
#define DEFARG_PROBE_default  ,1
#define DEFARG_PROBE_         ,1


#endif  // include guard
