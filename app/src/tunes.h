/* SPDX-License-Identifier: Apache-2.0 */

//
// Copyright (c) 2026 Blue Clover Devices
//

/*
 * tunes.h - The buzzer jukebox: tunes built into the firmware, played by
 * name with "bento buzzer play <name>" and listed with "bento buzzer list".
 *
 * Pure C with no Zephyr dependencies, so the table can be checked on the
 * host (see tests/tunes): every entry must parse as RTTTL.
 */

#ifndef TUNES_H_
#define TUNES_H_

#include <stddef.h>

struct tune {
	const char *name;   /* What a test plan types: "bento buzzer play <name>" */
	const char *title;  /* Human-readable title for "bento buzzer list" */
	const char *rtttl;  /* The tune itself */
};

/* Number of built-in tunes. The first one is the default. */
size_t tunes_count(void);

/* Tune @p i, or NULL if @p i is out of range. */
const struct tune *tunes_get(size_t i);

/* Tune named @p name (case-sensitive), or NULL if there is none. */
const struct tune *tunes_find(const char *name);

#endif /* TUNES_H_ */
