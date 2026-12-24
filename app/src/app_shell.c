// SPDX-License-Identifier: Apache-2.0

//
// Copyright (c) 2026 Blue Clover Devices
//

/*
 * app_shell.c - Board-specific shell commands for exercising Bento
 * peripherals over the USB CDC-ACM shell.
 *
 * Generic buses have their own built-in shell modules (gpio, i2c, spi,
 * sensor, adc). The commands here cover the board-specific peripherals
 * that lack a stock module: the PWM buzzer, the WS2812 RGB LED and the
 * mikroBUS OLED W 2 Click. They are grouped under a "bento" root command.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/shell/shell.h>
#include <zephyr/drivers/sensor.h>

#include "app_buzzer.h"
#include "app_ledstrip.h"
#include "app_oled.h"
#include "app_sensor.h"
#include "tunes.h"

/* ---- buzzer ------------------------------------------------------------ */

static int cmd_buzzer_beep(const struct shell *sh, size_t argc, char **argv)
{
	uint32_t freq_hz = 880U;
	uint32_t duration_ms = 200U;
	int rc;

	if (argc >= 2) {
		freq_hz = (uint32_t)strtoul(argv[1], NULL, 0);
	}
	if (argc >= 3) {
		duration_ms = (uint32_t)strtoul(argv[2], NULL, 0);
	}

	if (freq_hz == 0U) {
		shell_error(sh, "frequency must be > 0");
		return -EINVAL;
	}

	rc = app_buzzer_beep(freq_hz, duration_ms);
	if (rc) {
		shell_error(sh, "beep failed: %d", rc);
		return rc;
	}

	shell_print(sh, "beeped %u Hz for %u ms", freq_hz, duration_ms);
	return 0;
}

static int cmd_buzzer_sweep(const struct shell *sh, size_t argc, char **argv)
{
	int rc;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	rc = app_buzzer_startup_sweep();
	if (rc) {
		shell_error(sh, "sweep failed: %d", rc);
		return rc;
	}

	shell_print(sh, "sweep complete");
	return 0;
}

/*
 * Resolve the play argument: RTTTL if it has a ':', else a jukebox tune
 * name (tunes.c). No argument plays the first tune.
 */
static const char *find_tune(const char *arg)
{
	const struct tune *t;

	if (arg == NULL) {
		return tunes_get(0)->rtttl;
	}
	if (strchr(arg, ':') != NULL) {
		return arg;
	}
	t = tunes_find(arg);
	return (t != NULL) ? t->rtttl : NULL;
}

/*
 * Parsed notes for "bento buzzer play". Static rather than on the shell
 * thread's stack; the shell runs one command at a time. A full command
 * line (CONFIG_SHELL_CMD_BUFF_SIZE) of the shortest notes ("c,") fits.
 */
#define TUNE_MAX_NOTES 256
static struct rtttl_note tune_notes[TUNE_MAX_NOTES];

static int cmd_buzzer_play(const struct shell *sh, size_t argc, char **argv)
{
	const char *tune = find_tune((argc >= 2) ? argv[1] : NULL);
	struct rtttl_error err = { 0 };
	int count;
	int rc;

	if (tune == NULL) {
		shell_error(sh, "unknown tune '%s'; built-in tunes:", argv[1]);
		for (size_t i = 0; i < tunes_count(); i++) {
			shell_error(sh, "  %s", tunes_get(i)->name);
		}
		return -ENOENT;
	}

	/* Parse the whole tune first, so a bad string plays nothing. */
	count = rtttl_parse(tune, tune_notes, ARRAY_SIZE(tune_notes), &err);
	if (count < 0) {
		shell_error(sh, "bad rtttl: %s at char %u", err.msg,
			    (unsigned int)err.pos);
		return count;
	}

	rc = app_buzzer_play(tune_notes, (size_t)count);
	if (rc) {
		shell_error(sh, "play failed: %d", rc);
		return rc;
	}

	/* count includes pauses: every RTTTL entry is a note. */
	shell_print(sh, "played %d notes", count);
	return 0;
}

/*
 * "bento buzzer list": one line per jukebox tune, e.g.
 *   tune jingle: 26 notes, 10.7 s, Jingle Bells (chorus)
 */
