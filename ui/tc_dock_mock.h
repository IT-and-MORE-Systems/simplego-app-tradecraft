/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * MOCK OF THE HOST'S DOCK. The Dock (starry sky, GO with its chevrons, the two
 * side handles) is part of the SimpleGo Phone host, not of this App. This
 * static copy only exists so the PC screenshots show the whole screen as the
 * real Phone draws it. It is built from the Dock reference (template release
 * 1, sections 2 and 3); the images come from tools/gen_dock.py. On the device
 * it is not built: the host draws the Dock and the App area ends above it.
 */
#ifndef TC_DOCK_MOCK_H
#define TC_DOCK_MOCK_H

#include "lvgl.h"

/* where the parts really are on the screen (for the checks of the report) */
typedef struct {
    lv_area_t dock;            /* the whole Dock strip                       */
    lv_area_t hairline;
    lv_area_t go;              /* the GO disc, 66 x 66                        */
    lv_area_t chev[6];         /* 10 x 18 each: three left, three right       */
    lv_area_t handle[2];       /* the 68 x 44 box, [0] left, [1] right (the part off the screen counts) */
    lv_area_t icon[2];         /* the 24 x 24 glyph box of each handle        */
    int chev_opa[6];
} tc_dock_geo_t;

/* Build the Dock at the bottom of `parent` (480 x 800). */
void tc_dock_mock_create(lv_obj_t *parent);
void tc_dock_mock_geometry(tc_dock_geo_t *g);

#endif
