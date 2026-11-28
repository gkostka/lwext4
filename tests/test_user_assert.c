/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * CONFIG_USE_USER_ASSERT: a failed ext4_assert() calls the user provided
 * ext4_user_assert() with the file, line and text of the expression, and a
 * passing one does not. Only exercises the header, so it needs no image.
 */

#undef CONFIG_DEBUG_ASSERT
#define CONFIG_DEBUG_ASSERT 1
#undef CONFIG_USE_USER_ASSERT
#define CONFIG_USE_USER_ASSERT 1

#include "test_util.h"

#include <ext4_debug.h>

#include <setjmp.h>
#include <string.h>

static jmp_buf back;
static int calls;
static const char *got_file;
static int got_line;
static const char *got_expr;

void ext4_user_assert(const char *file, int line, const char *expr)
{
	calls++;
	got_file = file;
	got_line = line;
	got_expr = expr;
	longjmp(back, 1);
}

int main(void)
{
	volatile int line = 0;
	int one = 1;

	ext4_assert(one == 1);
	TEST_ASSERT_EQ(0, calls);

	if (!setjmp(back)) {
		line = __LINE__ + 1;
		ext4_assert(one == 2);
		/* ext4_user_assert() did not run */
		TEST_ASSERT(0);
	}

	TEST_ASSERT_EQ(1, calls);
	TEST_ASSERT(strstr(got_file, "test_user_assert.c") != NULL);
	TEST_ASSERT_EQ(line, got_line);
	TEST_ASSERT(strcmp(got_expr, "one == 2") == 0);
	return 0;
}
