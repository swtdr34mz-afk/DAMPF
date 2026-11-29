/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* (the tables behind dp_param_info) */
#pragma once
#include "dampf.h"

#ifdef __cplusplus
extern "C" {
#endif
extern const dp_param_t DP_GLOBALS[DP_NGLOBAL];
extern const dp_param_t DP_LAYER_PARAMS[L_PITCH];
extern const dp_param_t DP_STEP_PITCH, DP_STEP_VEL;

/* the knobs' units (shared by the engine and the value texts) */
float dp_vco_hz(float v);        /* VCO FREQ: 8 Hz .. 11.6 kHz */
float dp_decay_s(float v);       /* the decays: 4 ms .. 8 s */
float dp_cutoff_hz(float v);     /* 20 Hz .. 18 kHz */
float dp_body_hz(float v);       /* BODY TUNE: 30 Hz .. 2 kHz */
float dp_step_semis(float v);    /* a step's PITCH: -12 .. +12 semitones */
#ifdef __cplusplus
}
#endif