static int cmd_buzzer_list(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	for (size_t i = 0; i < tunes_count(); i++) {
		const struct tune *t = tunes_get(i);
		uint32_t ms = 0;
		int count;

		count = rtttl_parse(t->rtttl, tune_notes, ARRAY_SIZE(tune_notes),
				    NULL);
		for (int k = 0; k < count; k++) {
			ms += tune_notes[k].duration_ms;
		}
		shell_print(sh, "tune %s: %d notes, %u.%u s, %s", t->name, count,
			    (unsigned int)(ms / 1000U),
			    (unsigned int)((ms % 1000U) / 100U), t->title);
	}
	shell_print(sh, "%u tunes", (unsigned int)tunes_count());
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(sub_buzzer,
	SHELL_CMD_ARG(beep, NULL,
		"Sound the buzzer.\n"
		"Usage: bento buzzer beep [freq_hz] [duration_ms]",
		cmd_buzzer_beep, 1, 2),
	SHELL_CMD(sweep, NULL, "Play the startup note sweep.", cmd_buzzer_sweep),
	SHELL_CMD_ARG(play, NULL,
		"Play a tune; blocks until it finishes.\n"
		"Usage: bento buzzer play [<tune> | \"<rtttl>\"]\n"
		"  <tune>   a jukebox tune name; see bento buzzer list\n"
		"  <rtttl>  e.g. \"name:d=4,o=5,b=120:c,d,e\" (quote it)\n"
		"With no argument, plays twinkle.\n"
		"Prints \"played <n> notes\"; n counts pauses (p) too.",
		cmd_buzzer_play, 1, 1),
	SHELL_CMD(list, NULL, "List the jukebox tunes bento buzzer play knows.",
		  cmd_buzzer_list),
	SHELL_SUBCMD_SET_END
);

/* ---- ledstrip ---------------------------------------------------------- */

static int cmd_ledstrip_set(const struct shell *sh, size_t argc, char **argv)
{
	unsigned long r, g, b;
	int rc;

	r = strtoul(argv[1], NULL, 0);
	g = strtoul(argv[2], NULL, 0);
	b = strtoul(argv[3], NULL, 0);

	if (r > 255 || g > 255 || b > 255) {
		shell_error(sh, "each channel must be 0..255");
		return -EINVAL;
	}

	rc = app_ledstrip_set_rgb((uint8_t)r, (uint8_t)g, (uint8_t)b);
	if (rc) {
		shell_error(sh, "set failed: %d", rc);
		return rc;
	}

	shell_print(sh, "ledstrip set to %lu,%lu,%lu", r, g, b);
	return 0;
}

static int cmd_ledstrip_off(const struct shell *sh, size_t argc, char **argv)
{
	int rc;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	rc = app_ledstrip_off();
	if (rc) {
		shell_error(sh, "off failed: %d", rc);
		return rc;
	}

	shell_print(sh, "ledstrip off");
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(sub_ledstrip,
	SHELL_CMD_ARG(set, NULL,
		"Set every pixel to an RGB color.\n"
		"Usage: bento ledstrip set <r> <g> <b>   (0..255 each)",
		cmd_ledstrip_set, 4, 0),
	SHELL_CMD(off, NULL, "Turn the LED strip off.", cmd_ledstrip_off),
	SHELL_SUBCMD_SET_END
);

/* ---- sensor ------------------------------------------------------------ */

static int cmd_sensor_read(const struct shell *sh, size_t argc, char **argv)
{
	struct sensor_value temp, hum, press;
	int rc;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	rc = app_sensor_environmental_read(&temp, &hum, &press);
	if (rc) {
		shell_error(sh, "read failed: %d", rc);
		return rc;
	}

	shell_print(sh, "temp: %.2f C", sensor_value_to_double(&temp));
	shell_print(sh, "hum:  %.2f %%RH", sensor_value_to_double(&hum));
	shell_print(sh, "pres: %.2f kPa", sensor_value_to_double(&press));
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(sub_sensor,
	SHELL_CMD(read, NULL, "Read the BME280 (temp/humidity/pressure).",
		  cmd_sensor_read),
	SHELL_SUBCMD_SET_END
);

/* ---- oled -------------------------------------------------------------- */

/*
 * "bento oled print <text...>": the words are joined with single spaces,
 * so quoting is optional. '|' starts a new row. Replies
 *   oled shows <n> rows
 *   row 1: <text>
 * and the "row" lines never appear in the echoed command, so a test plan
 * can match on them.
 */
static int cmd_oled_print(const struct shell *sh, size_t argc, char **argv)
{
	static char text[CONFIG_SHELL_CMD_BUFF_SIZE];
	static oled_row_t rows[OLED_LAYOUT_MAX_ROWS];
	struct app_oled_font f;
	size_t needed = 0;
	size_t len = 0;
	int count;

	text[0] = '\0';
	for (size_t i = 1; i < argc; i++) {
		int n = snprintf(text + len, sizeof(text) - len, "%s%s",
				 (i > 1) ? " " : "", argv[i]);

		if (n < 0 || (size_t)n >= sizeof(text) - len) {
			shell_error(sh, "text too long");
			return -E2BIG;
		}
		len += (size_t)n;
	}

	count = app_oled_show(text, rows, &needed);
	if (count == -E2BIG &&
	    app_oled_font_info(app_oled_font_current(), &f) == 0) {
		shell_error(sh, "text too long: needs %u rows, font %d fits %u rows of %u",
			    (unsigned int)needed, app_oled_font_current(), f.rows,
			    f.cols);
		return count;
	}
	if (count < 0) {
		shell_error(sh, "oled print failed: %d", count);
		return count;
	}

	shell_print(sh, "oled shows %d rows", count);
	for (int r = 0; r < count; r++) {
		shell_print(sh, "row %d: %s", r + 1, rows[r]);
	}
	return 0;
}

static int cmd_oled_clear(const struct shell *sh, size_t argc, char **argv)
{
	int rc;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	rc = app_oled_clear();
	if (rc) {
		shell_error(sh, "oled clear failed: %d", rc);
		return rc;
	}
	shell_print(sh, "oled cleared");
	return 0;
}

static void print_font(const struct shell *sh, int idx)
{
	struct app_oled_font f;

	if (app_oled_font_info(idx, &f) == 0) {
		shell_print(sh, "font %d: %ux%u px, %u cols x %u rows%s", idx,
			    f.width, f.height, f.cols, f.rows,
			    (idx == app_oled_font_current()) ? " (current)" : "");
	}
}

/* "bento oled font" lists the fonts; "bento oled font <n>" picks one. */
static int cmd_oled_font(const struct shell *sh, size_t argc, char **argv)
{
	int count = app_oled_font_count();
	int rc;

	if (count < 0) {
		shell_error(sh, "oled not ready: %d", count);
		return count;
	}

	if (argc < 2) {
		for (int i = 0; i < count; i++) {
			print_font(sh, i);
		}
		return 0;
	}

	rc = app_oled_font_set((int)strtol(argv[1], NULL, 0));
	if (rc == -EINVAL) {
		shell_error(sh, "font must be 0..%d", count - 1);
		return rc;
	}
	if (rc == -E2BIG) {
		shell_warn(sh, "last text does not fit this font; display cleared");
	} else if (rc) {
		shell_error(sh, "font change failed: %d", rc);
		return rc;
	}
	print_font(sh, app_oled_font_current());
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(sub_oled,
	SHELL_CMD_ARG(print, NULL,
		"Show text on the OLED W 2 Click, word-wrapped.\n"
		"Usage: bento oled print <text...>\n"
		"  '|' starts a new row, e.g. bento oled print Now playing|jingle\n"
		"Leaves the display unchanged if the text does not fit.",
		cmd_oled_print, 2, 16),
	SHELL_CMD(clear, NULL, "Clear the OLED.", cmd_oled_clear),
	SHELL_CMD_ARG(font, NULL,
		"List fonts, or pick one and redraw.\n"
		"Usage: bento oled font [n]",
		cmd_oled_font, 1, 1),
	SHELL_SUBCMD_SET_END
);

/* ---- root -------------------------------------------------------------- */

SHELL_STATIC_SUBCMD_SET_CREATE(sub_bento,
	SHELL_CMD(buzzer, &sub_buzzer, "Buzzer (PWM) commands.", NULL),
	SHELL_CMD(ledstrip, &sub_ledstrip, "WS2812 RGB LED commands.", NULL),
	SHELL_CMD(oled, &sub_oled, "OLED W 2 Click (mikroBUS) text commands.",
		  NULL),
	SHELL_CMD(sensor, &sub_sensor, "BME280 environmental sensor commands.",
		  NULL),
	SHELL_SUBCMD_SET_END
);

SHELL_CMD_REGISTER(bento, &sub_bento, "Bento board peripheral commands", NULL);
