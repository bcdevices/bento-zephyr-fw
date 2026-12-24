// SPDX-License-Identifier: Apache-2.0

//
// Copyright (c) 2026 Blue Clover Devices
//

/*
 * app_oled.c - Text on the mikroBUS OLED W 2 Click.
 *
 * The display is the devicetree's zephyr,display (an SSD1306-class
 * controller on SPI1, see app.overlay). Text is drawn with Zephyr's
 * character framebuffer and its built-in fonts; layout (word wrap and
 * '|' row breaks) is done by oled_layout.c so it can be tested on the host.
 */

#include <errno.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/display.h>
#include <zephyr/display/cfb.h>

#include "app_oled.h"

#define OLED_NODE   DT_CHOSEN(zephyr_display)
#define OLED_WIDTH  DT_PROP(OLED_NODE, width)
#define OLED_HEIGHT DT_PROP(OLED_NODE, height)

static const struct device *const oled = DEVICE_DT_GET(OLED_NODE);

static bool ready;
static int font_idx;
/* Last text shown, so a font change can redraw it. */
static char last_text[CONFIG_SHELL_CMD_BUFF_SIZE];

int app_oled_font_info(int idx, struct app_oled_font *info)
{
	uint8_t w, h;

	if (!ready) {
		return -ENODEV;
	}
	if (idx < 0 || idx >= cfb_get_numof_fonts(oled) ||
	    cfb_get_font_size(oled, idx, &w, &h) != 0 || w == 0 || h == 0) {
		return -EINVAL;
	}

	info->width = w;
	info->height = h;
	info->cols = MIN(OLED_WIDTH / w, OLED_LAYOUT_MAX_COLS);
	info->rows = MIN(OLED_HEIGHT / h, OLED_LAYOUT_MAX_ROWS);
	return 0;
}

int app_oled_font_count(void)
{
	return ready ? cfb_get_numof_fonts(oled) : -ENODEV;
}

int app_oled_font_current(void)
{
	return ready ? font_idx : -ENODEV;
}

/* Draw already laid-out rows. */
static int draw(const oled_row_t *rows, size_t count, uint8_t font_h)
{
	int rc;

	rc = cfb_framebuffer_clear(oled, false);
	for (size_t r = 0; rc == 0 && r < count; r++) {
		if (rows[r][0] != '\0') {
			rc = cfb_print(oled, rows[r], 0, (uint16_t)(r * font_h));
		}
	}
	if (rc == 0) {
		rc = cfb_framebuffer_finalize(oled);
	}
	return rc;
}

int app_oled_show(const char *text, oled_row_t *rows, size_t *needed)
{
	static oled_row_t layout[OLED_LAYOUT_MAX_ROWS];
	struct app_oled_font f;
	int count;
	int rc;

	rc = app_oled_font_info(font_idx, &f);
	if (rc) {
		return rc;
	}
	if (f.cols == 0 || f.rows == 0) {
		return -EINVAL;
	}

	count = oled_layout(text, f.cols, f.rows, layout, needed);
	if (rows != NULL) {
		memcpy(rows, layout, sizeof(layout));
	}
	if (count < 0) {
		return count;
	}

	rc = draw(layout, (size_t)count, f.height);
	if (rc) {
		return rc;
	}

	if (text != last_text) {
		strncpy(last_text, text, sizeof(last_text) - 1);
		last_text[sizeof(last_text) - 1] = '\0';
	}
	return count;
}

int app_oled_clear(void)
{
	if (!ready) {
		return -ENODEV;
	}
	last_text[0] = '\0';
	return draw(NULL, 0, 0);
}

int app_oled_font_set(int idx)
{
	struct app_oled_font f;
	int rc;

	rc = app_oled_font_info(idx, &f);
	if (rc) {
		return rc;
	}
	rc = cfb_framebuffer_set_font(oled, idx);
	if (rc) {
		return rc;
	}
	font_idx = idx;

	rc = app_oled_show(last_text, NULL, NULL);
	if (rc == -E2BIG) {
		(void)app_oled_clear();
	}
	return (rc < 0) ? rc : 0;
}

int app_oled_setup(void)
{
	int best = -1;
	uint8_t best_h = UINT8_MAX;
	int n;
	int rc;

	if (!device_is_ready(oled)) {
		printk("OLED display %s not ready\n", oled->name);
		return -ENODEV;
	}

	if (display_set_pixel_format(oled, PIXEL_FORMAT_MONO10) != 0 &&
	    display_set_pixel_format(oled, PIXEL_FORMAT_MONO01) != 0) {
		printk("OLED: no monochrome pixel format\n");
		return -ENOTSUP;
	}

	rc = cfb_framebuffer_init(oled);
	if (rc) {
		printk("OLED: cfb_framebuffer_init failed: %d\n", rc);
		return rc;
	}

	ready = true;

	/* Default to the smallest font that fits, so the most text fits. */
	n = cfb_get_numof_fonts(oled);
	for (int i = 0; i < n; i++) {
		uint8_t w, h;

		if (cfb_get_font_size(oled, i, &w, &h) == 0 && h <= OLED_HEIGHT &&
		    w <= OLED_WIDTH && h < best_h) {
			best = i;
			best_h = h;
		}
	}
	if (best < 0) {
		printk("OLED: no font fits the display\n");
		ready = false;
		return -ENOTSUP;
	}

	font_idx = best;
	(void)cfb_framebuffer_set_font(oled, font_idx);
	(void)app_oled_clear();
	(void)display_blanking_off(oled);

	return 0;
}
