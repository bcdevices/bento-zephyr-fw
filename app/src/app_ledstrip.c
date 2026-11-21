// SPDX-License-Identifier: Apache-2.0

//
// Copyright (c) 2019-2026 Blue Clover Devices
//

/*
 * app_ledstrip.c - WS2812 RGB LED control on the Bento board.
 *
 * Drives the LTST-E683CEGBW WS2812-compatible RGB LED through Zephyr's
 * WS2812 PIO led_strip driver via the "led-strip" devicetree alias. On
 * Bento the LED 5V rail is gated by the relay_5v boot-on regulator (so no
 * GPIO power-enable is needed here); the data pin is GPIO14 (low GPIO bank).
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/led_strip.h>

#include "app_ledstrip.h"

#define STRIP_NODE DT_ALIAS(led_strip)
#define NUM_LEDS   DT_PROP(STRIP_NODE, chain_length)

static const struct device *const strip = DEVICE_DT_GET(STRIP_NODE);
static size_t ledstrip_counter;

static const struct led_rgb colors[] = {
	{ .r = 0x1f, .g = 0x00, .b = 0x00 },   /* red */
	{ .r = 0x00, .g = 0x1f, .b = 0x00 },   /* green */
	{ .r = 0x00, .g = 0x00, .b = 0x1f },   /* blue */
};

static struct led_rgb pixels[NUM_LEDS];

int app_ledstrip_setup(void)
{
	if (!device_is_ready(strip)) {
		printk("LED strip device %s not ready\n", strip->name);
		return -ENODEV;
	}

	ledstrip_counter = 0;

	return 0;
}

int app_ledstrip_run(void)
{
	const struct led_rgb *c = &colors[ledstrip_counter % ARRAY_SIZE(colors)];

	ledstrip_counter++;

	return app_ledstrip_set_rgb(c->r, c->g, c->b);
}

static int ledstrip_write(uint8_t r, uint8_t g, uint8_t b)
{
	if (!device_is_ready(strip)) {
		return -ENODEV;
	}

	for (size_t i = 0; i < NUM_LEDS; i++) {
		pixels[i].r = r;
		pixels[i].g = g;
		pixels[i].b = b;
	}

	return led_strip_update_rgb(strip, pixels, NUM_LEDS);
}

/*
 * Blinking runs on the system workqueue, so it keeps going after the shell
 * command returns. Setting a fixed colour or turning the LED off stops it.
 */
static struct led_rgb blink_color;
static uint32_t blink_half_period_ms;
static bool blink_lit;

static void blink_handler(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(blink_work, blink_handler);

static void blink_handler(struct k_work *work)
{
	ARG_UNUSED(work);

	blink_lit = !blink_lit;
	if (blink_lit) {
		(void)ledstrip_write(blink_color.r, blink_color.g, blink_color.b);
	} else {
		(void)ledstrip_write(0, 0, 0);
	}

	k_work_schedule(&blink_work, K_MSEC(blink_half_period_ms));
}

static void blink_stop(void)
{
	struct k_work_sync sync;

	(void)k_work_cancel_delayable_sync(&blink_work, &sync);
}

int app_ledstrip_set_rgb(uint8_t r, uint8_t g, uint8_t b)
{
	blink_stop();

	return ledstrip_write(r, g, b);
}

int app_ledstrip_blink(uint8_t r, uint8_t g, uint8_t b, uint32_t period_ms)
{
	if (!device_is_ready(strip)) {
		return -ENODEV;
	}

	if (period_ms < 100 || period_ms > 10000) {
		return -EINVAL;
	}

	blink_stop();

	blink_color = (struct led_rgb){ .r = r, .g = g, .b = b };
	blink_half_period_ms = period_ms / 2;
	blink_lit = true;

	int rc = ledstrip_write(r, g, b);

	k_work_schedule(&blink_work, K_MSEC(blink_half_period_ms));

	return rc;
}

int app_ledstrip_off(void)
{
	return app_ledstrip_set_rgb(0, 0, 0);
}
