/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* The parameters' functions (the tables: params_data.c). */
#include "dampf.h"
#include "params.h"
#include <math.h>
#include <stdio.h>

int dp_param_layer(int p) { return p < DP_NGLOBAL || p >= DP_NPARAM ? -1 : (p - DP_NGLOBAL) / DP_LSTRIDE; }
int dp_param_offset(int p) { return p < DP_NGLOBAL ? p : (p - DP_NGLOBAL) % DP_LSTRIDE; }

int dp_param_monster(int p)
{
    if (p < DP_NGLOBAL) return p == P_BOLT || p == P_AGE || p == P_MORPH || p == P_MUTATE || p == P_MIDI_OUT || p == P_LAYER_SEL;
    if (dp_param_layer(p) > 0) return 1;
    int o = dp_param_offset(p);
    if (o >= L_PITCH && o < L_VEL) return o - L_PITCH >= DP_CLASSIC_STEPS;
    if (o >= L_VEL) return o - L_VEL >= DP_CLASSIC_STEPS;
    return o >= L_FOLD;
}

const dp_param_t *dp_param_info(int p)
{
    if (p < 0 || p >= DP_NPARAM) return 0;
    if (p < DP_NGLOBAL) return &DP_GLOBALS[p];
    int o = dp_param_offset(p);
    if (o < L_PITCH) return &DP_LAYER_PARAMS[o];
    return o < L_VEL ? &DP_STEP_PITCH : &DP_STEP_VEL;
}

void dp_param_name(int p, char *out, int len)
{
    const dp_param_t *d = dp_param_info(p);
    if (!d) { snprintf(out, (size_t)len, "?"); return; }
    if (p < DP_NGLOBAL) { snprintf(out, (size_t)len, "%s", d->name); return; }
    int l = dp_param_layer(p), o = dp_param_offset(p);
    if (o >= L_PITCH) snprintf(out, (size_t)len, "L%d %s %d", l + 1, d->name, (o < L_VEL ? o - L_PITCH : o - L_VEL) + 1);
    else snprintf(out, (size_t)len, "L%d %s", l + 1, d->name);
}

float dp_param_min(int p)
{
    const dp_param_t *i = dp_param_info(p);
    return i && i->kind == PK_BIPOLAR ? -1.0f : 0.0f;
}

float dp_param_max(int p)
{
    const dp_param_t *i = dp_param_info(p);
    if (!i) return 1;
    return i->kind == PK_CHOICE ? (float)(i->count - 1) : 1.0f;
}

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
float dp_tempo_bpm(float v) { return roundf(30.0f + clamp01(v) * 270.0f); }
float dp_vco_hz(float v) { return 8.0f * exp2f(clamp01(v) * 10.5f); }
float dp_decay_s(float v) { return 0.004f * exp2f(clamp01(v) * 11.0f); }
float dp_cutoff_hz(float v) { return 20.0f * exp2f(clamp01(v) * 9.8f); }
float dp_body_hz(float v) { return 30.0f * exp2f(clamp01(v) * 6.06f); }
float dp_step_semis(float v) { return (v < -1 ? -1 : v > 1 ? 1 : v) * 12.0f; }

static void hz(char *out, int len, float f)
{
    if (f >= 1000.0f) snprintf(out, (size_t)len, "%.2f kHz", f / 1000.0f);
    else snprintf(out, (size_t)len, "%.0f Hz", f);
}
static void secs(char *out, int len, float s)
{
    if (s >= 1.0f) snprintf(out, (size_t)len, "%.2f s", s);
    else snprintf(out, (size_t)len, "%.0f ms", s * 1000.0f);
}

void dp_value_text(int p, float v, char *out, int len)
{
    const dp_param_t *d = dp_param_info(p);
    if (!d) { snprintf(out, (size_t)len, "?"); return; }
    if (d->kind == PK_CHOICE) {
        int k = (int)lroundf(v); k = k < 0 ? 0 : k >= d->count ? d->count - 1 : k;
        snprintf(out, (size_t)len, "%s", d->choice[k]);
        return;
    }
    if (d->kind == PK_SWITCH) {
        if (p == P_FRANK) snprintf(out, (size_t)len, "%s", v > 0.5f ? "AWAKE" : "ASLEEP");
        else snprintf(out, (size_t)len, "%s", v > 0.5f ? "ON" : "OFF");
        return;
    }
    if (p < DP_NGLOBAL) {
        if (p == P_TEMPO) { snprintf(out, (size_t)len, "%.0f BPM", dp_tempo_bpm(v)); return; }
        snprintf(out, (size_t)len, "%.0f %%", v * 100.0f);
        return;
    }
    int o = dp_param_offset(p);
    if (o >= L_PITCH && o < L_VEL) { snprintf(out, (size_t)len, "%+.1f ST", dp_step_semis(v)); return; }
    switch (o) {
    case L_VCO1_FREQ: case L_VCO2_FREQ: hz(out, len, dp_vco_hz(v)); return;
    case L_CUTOFF: hz(out, len, dp_cutoff_hz(v)); return;
    case L_BODY_TUNE: hz(out, len, dp_body_hz(v)); return;
    case L_VCO_DECAY: case L_VCF_DECAY: case L_VCA_DECAY: case L_EG3_DECAY: case L_BODY_DECAY:
        secs(out, len, o == L_BODY_DECAY ? 0.05f * exp2f(clamp01(v) * 6.0f) : dp_decay_s(v)); return;
    case L_EG3_ATTACK: secs(out, len, 0.0005f * exp2f(clamp01(v) * 12.0f)); return;
    case L_PAN: {
        int q = (int)lroundf(v * 50.0f);
        if (q == 0) snprintf(out, (size_t)len, "C");
        else snprintf(out, (size_t)len, "%c %d", q < 0 ? 'L' : 'R', q < 0 ? -q : q);
        return;
    }
    case L_FMORPH:
        if (v < 0.02f) snprintf(out, (size_t)len, "LP");
        else if (v > 0.98f) snprintf(out, (size_t)len, "HP");
        else if (fabsf(v - 0.5f) < 0.02f) snprintf(out, (size_t)len, "BP");
        else snprintf(out, (size_t)len, "%s %.0f %%", v < 0.5f ? "LP>BP" : "BP>HP", (v < 0.5f ? v * 2.0f : v * 2.0f - 1.0f) * 100.0f);
        return;
    case L_CURVE:
        if (fabsf(v - 0.5f) < 0.02f) snprintf(out, (size_t)len, "EXP");
        else snprintf(out, (size_t)len, "%s %.0f", v < 0.5f ? "PUNCH" : "LINEAR", fabsf(v - 0.5f) * 200.0f);
        return;
    default: break;
    }
    if (d->kind == PK_BIPOLAR) snprintf(out, (size_t)len, "%+.0f %%", v * 100.0f);
    else snprintf(out, (size_t)len, "%.0f %%", v * 100.0f);
}
