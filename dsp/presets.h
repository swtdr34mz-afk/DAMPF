/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* The factory presets (the host's programs): all parameters and each layer's data (the steps' extras, B, the patch). */
#pragma once
#include "dampf.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { const char *name; const char *style; int monster; } dp_preset_t;
extern const dp_preset_t DP_PRESETS[];
extern const int DP_NPRESETS;
void dp_preset(int i, float *v, dp_layer_data_t *data);   /* v: DP_NPARAM values; data: DP_LAYERS */
int dp_preset_keeps(int p);              /* a parameter a preset leaves as it is (TEMPO, SEQ MODE, CLOCK DIV, VOLUME, ...) */

#ifdef __cplusplus
}
#endif
