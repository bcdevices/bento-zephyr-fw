// SPDX-License-Identifier: Apache-2.0

//
// Copyright (c) 2026 Blue Clover Devices
//

/* oled_layout.c - Word-wrap text for a small character display. */

#include <errno.h>
#include <string.h>

#include "oled_layout.h"

struct layout {
	size_t cols;
	size_t rows;
	oled_row_t *out;
	size_t row;   /* index of the row being filled */
	size_t len;   /* characters in that row */
};

static char printable(char c)
{
	return (c >= 0x20 && c <= 0x7e) ? c : '?';
}

static void new_row(struct layout *l)
{
	l->row++;
	l->len = 0;
	if (l->row < l->rows) {
		l->out[l->row][0] = '\0';
	}
}

static void put(struct layout *l, char c)
{
	if (l->row < l->rows) {
		l->out[l->row][l->len] = c;
		l->out[l->row][l->len + 1] = '\0';
	}
	l->len++;
}

/* Place one word of @p n characters, wrapping or splitting as needed. */
static void put_word(struct layout *l, const char *w, size_t n)
{
	/* Room for a separating space and the whole word on this row? */
	if (l->len > 0) {
		if (l->len + 1 + n <= l->cols) {
			put(l, ' ');
		} else {
			new_row(l);
		}
	}

	for (size_t i = 0; i < n; i++) {
		if (l->len == l->cols) {
			new_row(l);
		}
		put(l, printable(w[i]));
	}
}

int oled_layout(const char *text, size_t cols, size_t rows, oled_row_t *out,
		size_t *needed)
{
	struct layout l = { .cols = cols, .rows = rows, .out = out };
	const char *p;
	size_t used;

	if (text == NULL || out == NULL || cols == 0 ||
	    cols > OLED_LAYOUT_MAX_COLS || rows == 0 ||
	    rows > OLED_LAYOUT_MAX_ROWS) {
		return -EINVAL;
	}

	for (size_t r = 0; r < rows; r++) {
		out[r][0] = '\0';
	}

	p = text;
	while (*p != '\0') {
		if (*p == ' ') {
			p++;
		} else if (*p == '|') {
			new_row(&l);
			p++;
		} else {
			size_t n = strcspn(p, " |");

			put_word(&l, p, n);
			p += n;
		}
	}

	/* A trailing row with nothing on it is not used, unless '|' made it. */
	used = l.row + 1;
	if (l.len == 0 && (p == text || p[-1] != '|')) {
		used = l.row;
	}

	if (needed != NULL) {
		*needed = used;
	}

	return (used > rows) ? -E2BIG : (int)used;
}
