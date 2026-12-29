// SPDX-FileCopyrightText: 2026, Alejandro Colomar <alx@kernel.org>
// SPDX-License-Identifier: BSD-3-Clause


#include "config.h"

#include <stdarg.h>  // Required by <cmocka.h>
#include <stddef.h>  // Required by <cmocka.h>
#include <setjmp.h>  // Required by <cmocka.h>
#include <stdint.h>  // Required by <cmocka.h>
#include <cmocka.h>

#include "macro/defer.h"


static void test_scope(void **);


int
main(void)
{
	const struct CMUnitTest  tests[] = {
		cmocka_unit_test(test_scope),
	};

	return cmocka_run_group_tests(tests, NULL, NULL);
}


static void
test_scope(void **)
{
	int  i;

	i = 0;

	{
		defer {i = 42;}
		i = 7;
	}
	assert_int_equal(i, 42);

	{
		defer {i = 6;}
		defer {i = 7;}
		i = 8;
	}
	assert_int_equal(i, 6);

	{
		{
			defer {i = 6;}
		}
		defer {i = 7;}
		i = 8;
	}
	assert_int_equal(i, 7);

	{
		{
			defer {i = 42;}
		}
		i = 24;
	}
	assert_int_equal(i, 24);
}
