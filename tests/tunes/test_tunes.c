// SPDX-License-Identifier: Apache-2.0

//
// Copyright (c) 2026 Blue Clover Devices
//

/*
 * Host unit tests for the jukebox table in app/src/tunes.c: every built-in
 * tune must parse, fit the player, and have a name a test plan can type.
 * Build and run with `make test`.
 */

#include <stdio.h>
#include <string.h>

#include "rtttl.h"
#include "tunes.h"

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

/* Same capacity as the player in app_shell.c. */
#define MAX_NOTES 256
static struct rtttl_note notes[MAX_NOTES];

static void test_every_tune_parses(void)
{
	CHECK(tunes_count() >= 2);

	for (size_t i = 0; i < tunes_count(); i++) {
		const struct tune *t = tunes_get(i);
		struct rtttl_error err = { 0 };
		unsigned long ms = 0;
		int n;

		CHECK(t != NULL && t->name && t->title && t->rtttl);
		/* Names are typed in shell commands: no spaces, quotes or ':'. */
		CHECK(strpbrk(t->name, " \t\"':|") == NULL);
		CHECK(strlen(t->name) > 0 && strlen(t->name) <= 16);
		/* Each name is unique and finds itself. */
		CHECK(tunes_find(t->name) == t);

		n = rtttl_parse(t->rtttl, notes, MAX_NOTES, &err);
		if (n < 0) {
			printf("tune '%s': bad rtttl: %s at char %u\n", t->name,
			       err.msg, (unsigned int)err.pos);
		}
		CHECK(n > 0);
		for (int k = 0; k < n; k++) {
			ms += notes[k].duration_ms;
		}
		/* Keep jingles short enough for a test step's timeout. */
		CHECK(ms <= 30000);
		printf("  %-8s %3d notes %5.1f s  %s\n", t->name, n, ms / 1000.0,
		       t->title);
	}
}

static void test_defaults_and_lookup(void)
{
	/* Existing plans expect the default tune to be twinkle, 14 notes. */
	CHECK(strcmp(tunes_get(0)->name, "twinkle") == 0);
	CHECK(rtttl_parse(tunes_get(0)->rtttl, notes, MAX_NOTES, NULL) == 14);
	/* And ode to be 15 notes. */
	CHECK(rtttl_parse(tunes_find("ode")->rtttl, notes, MAX_NOTES, NULL) == 15);
	CHECK(tunes_find("nope") == NULL);
	CHECK(tunes_find(NULL) == NULL);
	CHECK(tunes_get(tunes_count()) == NULL);
}

int main(void)
{
	test_every_tune_parses();
	test_defaults_and_lookup();

	printf("%d checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
