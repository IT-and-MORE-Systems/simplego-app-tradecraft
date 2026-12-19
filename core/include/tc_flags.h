/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Flags and semaphore: the colour of a flag at a point (used by the UI to
 * draw, and by the tests to compare every flag with hand-typed samples), and
 * the semaphore lookups.
 */
#ifndef TC_FLAGS_H
#define TC_FLAGS_H

#include <stdbool.h>

#include "tc_tables.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TC_COL_NONE 255      /* outside the flag (the notch of a swallow-tailed flag) */

/* x 0..299, y 0..199 in the flag box. Later primitives cover earlier ones. */
int tc_flag_colour_at(const tc_flag_t *f, int x, int y);
const tc_flag_t *tc_flag_find(char letter);
const tc_sema_t *tc_sema_find(char letter);

#ifdef __cplusplus
}
#endif
#endif
