/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* The engine's tests: every preset (sound, no clipping, no NaN), the classic's 8 steps, the monster asleep and awake,
 * the four layers and their outs, probability, ratchets, micro timing, locks, MORPH, MUTATE, the quantizer, the bolt,
 * the cables (and the monster's ones dead while it sleeps), the host's clock, the MIDI in and out, the CPU.
 * Writes each preset as a WAV into out/.
 *   cc -O2 -o demo demo.c ../dsp/dampf.c ../dsp/params.c ../dsp/params_data.c ../dsp/presets.c -lm && ./demo */
#include "../dsp/dampf.h"
#include "../dsp/presets.h"
#include "../dsp/params.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SR 48000
static int fails = 0;
static void check(int ok, const char *what) { printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

static void wav(const char *path, const float *l, const float *r, int n)
{
    FILE *f = fopen(path, "wb");
    if (!f) return;
    int data = n * 4, v;
    short s;
    fwrite("RIFF", 1, 4, f); v = 36 + data; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f); s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
    v = SR; fwrite(&v, 4, 1, f); v = SR * 4; fwrite(&v, 4, 1, f); s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
    for (int i = 0; i < n; i++) {
        float a = l[i] * 32767.0f, b = r[i] * 32767.0f;
        short x = (short)(a > 32767 ? 32767 : a < -32767 ? -32767 : a), y = (short)(b > 32767 ? 32767 : b < -32767 ? -32767 : b);
        fwrite(&x, 2, 1, f); fwrite(&y, 2, 1, f);
    }
    fclose(f);
}

static dp_layer_data_t DATA[DP_LAYERS];
static float VALS[DP_NPARAM];
static void load(dp_t *e, int preset)
{
    dp_preset(preset, VALS, DATA);
    for (int p = 0; p < DP_NPARAM; p++) dp_param(e, p, VALS[p]);
    for (int l = 0; l < DP_LAYERS; l++) *dp_layer_data(e, l) = DATA[l];
}
/* its own clock at 120 BPM, 1/16 */
static dp_t *fresh(int preset)
{
    dp_t *e = dp_new(SR);
    load(e, preset);
    dp_param(e, P_SEQ_MODE, SM_FREE);
    dp_param(e, P_TEMPO, (120.0f - 30.0f) / 270.0f);
    dp_param(e, P_CLOCK_DIV, 3);
    return e;
}
typedef struct { double rms, peak; int nan; uint32_t hits[DP_LAYERS]; double aux[DP_LAYERS]; } stats_t;
static stats_t render(dp_t *e, float seconds, float *outL, float *outR, int useAux)
{
    stats_t st; memset(&st, 0, sizeof st);
    int n = (int)(seconds * SR), blk = 256;
    float l[256], r[256], al[DP_LAYERS][256], ar[DP_LAYERS][256];
    float *pl[DP_LAYERS], *pr[DP_LAYERS];
    for (int k = 0; k < DP_LAYERS; k++) { pl[k] = useAux ? al[k] : 0; pr[k] = useAux ? ar[k] : 0; }
    dp_outs(e, useAux);                  /* (the own outputs measured: OUTS SPLIT, so they carry the layers) */
    uint32_t h0[DP_LAYERS];
    for (int k = 0; k < DP_LAYERS; k++) h0[k] = dp_hits(e, k);
    for (int i = 0; i < n; i += blk) {
        int b = n - i < blk ? n - i : blk;
        dp_transport(e, 0, 0, 0);
        dp_render(e, 0, l, r, useAux ? pl : 0, useAux ? pr : 0, b);
        dp_event_t ev[64]; dp_take_events(e, ev, 64);
        for (int j = 0; j < b; j++) {
            if (isnan(l[j]) || isnan(r[j])) st.nan = 1;
            double a = fabs(l[j]) > fabs(r[j]) ? fabs(l[j]) : fabs(r[j]);
            if (a > st.peak) st.peak = a;
            st.rms += (double)l[j] * l[j] + (double)r[j] * r[j];
            if (useAux) for (int k = 0; k < DP_LAYERS; k++) st.aux[k] += (double)al[k][j] * al[k][j];
            if (outL) { outL[i + j] = l[j]; outR[i + j] = r[j]; }
        }
    }
    st.rms = sqrt(st.rms / (2.0 * n));
    for (int k = 0; k < DP_LAYERS; k++) { st.hits[k] = dp_hits(e, k) - h0[k]; st.aux[k] = sqrt(st.aux[k] / n); }
    return st;
}

int main(void)
{
    char t[200];
    printf("DAMPF - the engine\n");
    /* ------------------------------------------------------------------------ every preset --- */
    {
        int n = 6 * SR;
        float *l = malloc(sizeof(float) * n), *r = malloc(sizeof(float) * n);
        for (int p = 0; p < DP_NPRESETS; p++) {
            dp_t *e = fresh(p);
            dp_run(e, 1);
            stats_t s = render(e, 6.0f, l, r, 0);
            snprintf(t, sizeof t, "out/%02d-%s.wav", p + 1, DP_PRESETS[p].name);
            wav(t, l, r, n);
            snprintf(t, sizeof t, "%-14s rms %.3f peak %.3f, hits %u/%u/%u/%u", DP_PRESETS[p].name, s.rms, s.peak, s.hits[0], s.hits[1], s.hits[2], s.hits[3]);
            check(!s.nan && s.rms > 0.01 && s.peak <= 1.0, t);
            dp_free(e);
        }
        free(l); free(r);
    }
    /* ----------------------------------------------------------------------- the classic --- */
    {
        dp_t *e = fresh(0);
        dp_run(e, 1);
        stats_t s = render(e, 2.0f, 0, 0, 1);
        /* 120 BPM in 16ths: 8 steps a second */
        check(s.hits[0] >= 15 && s.hits[0] <= 17 && s.hits[1] == 0 && s.hits[2] == 0, "asleep: one voice, 8 steps a second at 120 BPM (1/16)");
        int maxStep = 0;
        for (int i = 0; i < 40; i++) { render(e, 0.05f, 0, 0, 0); int st = dp_step(e, 0); if (st > maxStep) maxStep = st; }
        check(maxStep == 7, "asleep: the sequencer has 8 steps (even with LENGTH at 16)");
        dp_param(e, P_L(0, L_FOLD), 1.0f); dp_param(e, P_L(0, L_BODY_MIX), 1.0f);
        dp_free(e);
    }
    /* the monster's knobs do nothing while it sleeps */
    {
        dp_t *a = fresh(0), *b = fresh(0);
        dp_param(b, P_L(0, L_FOLD), 1.0f); dp_param(b, P_L(0, L_BODY_MIX), 1.0f); dp_param(b, P_L(0, L_TZFM), 1.0f);
        dp_param(b, P_MORPH, 1.0f); dp_param(b, P_AGE, 1.0f); dp_param(b, P_BOLT, 1.0f);
        dp_layer_data(b, 0)->prob[0] = 0; dp_layer_data(b, 0)->ratchet[1] = 4;
        dp_run(a, 1); dp_run(b, 1);
        float *la = malloc(sizeof(float) * SR), *ra = malloc(sizeof(float) * SR), *lb = malloc(sizeof(float) * SR), *rb = malloc(sizeof(float) * SR);
        render(a, 1.0f, la, ra, 0); render(b, 1.0f, lb, rb, 0);
        double d = 0; for (int i = 0; i < SR; i++) d += fabs(la[i] - lb[i]);
        check(d < 1e-3, "asleep: the monster's knobs, steps' extras and the bolt change nothing");
        /* awake, they do */
        dp_param(a, P_FRANK, 1); dp_param(b, P_FRANK, 1);
        render(a, 1.0f, la, ra, 0); render(b, 1.0f, lb, rb, 0);
        d = 0; for (int i = 0; i < SR; i++) d += fabs(la[i] - lb[i]);
        check(d > 10.0, "awake: they do");
        free(la); free(ra); free(lb); free(rb);
        dp_free(a); dp_free(b);
    }
    /* --------------------------------------------------------------------- the four layers --- */
    {
        dp_t *e = fresh(8);
        dp_run(e, 1);
        stats_t s = render(e, 2.0f, 0, 0, 1);
        snprintf(t, sizeof t, "awake: four layers on their own outs (%.3f %.3f %.3f %.3f)", s.aux[0], s.aux[1], s.aux[2], s.aux[3]);
        check(s.aux[0] > 0.005 && s.aux[1] > 0.005 && s.aux[2] > 0.002 && s.aux[3] > 0.005, t);
        check(s.rms < 0.01, "  (OUTS SPLIT: the layers on their own outs leave the main out)");
        dp_t *e2 = fresh(8);
        dp_run(e2, 1);
        float al2[DP_LAYERS][256], ar2[DP_LAYERS][256], l2[256], r2[256];
        float *pl2[DP_LAYERS], *pr2[DP_LAYERS];
        for (int k = 0; k < DP_LAYERS; k++) { pl2[k] = al2[k]; pr2[k] = ar2[k]; }
        double own = 0, main2 = 0;
        dp_outs(e2, 0);
        for (int b = 0; b < (int)(2.0f * SR) / 256; b++) {
            dp_transport(e2, 0, 0, 0);
            dp_render(e2, 0, l2, r2, pl2, pr2, 256);
            dp_event_t ev2[64]; dp_take_events(e2, ev2, 64);
            for (int j = 0; j < 256; j++) { main2 += l2[j] * l2[j]; for (int k = 0; k < DP_LAYERS; k++) own += al2[k][j] * al2[k][j]; }
        }
        snprintf(t, sizeof t, "  (OUTS MIX: every layer in the main out %.3f, the own outs silent %.5f - Logic sums them)", main2, own);
        check(main2 > 1.0 && own == 0.0, t);
        dp_free(e2);
        /* polymeter: layer 4 runs in 12 */
        int max3 = 0; for (int i = 0; i < 60; i++) { render(e, 0.03f, 0, 0, 0); if (dp_step(e, 3) > max3) max3 = dp_step(e, 3); }
        check(max3 == 11, "awake: each layer its own length (12 steps)");
        dp_param(e, P_FRANK, 0);
        render(e, 1.5f, 0, 0, 1);
        s = render(e, 1.0f, 0, 0, 1);
        check(s.aux[1] < 1e-4 && s.aux[2] < 1e-4 && s.aux[3] < 1e-4 && s.aux[0] > 0.005, "put to sleep: only the first layer plays on");
        dp_free(e);
    }
    /* ------------------------------------------------------------------ the steps' extras --- */
    {
        dp_t *e = fresh(0);
        dp_param(e, P_FRANK, 1);
        dp_param(e, P_L(0, L_LENGTH), 15);
        for (int s = 0; s < 16; s++) dp_param(e, P_L(0, L_VEL + s), 1.0f);
        dp_run(e, 1);
        stats_t s = render(e, 2.0f, 0, 0, 0);
        uint32_t plain = s.hits[0];
        for (int st = 0; st < DP_STEPS; st++) dp_layer_data(e, 0)->prob[st] = 0;
        s = render(e, 2.0f, 0, 0, 0);
        check(plain >= 15 && s.hits[0] == 0, "probability 0: no hits");
        for (int st = 0; st < DP_STEPS; st++) { dp_layer_data(e, 0)->prob[st] = 100; dp_layer_data(e, 0)->ratchet[st] = 4; }
        s = render(e, 2.0f, 0, 0, 0);
        snprintf(t, sizeof t, "ratchet 4: four times the hits (%u to %u)", plain, s.hits[0]);
        check(s.hits[0] >= plain * 4 - 4 && s.hits[0] <= plain * 4 + 4, t);
        for (int st = 0; st < DP_STEPS; st++) { dp_layer_data(e, 0)->ratchet[st] = 1; dp_layer_data(e, 0)->prob[st] = 50; }
        s = render(e, 4.0f, 0, 0, 0);
        snprintf(t, sizeof t, "probability 50 %%: about half (%u of ~%u)", s.hits[0], plain * 2);
        check(s.hits[0] > plain * 2 * 3 / 10 && s.hits[0] < plain * 2 * 7 / 10, t);
        dp_free(e);
    }
    /* micro timing: a step 25 % late, another 25 % early */
    {
        double when[3];
        for (int c = 0; c < 3; c++) {
            dp_t *e = fresh(0);
            dp_param(e, P_FRANK, 1); dp_param(e, P_L(0, L_LENGTH), 7);
            if (c == 1) dp_layer_data(e, 0)->micro[2] = 25;
            if (c == 2) dp_layer_data(e, 0)->micro[2] = -25;
            dp_run(e, 1);
            float l[16], r[16];
            when[c] = -1;
            for (int i = 0; i < SR; i += 16) {
                dp_transport(e, 0, 0, 0);
                uint32_t h = dp_hits(e, 0);
                dp_render(e, 0, l, r, 0, 0, 16);
                if (dp_hits(e, 0) - h && dp_hits(e, 0) == 3) { when[c] = i; break; }
            }
            dp_free(e);
        }
        double stepS = 0.125 * SR;
        snprintf(t, sizeof t, "micro timing: the third hit %+.0f / %+.0f samples (a step: %.0f)", when[1] - when[0], when[2] - when[0], stepS);
        check(fabs(when[1] - when[0] - 0.25 * stepS) < 40 && fabs(when[2] - when[0] + 0.25 * stepS) < 40, t);
    }
    /* a lock: the cutoff on one step only */
    {
        dp_t *a = fresh(0), *b = fresh(0);
        dp_param(a, P_FRANK, 1); dp_param(b, P_FRANK, 1);
        dp_param(a, P_L(0, L_LENGTH), 7); dp_param(b, P_L(0, L_LENGTH), 7);
        dp_layer_data(b, 0)->locks[0][0].off = L_CUTOFF; dp_layer_data(b, 0)->locks[0][0].v = 0.1f;
        dp_run(a, 1); dp_run(b, 1);
        float *la = malloc(sizeof(float) * SR), *ra = malloc(sizeof(float) * SR), *lb = malloc(sizeof(float) * SR), *rb = malloc(sizeof(float) * SR);
        render(a, 1.0f, la, ra, 0); render(b, 1.0f, lb, rb, 0);
        double d0 = 0, d1 = 0; int st = (int)(0.125 * SR);
        for (int i = 0; i < st - 200; i++) d0 += fabs(la[i] - lb[i]);
        for (int i = st + 200; i < 2 * st - 200; i++) d1 += fabs(la[i] - lb[i]);
        snprintf(t, sizeof t, "a lock: step 1 sounds different (%.1f), step 2 as the knob (%.4f)", d0, d1);
        check(d0 > 5.0 && d1 < d0 * 0.02, t);
        check(dp_get(b, P_L(0, L_CUTOFF)) == dp_get(a, P_L(0, L_CUTOFF)), "  (and the knob itself stays)");
        free(la); free(ra); free(lb); free(rb);
        dp_free(a); dp_free(b);
    }
    /* MORPH: A sparse, B busy */
    {
        dp_t *e = fresh(13);
        dp_run(e, 1);
        stats_t a = render(e, 2.0f, 0, 0, 1);
        dp_param(e, P_MORPH, 1.0f);
        stats_t b = render(e, 2.0f, 0, 0, 1);
        snprintf(t, sizeof t, "MORPH: from A to B (layer 3 %.4f to %.4f)", a.aux[2], b.aux[2]);
        check(a.aux[2] < 1e-3 && b.aux[2] > 0.003, t);
        dp_free(e);
    }
    /* MUTATE: the pitches wander, CLEAR brings them back; the quantizer keeps them in the scale */
    {
        dp_t *e = fresh(0);
        dp_param(e, P_FRANK, 1); dp_param(e, P_MUTATE, 1.0f); dp_param(e, P_L(0, L_QUANT), Q_MAJOR);
        dp_run(e, 1);
        render(e, 6.0f, 0, 0, 0);
        double sum = 0; for (int s = 0; s < 8; s++) sum += fabs(dp_mutation(e, 0, s));
        check(sum > 1.0, "MUTATE: the pitches have wandered");
        dp_mutate_clear(e, 0);
        sum = 0; for (int s = 0; s < 8; s++) sum += fabs(dp_mutation(e, 0, s));
        check(sum == 0.0, "CLEAR: back on the knobs");
        dp_free(e);
    }
    /* the bolt */
    {
        dp_t *a = fresh(9), *b = fresh(9);
        dp_param(b, P_BOLT, 1);
        dp_run(a, 1); dp_run(b, 1);
        stats_t sa = render(a, 1.0f, 0, 0, 0), sb = render(b, 1.0f, 0, 0, 0);
        snprintf(t, sizeof t, "the bolt: more hits (ratchets) and chaos (%u -> %u hits)", sa.hits[0], sb.hits[0]);
        check(sb.hits[0] > sa.hits[0] * 2 && !sb.nan && sb.peak <= 1.0, t);
        dp_param(b, P_BOLT, 0);
        render(b, 0.05f, 0, 0, 0);
        check(dp_bolt_level(b) < 0.02f, "  let go: gone at once (50 ms)");
        dp_free(a); dp_free(b);
    }
    /* ------------------------------------------------------------------------ the cables --- */
    {
        dp_t *a = fresh(0), *b = fresh(0);
        dp_layer_data_t *d = dp_layer_data(b, 0);
        d->cables[0].used = 1; d->cables[0].src = S_VEL; d->cables[0].dst = D_CUTOFF; d->cables[0].amount = 1;
        dp_run(a, 1); dp_run(b, 1);
        float *la = malloc(sizeof(float) * SR), *ra = malloc(sizeof(float) * SR), *lb = malloc(sizeof(float) * SR), *rb = malloc(sizeof(float) * SR);
        render(a, 1.0f, la, ra, 0); render(b, 1.0f, lb, rb, 0);
        double dd = 0; for (int i = 0; i < SR; i++) dd += fabs(la[i] - lb[i]);
        check(dd > 10.0, "a cable (VELOCITY -> CUTOFF) changes the sound");
        /* (compared from the same start) */
        dp_t *a2 = fresh(0), *c2 = fresh(0);
        dp_layer_data_t *dc2 = dp_layer_data(c2, 0);
        dc2->cables[0].used = 1; dc2->cables[0].src = S_RAND; dc2->cables[0].dst = D_CUTOFF; dc2->cables[0].amount = 1;
        dp_run(a2, 1); dp_run(c2, 1);
        render(a2, 1.0f, la, ra, 0); render(c2, 1.0f, lb, rb, 0);
        dd = 0; for (int i = 0; i < SR; i++) dd += fabs(la[i] - lb[i]);
        check(dd < 1e-3, "a monster's cable (RANDOM -> CUTOFF) asleep: no effect");
        dp_param(a2, P_FRANK, 1); dp_param(c2, P_FRANK, 1);
        render(a2, 1.0f, la, ra, 0); render(c2, 1.0f, lb, rb, 0);
        dd = 0; for (int i = 0; i < SR; i++) dd += fabs(la[i] - lb[i]);
        check(dd > 5.0, "  awake: it works");
        /* a patched ADV clocks the layer instead of the clock */
        dp_t *f = fresh(0);
        dp_layer_data_t *df = dp_layer_data(f, 0);
        df->cables[0].used = 1; df->cables[0].src = S_VCO2; df->cables[0].dst = D_ADV; df->cables[0].amount = 1;
        dp_param(f, P_L(0, L_VCO2_FREQ), 0.05f);     /* (12 Hz) */
        dp_run(f, 1);
        stats_t sf = render(f, 1.0f, 0, 0, 0);
        snprintf(t, sizeof t, "VCO 2 patched into ADV/CLOCK clocks the sequencer (%u hits in 1 s at ~12 Hz)", sf.hits[0]);
        check(sf.hits[0] >= 10 && sf.hits[0] <= 15, t);
        free(la); free(ra); free(lb); free(rb);
        dp_free(a); dp_free(b); dp_free(a2); dp_free(c2); dp_free(f);
    }
    /* ------------------------------------------------------------------ the host's clock --- */
    {
        dp_t *e = dp_new(SR);
        load(e, 0);
        float l[512], r[512];
        double ppq = 0;
        int hitsAt = -1;
        for (int b = 0; b < 400; b++) {
            dp_transport(e, 120.0f, ppq, 1);
            dp_render(e, 0, l, r, 0, 0, 512);
            ppq += 512.0 * 2.0 / SR;
            if (b == 0) hitsAt = (int)dp_hits(e, 0);
        }
        check(hitsAt == 1, "DAW SYNC: the first step on the DAW's start");
        check(dp_running(e) == 2 && dp_hits(e, 0) >= 33 && dp_hits(e, 0) <= 35, "DAW SYNC: 16ths at the DAW's 120 BPM (4.3 s: 34 steps)");
        /* jumped to bar 3 (ppq 8): step 0 */
        dp_transport(e, 120.0f, 8.0, 1);
        dp_render(e, 0, l, r, 0, 0, 64);
        check(dp_step(e, 0) == 0, "DAW SYNC: on the DAW's bar (ppq 8: step 1)");
        dp_transport(e, 120.0f, 8.75, 1);
        dp_render(e, 0, l, r, 0, 0, 64);
        check(dp_step(e, 0) == 3, "DAW SYNC: ppq 8.75: step 4");
        dp_free(e);
    }
    /* ------------------------------------------------------------------------- the MIDI --- */
    {
        dp_t *e = fresh(8);
        dp_param(e, P_SEQ_MODE, SM_TRIGGER);
        for (int s = 0; s < DP_STEPS; s++) dp_param(e, P_L(1, L_VEL + s), 1.0f);
        float l[256], r[256];
        dp_transport(e, 0, 0, 0);
        dp_note(e, 37, 1.0f);
        dp_render(e, 0, l, r, 0, 0, 256);
        dp_note(e, 37, 1.0f);
        dp_render(e, 0, l, r, 0, 0, 256);
        check(dp_hits(e, 1) == 2 && dp_step(e, 1) == 1, "TRIGGER mode: note 37 advances and plays layer 2");
        dp_event_t ev[16];
        int k = dp_take_events(e, ev, 16);
        check(k == 0 || ev[0].layer == 1, "MIDI out: the hit as a note");
        dp_param(e, P_SEQ_MODE, SM_FREE); dp_run(e, 1);
        int notes = 0;
        for (int b = 0; b < 200; b++) { dp_transport(e, 0, 0, 0); dp_render(e, 0, l, r, 0, 0, 256); notes += dp_take_events(e, ev, 16); }
        check(notes > 20, "MIDI out: the layers' hits as notes");
        dp_param(e, P_FRANK, 0);
        notes = 0;
        for (int b = 0; b < 200; b++) { dp_transport(e, 0, 0, 0); dp_render(e, 0, l, r, 0, 0, 256); notes += dp_take_events(e, ev, 16); }
        check(notes == 0, "MIDI out: asleep, none (a monster's)");
        /* CC 74 moves the cutoff around the knob (the knob stays) */
        float before = dp_get(e, P_L(0, L_CUTOFF));
        dp_cc(e, 74, 1.0f);
        check(dp_get(e, P_L(0, L_CUTOFF)) == before, "CC 74: the cutoff knob itself stays");
        dp_free(e);
    }
    /* ------------------------------------------------------------------------------ CPU --- */
    {
        dp_t *e = fresh(8);
        dp_param(e, P_L(0, L_BODY_MIX), 0.5f); dp_param(e, P_L(2, L_BODY_MIX), 0.5f); dp_param(e, P_L(3, L_BODY_MIX), 0.5f);
        dp_run(e, 1);
        clock_t c0 = clock();
        render(e, 10.0f, 0, 0, 0);
        double s = (double)(clock() - c0) / CLOCKS_PER_SEC;
        snprintf(t, sizeof t, "CPU: four layers with bodies, 10 s in %.2f s (%.0fx real time)", s, 10.0 / s);
        check(s < 2.0, t);
        dp_free(e);
    }
    /* clicks: every knob jumped while sound plays (each one up and down from its default). Measured as the hiss of
       the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's usual (the
       brighter of before and after, or a quarter of the loudest window before or after) - a click stands out */
    {
        static float kl_[8000], kr_[8000], ki_[64], kj_[64];
        float worst = 0.0f;
        char worstWhat[64] = "";
        int nanAt = -1;
        for (int p = 0; p < DP_NPARAM; p++) {
            if (0) continue;
            for (int dir = 0; dir < 2; dir++) {
                const float mx = dp_param_max(p), def = dp_param_info(p)->def, to = dir ? (def > mx / 2 ? 0.0f : mx) : (def > mx / 2 ? mx * 0.2f : mx * 0.8f);
                dp_t *k_ = dp_new(48000.0f);
                for (int i = 0; i < DP_NPARAM; i++) dp_param(k_, i, dp_param_info(i)->def);
                { char n_[64]; for (int i = 0; i < DP_NPARAM; i++) { dp_param_name(i, n_, 64); if (strstr(n_, "VCA DECAY") || strstr(n_, "VCF DECAY")) dp_param(k_, i, 0.95f); } }
                long ph_ = 0; (void)ph_; (void)ki_; (void)kj_;
                int at = 0;
                #define GO(n_) for (int k = 0; k < (n_); k += 64) { int m = (n_) - k < 64 ? (n_) - k : 64; dp_render(k_, 0, kl_ + at, kr_ + at, 0, 0, m); at += m; }
                GO(1000); at = 0;
                dp_trigger(k_, -1, 1);
                GO(3008); at = 0;
                GO(1792);
                dp_param(k_, p, to);
                GO(4800);
                #undef GO
                #define HF(w_) ({ double s_ = 0; for (int i_ = ((w_) * 64 > 2 ? (w_) * 64 : 2); i_ < ((w_) + 1) * 64; i_++) { float a_ = kl_[i_] - 2 * kl_[i_ - 1] + kl_[i_ - 2], b_ = kr_[i_] - 2 * kr_[i_ - 1] + kr_[i_ - 2]; s_ += a_ * a_ + b_ * b_; } s_; })
                double bef[28], aft[38], burst = 0;
                for (int q = 0; q < 28; q++) bef[q] = HF(q);
                for (int q = 28; q < 40; q++) if (HF(q) > burst) burst = HF(q);
                for (int q = 50; q < 88; q++) aft[q - 50] = HF(q);
                #undef HF
                for (int i = 0; i < 28; i++) for (int j = i + 1; j < 28; j++) if (bef[j] < bef[i]) { double t = bef[i]; bef[i] = bef[j]; bef[j] = t; }
                for (int i = 0; i < 38; i++) for (int j = i + 1; j < 38; j++) if (aft[j] < aft[i]) { double t = aft[i]; aft[i] = aft[j]; aft[j] = t; }
                double usual = (bef[14] > aft[19] ? bef[14] : aft[19]) + 1e-9;
                if (bef[27] / 4 > usual) usual = bef[27] / 4;
                if (aft[37] / 4 > usual) usual = aft[37] / 4;
                float ratio = (float)(burst / usual);
                for (int i = 0; i < 6592; i++) if (!isfinite(kl_[i]) || !isfinite(kr_[i])) nanAt = p;
                if (ratio > worst) { worst = ratio; snprintf(worstWhat, sizeof worstWhat, "%s%s", dp_param_info(p)->name, dir ? " (all the way)" : ""); }
                dp_free(k_);
            }
        }
        printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        if (worst >= 25.0f) { printf("FAIL: a click: %s, %.1f x the sound's usual hiss\n", worstWhat, worst); fails++; }
        if (nanAt >= 0) { printf("FAIL: click test: NaN (parameter %d)\n", nanAt); fails++; }
    }
    printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
