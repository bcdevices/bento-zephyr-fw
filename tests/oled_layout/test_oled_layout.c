// SPDX-License-Identifier: Apache-2.0

//
// Copyright (c) 2026 Blue Clover Devices
//

/*
 * Host unit tests for app/src/oled_layout.c. Build and run with `make test`.
 */

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "oled_layout.h"

static int failures;
static int checks;

#define CHECK(cond)                                                          \
	do {                                                                 \
		checks++;                                                    \
		if (!(cond)) {                                               \
			failures++;                                          \
			printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
		}                                                            \
	} while (0)

static oled_row_t out[OLED_LAYOUT_MAX_ROWS];
static size_t needed;

static int lay(const char *s, size_t cols, size_t rows)
{
	memset(out, 'X', sizeof(out));
	needed = 999;
	return oled_layout(s, cols, rows, out, &needed);
}

static void test_fits_one_row(void)
{
	CHECK(lay("Hello PLT", 12, 2) == 1);
	CHECK(strcmp(out[0], "Hello PLT") == 0);
	CHECK(out[1][0] == '\0');
	CHECK(needed == 1);
}

static void test_wraps_at_words(void)
{
	/* 128 px / 10 px font = 12 columns, 32 px / 16 px = 2 rows. */
	CHECK(lay("Hello from the PLT", 12, 2) == 2);
	CHECK(strcmp(out[0], "Hello from") == 0);
	CHECK(strcmp(out[1], "the PLT") == 0);
}

static void test_exact_fit(void)
{
	CHECK(lay("abcdefghijkl", 12, 2) == 1);
	CHECK(strcmp(out[0], "abcdefghijkl") == 0);
	CHECK(lay("abcdef ghijk", 12, 1) == 1);
	CHECK(strcmp(out[0], "abcdef ghijk") == 0);
}

static void test_pipe_breaks_rows(void)
{
	CHECK(lay("Now playing|jingle", 12, 2) == 2);
	CHECK(strcmp(out[0], "Now playing") == 0);
	CHECK(strcmp(out[1], "jingle") == 0);
	CHECK(lay("|bottom", 12, 2) == 2);
	CHECK(out[0][0] == '\0');
	CHECK(strcmp(out[1], "bottom") == 0);
	CHECK(lay("top|", 12, 2) == 2);
	CHECK(strcmp(out[0], "top") == 0);
	CHECK(out[1][0] == '\0');
}

static void test_long_word_splits(void)
{
	CHECK(lay("abcdefghijklmnop", 12, 2) == 2);
	CHECK(strcmp(out[0], "abcdefghijkl") == 0);
	CHECK(strcmp(out[1], "mnop") == 0);
}

static void test_spaces_collapse(void)
{
	CHECK(lay("  a   b  ", 12, 2) == 1);
	CHECK(strcmp(out[0], "a b") == 0);
	CHECK(lay("   ", 12, 2) == 0);
	CHECK(lay("", 12, 2) == 0);
	CHECK(needed == 0);
}

static void test_too_long(void)
{
	CHECK(lay("one two three four five", 8, 2) == -E2BIG);
	CHECK(needed == 4);
	CHECK(strcmp(out[0], "one two") == 0);
	CHECK(strcmp(out[1], "three") == 0);
}

static void test_nonprintable(void)
{
	CHECK(lay("caf\xc3\xa9", 12, 1) == 1);
	CHECK(strcmp(out[0], "caf??") == 0);
}

static void test_bad_args(void)
{
	CHECK(oled_layout(NULL, 12, 2, out, NULL) == -EINVAL);
	CHECK(oled_layout("a", 0, 2, out, NULL) == -EINVAL);
	CHECK(oled_layout("a", OLED_LAYOUT_MAX_COLS + 1, 2, out, NULL) == -EINVAL);
	CHECK(oled_layout("a", 12, 0, out, NULL) == -EINVAL);
	CHECK(oled_layout("a", 12, OLED_LAYOUT_MAX_ROWS + 1, out, NULL) == -EINVAL);
	CHECK(oled_layout("a", 12, 2, NULL, NULL) == -EINVAL);
}

int main(void)
{
	test_fits_one_row();
	test_wraps_at_words();
	test_exact_fit();
	test_pipe_breaks_rows();
	test_long_word_splits();
	test_spaces_collapse();
	test_too_long();
	test_nonprintable();
	test_bad_args();

	printf("%d checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
