/* SPDX-License-Identifier: Apache-2.0 */

//
// Copyright (c) 2026 Blue Clover Devices
//

/*
 * app_oled.h - Text on the mikroBUS OLED W 2 Click (128x32, SSD1306-class
 * controller over SPI), drawn with Zephyr's character framebuffer (CFB).
 */

#ifndef APP_OLED_H_
#define APP_OLED_H_

#include <stddef.h>
#include <stdint.h>

#include "oled_layout.h"

struct app_oled_font {
	uint8_t width;   /* pixels */
	uint8_t height;  /* pixels */
	uint8_t cols;    /* characters per row on this display */
	uint8_t rows;    /* rows on this display */
};

/*
 * @brief Bring up the display, clear it and pick the default font (the
 * smallest, so the most text fits).
 * @return 0 on success, -ENODEV if the display is missing or not ready.
 */
int app_oled_setup(void);

/*
 * @brief Clear the display and show @p text, word-wrapped (see
 * oled_layout.h; '|' starts a new row). If the text does not fit, the
 * display is left unchanged.
 *
 * @param text    Text to show.
 * @param rows    Optional; receives the rows as laid out
 *                (OLED_LAYOUT_MAX_ROWS entries).
 * @param needed  Optional; rows the text needs with the current font.
 * @return Rows used (>= 0), -E2BIG if it does not fit, or another
 *         negative errno.
 */
int app_oled_show(const char *text, oled_row_t *rows, size_t *needed);

/* @brief Clear the display and forget the last text. */
int app_oled_clear(void);

/* @brief Number of fonts available, or a negative errno. */
int app_oled_font_count(void);

/* @brief Size of font @p idx. */
int app_oled_font_info(int idx, struct app_oled_font *info);

/* @brief Index of the current font. */
int app_oled_font_current(void);

/*
 * @brief Switch to font @p idx and redraw the last text with it. If the
 * last text no longer fits, the display is cleared and -E2BIG returned
 * (the font change still takes effect).
 */
int app_oled_font_set(int idx);

#endif /* APP_OLED_H_ */
