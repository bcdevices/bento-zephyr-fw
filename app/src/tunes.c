// SPDX-License-Identifier: Apache-2.0

//
// Copyright (c) 2026 Blue Clover Devices
//

/*
 * tunes.c - Built-in tunes for the buzzer jukebox.
 *
 * Every melody here is traditional or long in the public domain, and each
 * RTTTL string is our own transcription. To add a tune, append a row: a
 * short lowercase name with no spaces or ':' (test plans type it), a title,
 * and the RTTTL. "make test" checks that every row parses.
 *
 * Keep "twinkle" first: it is what "bento buzzer play" plays with no
 * argument, and existing test plans expect its 14 notes.
 */

#include <string.h>

#include "tunes.h"

static const struct tune tunes[] = {
	{ "twinkle", "Twinkle, Twinkle, Little Star",
	  "twinkle:d=4,o=5,b=120:c,c,g,g,a,a,2g,f,f,e,e,d,d,2c" },
	{ "ode", "Ode to Joy (Beethoven)",
	  "ode:d=4,o=5,b=140:e,e,f,g,g,f,e,d,c,c,d,e,e.,8d,2d" },
	{ "jingle", "Jingle Bells (chorus)",
	  "jingle:d=4,o=5,b=180:e,e,2e,e,e,2e,e,g,c.,8d,1e,"
	  "f,f,f.,8f,f,e,e,8e,8e,e,d,d,e,2d,2g" },
	{ "merry", "We Wish You a Merry Christmas",
	  "merry:d=4,o=5,b=160:g4,c,8c,8d,8c,8b4,a4,a4,a4,d,8d,8e,8d,8c,"
	  "b4,g4,g4,e,8e,8f,8e,8d,c,a4,8g4,8g4,a4,d,b4,2c" },
	{ "tree", "O Christmas Tree",
	  "tree:d=4,o=5,b=100:8d,8g.,16g,g.,8a,8b.,16b,b.,8b,8a,8b,c6,f#,a,g" },
	{ "mary", "Mary Had a Little Lamb",
	  "mary:d=4,o=5,b=140:e,d,c,d,e,e,2e,d,d,2d,e,g,2g,"
	  "e,d,c,d,e,e,e,e,d,d,e,d,1c" },
	{ "jacques", "Frere Jacques",
	  "jacques:d=4,o=5,b=140:c,d,e,c,c,d,e,c,e,f,2g,e,f,2g,"
	  "8g,8a,8g,8f,e,c,8g,8a,8g,8f,e,c,c,g4,2c,c,g4,2c" },
	{ "elise", "Fur Elise (Beethoven), opening",
	  "elise:d=8,o=5,b=125:e6,d#6,e6,d#6,e6,b,d6,c6,4a,p,c,e,a,4b,p,"
	  "e,g#,b,4c6,p,e,e6,d#6,e6,d#6,e6,b,d6,c6,4a,p,c,e,a,4b,p,e,c6,b,2a" },
	{ "charge", "Charge! (fanfare)",
	  "charge:d=8,o=5,b=200:g,c6,e6,4g6,e6,2g6" },
	{ "shave", "Shave and a Haircut",
	  "shave:d=4,o=5,b=160:c6,8g,8g,a,g,p,b,c6" },
};

size_t tunes_count(void)
{
	return sizeof(tunes) / sizeof(tunes[0]);
}

const struct tune *tunes_get(size_t i)
{
	return (i < tunes_count()) ? &tunes[i] : NULL;
}

const struct tune *tunes_find(const char *name)
{
	if (name == NULL) {
		return NULL;
	}
	for (size_t i = 0; i < tunes_count(); i++) {
		if (strcmp(name, tunes[i].name) == 0) {
			return &tunes[i];
		}
	}
	return NULL;
}
