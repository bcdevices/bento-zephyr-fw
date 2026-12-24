/* SPDX-License-Identifier: Apache-2.0 */

//
// Copyright (c) 2026 Blue Clover Devices
//

/*
 * oled_layout.h - Fit a line of text onto a small character display.
 *
 * Pure C with no Zephyr dependencies, so it can be unit-tested on the host
 * (see tests/oled_layout).
 *
 * Rules:
 *   - Words wrap at spaces onto the next row.
 *   - '|' forces a new row, so "Now playing|jingle" is two rows.
 *   - A word longer than a row is split across rows.
 *   - Runs of spaces collapse to one, and leading spaces on a row are
 *     dropped.
 *   - Characters outside printable ASCII (0x20..0x7e) become '?', since the
 *     display fonts only cover that range.
 */

#ifndef OLED_LAYOUT_H_
#define OLED_LAYOUT_H_

#include <stddef.h>

#define OLED_LAYOUT_MAX_COLS 32
#define OLED_LAYOUT_MAX_ROWS 8

typedef char oled_row_t[OLED_LAYOUT_MAX_COLS + 1];

/*
 * @brief Lay @p text out in rows of at most @p cols characters.
 *
 * @param text    NUL-terminated text.
 * @param cols    Characters per row, 1..OLED_LAYOUT_MAX_COLS.
 * @param rows    Rows available, 1..OLED_LAYOUT_MAX_ROWS.
 * @param out     Output rows, each NUL-terminated. Holds at least @p rows.
 * @param needed  Optional; set to the number of rows the text needs, even
 *                when that is more than @p rows.
 * @return Number of rows used (0 for empty text), -E2BIG if the text needs
 *         more than @p rows rows (out then holds the first @p rows), or
 *         -EINVAL for bad arguments.
 */
int oled_layout(const char *text, size_t cols, size_t rows, oled_row_t *out,
		size_t *needed);

#endif /* OLED_LAYOUT_H_ */
