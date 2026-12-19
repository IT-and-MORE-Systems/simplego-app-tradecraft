/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Things every module of the Tradecraft core shares: the injected clock and
 * the flash rate rule. Plain C11, no allocation, no platform headers.
 */
#ifndef TC_COMMON_H
#define TC_COMMON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The clock is injected: milliseconds, free running, 32 bit, may wrap. */
typedef uint32_t (*tc_now_fn)(void *ctx);

/* Milliseconds from `start` to `now`, correct across a 32 bit wrap. */
static inline uint32_t tc_elapsed(uint32_t now, uint32_t start)
{
    return (uint32_t)(now - start);
}

/* Flash rate rule (photosensitivity). Every view that flashes keeps at least
 * TC_MIN_ONSET_MS between two light-on edges, which is at most 2.5 flashes
 * per second on average and never more than 3 in any one second. */
#define TC_MIN_ONSET_MS         400u
#define TC_MAX_FLASHES_PER_SEC_X10 25u

#ifdef __cplusplus
}
#endif
#endif /* TC_COMMON_H */
