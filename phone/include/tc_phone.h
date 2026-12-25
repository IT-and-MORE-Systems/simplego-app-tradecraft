/* SPDX-License-Identifier: AGPL-3.0-only
 * Copyright (c) 2026 IT and More Systems (SimpleGo)
 *
 * Tradecraft on the SimpleGo Phone: the App's descriptor for the App host.
 * The host registers it with sg_apphost_add(); its texts are i18n keys the
 * host translates (the Store's description, the name, the remove warning).
 */
#ifndef TC_PHONE_H
#define TC_PHONE_H

#include "sg_app.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TC_PHONE_APP_ID "simplego.tradecraft"

extern const sg_app_desc_t simplego_tradecraft_app;

#ifdef __cplusplus
}
#endif
#endif /* TC_PHONE_H */
