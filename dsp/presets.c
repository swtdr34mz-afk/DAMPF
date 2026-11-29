/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* The factory presets: eight for the classic (the monster asleep), eight for the monster. Each starts from the
 * defaults and sets what makes it. The knobs' units: VCO FREQ 8 Hz * 2^(10.5 v) (55 Hz .265, 110 .36, 220 .455,
 * 440 .55), the decays 4 ms * 2^(11 v) (30 ms .264, 120 ms .446, 250 ms .54, 500 ms .63, 1 s .725), CUTOFF
 * 20 Hz * 2^(9.8 v) (200 Hz .34, 1 kHz .576, 5 kHz .813), a step's PITCH -1..1 = -12..+12 semitones. */
#include "presets.h"
#include "params.h"
#include <string.h>

const dp_preset_t DP_PRESETS[] = {
    { "DAMPFHAMMER", "classic kick", 0 },     { "KESSELPAUKE", "classic toms", 0 },
    { "FUNKENFLUG", "classic metal", 0 },     { "ACID KOLBEN", "classic acid", 0 },
    { "MOTORBLOCK", "classic sync", 0 },      { "SCHMIEDE", "classic kick/noise", 0 },
    { "NEBELHORN", "classic drone", 0 },      { "TROMMELFELL", "classic snare", 0 },
    { "VIER HERZEN", "monster kit", 1 },      { "BLITZABLEITER", "monster fold", 1 },
    { "LABOR 23", "monster mutate", 1 },      { "GRABESRUHE", "monster dark", 1 },
    { "ELEKTRODE", "monster polymeter", 1 },  { "AUFERSTEHUNG", "monster morph", 1 },
    { "KNOCHENSAEGE", "monster ratchet", 1 }, { "DACHBODENFUND", "monster age", 1 },
};
const int DP_NPRESETS = (int)(sizeof DP_PRESETS / sizeof DP_PRESETS[0]);

int dp_preset_keeps(int p)
{
    return p == P_TEMPO || p == P_SEQ_MODE || p == P_CLOCK_DIV || p == P_VOLUME || p == P_MIDI_OUT || p == P_LAYER_SEL
        || p == P_BOLT || p == P_EXT;
}

/* ------------------------------------------------------------------------------------ helpers --- */
static float *V;
static dp_layer_data_t *D;
static void set(int l, int off, float x) { V[P_L(l, off)] = x; }
static void pitches(int l, const float *p, int n) { for (int s = 0; s < n; s++) V[P_L(l, L_PITCH + s)] = p[s]; }
static void vels(int l, const float *p, int n) { for (int s = 0; s < n; s++) V[P_L(l, L_VEL + s)] = p[s]; }
static void len(int l, int n) { V[P_L(l, L_LENGTH)] = (float)(n - 1); }
static void cable(int l, int src, int dst, float amount, float slew, int fn)
{
    for (int c = 0; c < DP_CABLES; c++)
        if (!D[l].cables[c].used) {
            dp_cable_t *k = &D[l].cables[c];
            k->used = 1; k->src = (uint8_t)src; k->dst = (uint8_t)dst; k->amount = amount; k->slew = slew; k->fn = (uint8_t)fn;
            k->colour = (uint8_t)((c * 3 + l) % 6);
            return;
        }
}
static void lock(int l, int st, int off, float v)
{
    for (int k = 0; k < DP_LOCKS; k++)
        if (D[l].locks[st][k].off < 0) { D[l].locks[st][k].off = (int16_t)off; D[l].locks[st][k].v = v; return; }
}
/* B for MORPH: the knobs' values, then what differs */
static void storeB(int l)
{
    for (int s = 0; s < DP_STEPS; s++) { D[l].bPitch[s] = V[P_L(l, L_PITCH + s)]; D[l].bVel[s] = V[P_L(l, L_VEL + s)]; D[l].bProb[s] = D[l].prob[s]; }
}
/* a 16-step drum line: 'X' loud, 'x' soft, '.' silent */
static void line(int l, const char *t)
{
    for (int s = 0; t[s] && s < DP_STEPS; s++) V[P_L(l, L_VEL + s)] = t[s] == 'X' ? 1.0f : t[s] == 'x' ? 0.55f : t[s] == 'o' ? 0.3f : 0.0f;
}

/* the kick, the snare, the hats, a bass: voices the monster's presets share */
static void kick(int l)
{
    set(l, L_VCO1_FREQ, 0.235f); set(l, L_VCO1_WAVE, W_TRI); set(l, L_VCO1_EG, 0.55f); set(l, L_VCO_DECAY, 0.33f);
    set(l, L_VCO1_LEVEL, 0.95f); set(l, L_VCO2_LEVEL, 0.0f); set(l, L_NOISE_LEVEL, 0.04f);
    set(l, L_CUTOFF, 0.576f); set(l, L_RES, 0.1f); set(l, L_VCF_EG, 0.3f); set(l, L_VCF_DECAY, 0.3f);
    set(l, L_VCA_DECAY, 0.565f); set(l, L_SEQ_PITCH, SPM_OFF); set(l, L_DRIVE, 0.3f);
}
static void snare(int l)
{
    set(l, L_VCO1_FREQ, 0.45f); set(l, L_VCO1_EG, 0.25f); set(l, L_VCO_DECAY, 0.28f); set(l, L_VCO1_LEVEL, 0.55f);
    set(l, L_VCO2_FREQ, 0.52f); set(l, L_VCO2_WAVE, W_TRI); set(l, L_VCO2_LEVEL, 0.3f); set(l, L_VCO2_EG, 0.2f);
    set(l, L_NOISE_LEVEL, 0.85f); set(l, L_CUTOFF, 0.74f); set(l, L_RES, 0.15f); set(l, L_VCF_EG, 0.2f); set(l, L_VCF_DECAY, 0.36f);
    set(l, L_VCA_DECAY, 0.43f); set(l, L_SEQ_PITCH, SPM_OFF); set(l, L_DRIVE, 0.35f);
}
static void hats(int l)
{
    set(l, L_VCO1_FREQ, 0.74f); set(l, L_VCO1_WAVE, W_SQUARE); set(l, L_VCO1_LEVEL, 0.35f); set(l, L_VCO1_EG, 0.0f);
    set(l, L_VCO2_FREQ, 0.795f); set(l, L_VCO2_WAVE, W_SQUARE); set(l, L_VCO2_LEVEL, 0.35f); set(l, L_FM, 0.38f); set(l, L_VCO2_EG, 0.0f);
    set(l, L_NOISE_LEVEL, 0.6f); set(l, L_CUTOFF, 0.75f); set(l, L_VCF_MODE, VM_HP); set(l, L_FMORPH, 1.0f); set(l, L_RES, 0.3f);
    set(l, L_VCF_EG, 0.1f); set(l, L_VCF_DECAY, 0.2f); set(l, L_VCA_DECAY, 0.27f); set(l, L_SEQ_PITCH, SPM_OFF); set(l, L_LEVEL, 0.55f);
}
static void bass(int l)
{
    set(l, L_VCO1_FREQ, 0.27f); set(l, L_VCO1_WAVE, W_SQUARE); set(l, L_VCO1_EG, 0.02f); set(l, L_VCO1_LEVEL, 0.7f);
    set(l, L_VCO2_FREQ, 0.271f); set(l, L_VCO2_WAVE, W_SQUARE); set(l, L_VCO2_LEVEL, 0.45f); set(l, L_VCO2_EG, 0.02f);
    set(l, L_NOISE_LEVEL, 0.0f); set(l, L_CUTOFF, 0.40f); set(l, L_RES, 0.62f); set(l, L_VCF_EG, 0.45f); set(l, L_VCF_DECAY, 0.40f);
    set(l, L_VCA_DECAY, 0.48f); set(l, L_SEQ_PITCH, SPM_BOTH); set(l, L_LEVEL, 0.65f);
}

/* ------------------------------------------------------------------------------------ presets --- */
void dp_preset(int i, float *v, dp_layer_data_t *data)
{
    V = v; D = data;
    for (int p = 0; p < DP_NPARAM; p++) v[p] = dp_param_info(p)->def;
    for (int l = 0; l < DP_LAYERS; l++) dp_layer_data_default(&data[l]);
    if (i < 0 || i >= DP_NPRESETS) return;
    v[P_FRANK] = (float)DP_PRESETS[i].monster;
    /* the layers a preset does not play stay silent; the classic's pattern is 8 steps long (woken, it stays so) */
    for (int l = 1; l < DP_LAYERS; l++) for (int s = 0; s < DP_STEPS; s++) v[P_L(l, L_VEL + s)] = 0.0f;
    if (!DP_PRESETS[i].monster) len(0, DP_CLASSIC_STEPS);
    switch (i) {
    case 0: {   /* DAMPFHAMMER: the kick, its pitch walking under it */
        kick(0); set(0, L_SEQ_PITCH, SPM_BOTH);
        const float p[8] = { 0.0f, 0.0f, -0.25f, 0.0f, 0.17f, 0.0f, -0.42f, 0.08f }, ve[8] = { 1.0f, 0.25f, 0.7f, 0.3f, 1.0f, 0.35f, 0.85f, 0.45f };
        pitches(0, p, 8); vels(0, ve, 8);
        break;
    }
    case 1: {   /* KESSELPAUKE: toms */
        set(0, L_VCO1_FREQ, 0.36f); set(0, L_VCO1_EG, 0.3f); set(0, L_VCO_DECAY, 0.40f); set(0, L_VCO1_LEVEL, 0.8f);
        set(0, L_VCO2_FREQ, 0.47f); set(0, L_VCO2_WAVE, W_SQUARE); set(0, L_VCO2_LEVEL, 0.22f); set(0, L_FM, 0.15f);
        set(0, L_CUTOFF, 0.58f); set(0, L_RES, 0.45f); set(0, L_VCF_EG, 0.3f); set(0, L_VCF_DECAY, 0.40f); set(0, L_VCA_DECAY, 0.50f);
        const float p[8] = { 0.5f, 0.0f, 0.25f, -0.25f, 0.5f, 0.33f, 0.0f, -0.5f }, ve[8] = { 1.0f, 0.5f, 0.8f, 0.6f, 0.9f, 0.4f, 0.75f, 0.95f };
        pitches(0, p, 8); vels(0, ve, 8);
        break;
    }
    case 2: {   /* FUNKENFLUG: metal and sparks */
        hats(0); set(0, L_LEVEL, 0.8f);
        const float ve[8] = { 1.0f, 0.3f, 0.6f, 0.3f, 0.9f, 0.3f, 0.7f, 0.5f }, p[8] = { 0, 0.2f, -0.1f, 0.3f, 0, 0.4f, -0.2f, 0.1f };
        set(0, L_SEQ_PITCH, SPM_VCO2); pitches(0, p, 8); vels(0, ve, 8);
        break;
    }
    case 3: {   /* ACID KOLBEN: a squelching line */
        bass(0); set(0, L_RES, 0.78f); set(0, L_VCF_EG, 0.6f); set(0, L_VCF_DECAY, 0.38f); set(0, L_CUTOFF, 0.34f);
        const float p[8] = { 0.0f, 0.0f, 1.0f, 0.0f, 0.25f, 0.0f, 0.5833f, -1.0f }, ve[8] = { 1.0f, 0.6f, 0.9f, 0.5f, 1.0f, 0.4f, 0.85f, 0.7f };
        pitches(0, p, 8); vels(0, ve, 8);
        cable(0, S_VEL, D_CUTOFF, 1.0f, 0, CF_THRU);
        break;
    }
    case 4: {   /* MOTORBLOCK: hard sync, FM, the envelope on VCO 2 */
        set(0, L_VCO1_FREQ, 0.30f); set(0, L_VCO1_WAVE, W_SQUARE); set(0, L_VCO1_EG, 0.1f); set(0, L_VCO1_LEVEL, 0.3f);
        set(0, L_VCO2_FREQ, 0.40f); set(0, L_VCO2_WAVE, W_SQUARE); set(0, L_VCO2_EG, 0.62f); set(0, L_VCO2_LEVEL, 0.8f);
        set(0, L_SYNC, 1); set(0, L_FM, 0.3f); set(0, L_VCO_DECAY, 0.40f);
        set(0, L_CUTOFF, 0.52f); set(0, L_RES, 0.35f); set(0, L_VCF_EG, 0.35f); set(0, L_VCF_DECAY, 0.42f); set(0, L_VCA_DECAY, 0.48f);
        const float p[8] = { 0, -0.5f, 0, 0.25f, 0, -0.5f, 0.5f, 0 }, ve[8] = { 1, 0.6f, 0.8f, 0.6f, 1, 0.5f, 0.9f, 0.6f };
        pitches(0, p, 8); vels(0, ve, 8);
        cable(0, S_VCA_EG, D_FM, 1.0f, 0, CF_THRU);
        break;
    }
    case 5: {   /* SCHMIEDE: kick and noise in one - the high steps get the noise */
        kick(0); set(0, L_SEQ_PITCH, SPM_BOTH); set(0, L_NOISE_LEVEL, 0.0f); set(0, L_NOISE_VCF, 0.2f);
        const float p[8] = { -0.5f, 0.6f, -0.5f, 0.6f, -0.5f, 0.6f, 0.9f, 0.6f }, ve[8] = { 1, 0.5f, 0.9f, 0.6f, 1, 0.5f, 0.7f, 0.55f };
        pitches(0, p, 8); vels(0, ve, 8);
        cable(0, S_PITCH, D_NOISE, 1.0f, 0, CF_THRU);
        cable(0, S_PITCH, D_CUTOFF, 1.0f, 0, CF_THRU);
        break;
    }
    case 6: {   /* NEBELHORN: slow and long, VCO 2 sweeping the filter */
        set(0, L_VCA_ATTACK, VA_SLOW); set(0, L_VCA_DECAY, 0.80f); set(0, L_VCO1_FREQ, 0.27f); set(0, L_VCO1_WAVE, W_SQUARE);
        set(0, L_VCO1_EG, 0.0f); set(0, L_VCO2_FREQ, 0.276f); set(0, L_VCO2_LEVEL, 0.6f); set(0, L_VCO2_EG, -0.04f);
        set(0, L_CUTOFF, 0.40f); set(0, L_RES, 0.6f); set(0, L_VCF_EG, 0.25f); set(0, L_VCF_DECAY, 0.78f); set(0, L_NOISE_LEVEL, 0.05f);
        const float p[8] = { 0, 0, -0.4167f, 0, 0.25f, 0, -0.1667f, 0 }, ve[8] = { 1, 0, 0.6f, 0, 0.9f, 0, 0.7f, 0 };
        pitches(0, p, 8); vels(0, ve, 8);
        cable(0, S_VCO2, D_CUTOFF, 1.0f, 0, CF_THRU);
        break;
    }
    case 7: {   /* TROMMELFELL: a snare */
        snare(0); set(0, L_SEQ_PITCH, SPM_BOTH);
        const float p[8] = { 0, -0.1f, 0.1f, 0, 0, 0.2f, -0.2f, 0.05f }, ve[8] = { 0.3f, 0.2f, 1.0f, 0.25f, 0.35f, 0.2f, 1.0f, 0.5f };
        pitches(0, p, 8); vels(0, ve, 8);
        break;
    }
    case 8: {   /* VIER HERZEN: the monster's kit - kick, snare, hats with ratchets and chances, a bass in 12 */
        kick(0); snare(1); hats(2); bass(3);
        for (int l = 0; l < 4; l++) len(l, 16);
        line(0, "X...X...X...X..x"); line(1, "....X.......X..o"); line(2, "x.X.x.X.x.X.x.XX");
        for (int s = 0; s < 16; s++) { D[2].prob[s] = s % 2 ? 70 : 100; }
        D[2].ratchet[14] = 2; D[2].ratchet[15] = 3; D[1].micro[15] = 18;
        len(3, 12); set(3, L_QUANT, Q_MINOR);
        { const float p[12] = { 0, 0, 0.5833f, 0, -0.1667f, 0, 0.25f, 0, 0, 0.5833f, 0.25f, -0.1667f };
          pitches(3, p, 12); line(3, "X.xX.xX.Xx.x"); }
        set(0, L_PAN, 0.0f); set(1, L_PAN, 0.05f); set(2, L_PAN, -0.3f); set(3, L_PAN, 0.15f);
        set(1, L_BODY_MIX, 0.25f); set(1, L_BODY_TUNE, 0.42f); set(1, L_BODY_DECAY, 0.25f);
        break;
    }
    case 9: {   /* BLITZABLEITER: folded, through-zero, a plate */
        set(0, L_VCO1_FREQ, 0.34f); set(0, L_VCO1_EG, 0.45f); set(0, L_VCO_DECAY, 0.38f); set(0, L_VCO1_LEVEL, 0.8f);
        set(0, L_VCO2_FREQ, 0.47f); set(0, L_VCO2_LEVEL, 0.4f); set(0, L_FM, 0.45f); set(0, L_TZFM, 1);
        set(0, L_FOLD, 0.45f); set(0, L_CUTOFF, 0.66f); set(0, L_RES, 0.3f); set(0, L_VCF_EG, 0.3f); set(0, L_VCF_DECAY, 0.4f);
        set(0, L_VCA_DECAY, 0.52f); set(0, L_BODY_TYPE, BODY_PLATE); set(0, L_BODY_MIX, 0.45f); set(0, L_BODY_TUNE, 0.5f); set(0, L_BODY_DECAY, 0.5f);
        len(0, 16); line(0, "X.xX..x.X.x..Xx.");
        { const float p[16] = { 0, 0, 0.5f, -0.25f, 0, 0, 0.33f, 0, 0, 0, -0.5f, 0, 0, 0.75f, 0.25f, 0 }; pitches(0, p, 16); }
        cable(0, S_VCF_EG, D_FOLD, 0.6f, 0, CF_THRU);
        kick(1); len(1, 16); line(1, "X.......X.......");
        break;
    }
    case 10: {  /* LABOR 23: the pitches wander (MUTATE), a phrygian bell, EG 3 looping over the cutoff */
        v[P_MUTATE] = 0.35f;
        set(0, L_VCO1_FREQ, 0.45f); set(0, L_VCO1_EG, 0.08f); set(0, L_VCO2_FREQ, 0.555f); set(0, L_VCO2_LEVEL, 0.4f);
        set(0, L_FM, 0.2f); set(0, L_CUTOFF, 0.55f); set(0, L_RES, 0.5f); set(0, L_VCF_EG, 0.3f); set(0, L_VCA_DECAY, 0.5f);
        set(0, L_QUANT, Q_PHRYG); set(0, L_BODY_TYPE, BODY_BELL); set(0, L_BODY_MIX, 0.4f); set(0, L_BODY_TUNE, 0.55f);
        set(0, L_LOOP, LOOP_EG3); set(0, L_EG3_ATTACK, 0.45f); set(0, L_EG3_DECAY, 0.62f);
        len(0, 16); line(0, "X.x.Xx.xX.x.XxX.");
        cable(0, S_EG3, D_CUTOFF, 0.4f, 0.2f, CF_THRU);
        kick(1); len(1, 16); line(1, "X..x..X...X..x..");
        hats(2); len(2, 16); line(2, "..x...x...x...xX");
        break;
    }
    case 11: {  /* GRABESRUHE: deep and slow, a tube, old */
        v[P_AGE] = 0.75f;
        set(0, L_VCO1_FREQ, 0.20f); set(0, L_VCO1_EG, 0.35f); set(0, L_VCO_DECAY, 0.5f); set(0, L_VCA_DECAY, 0.72f);
        set(0, L_CUTOFF, 0.42f); set(0, L_RES, 0.55f); set(0, L_VCF_EG, 0.35f); set(0, L_VCF_DECAY, 0.6f);
        set(0, L_BODY_TYPE, BODY_TUBE); set(0, L_BODY_MIX, 0.5f); set(0, L_BODY_TUNE, 0.25f); set(0, L_BODY_DECAY, 0.7f);
        set(0, L_CURVE, 0.75f); len(0, 16); line(0, "X.......x.....o.");
        snare(1); set(1, L_BODY_TYPE, BODY_MEMBRANE); set(1, L_BODY_MIX, 0.6f); set(1, L_BODY_DECAY, 0.6f); set(1, L_VCA_DECAY, 0.55f);
        len(1, 16); line(1, "........X.......");
        break;
    }
    case 12: {  /* ELEKTRODE: polymeter 16 / 7 / 5 / 11, micro timing, cutoff locks */
        kick(0); len(0, 16); line(0, "X...X...X...X...");
        hats(1); len(1, 7); line(1, "xXxxXxo");
        snare(2); len(2, 5); line(2, "..X.x"); set(2, L_LEVEL, 0.55f);
        bass(3); len(3, 11); set(3, L_QUANT, Q_PENTA);
        { const float p[11] = { 0, 0.25f, 0, 0.5833f, 0, 0.4167f, 0.25f, 0, -0.1667f, 0, 0.5f }; pitches(3, p, 11); line(3, "XxX.xXx.Xxx"); }
        for (int s = 1; s < 7; s += 2) D[1].micro[s] = 22;
        lock(3, 3, L_CUTOFF, 0.62f); lock(3, 7, L_CUTOFF, 0.3f); lock(3, 10, L_RES, 0.9f);
        set(1, L_PAN, -0.4f); set(2, L_PAN, 0.35f);
        break;
    }
    case 13: {  /* AUFERSTEHUNG: MORPH from a sparse A to a busy B */
        kick(0); len(0, 16); line(0, "X.......X.......");
        bass(1); len(1, 16); set(1, L_QUANT, Q_MINOR); line(1, "X.......X.......");
        snare(2); len(2, 16); line(2, "................");
        for (int l = 0; l < 3; l++) storeB(l);
        { const char *b0 = "X..xX..xX.x.X..x", *b1 = "XxXxX.xXxXx.XxXx", *b2 = "....X.......X.xo";
          const char *bs[3] = { b0, b1, b2 };
          for (int l = 0; l < 3; l++) for (int s = 0; s < 16; s++) D[l].bVel[s] = bs[l][s] == 'X' ? 1.0f : bs[l][s] == 'x' ? 0.55f : bs[l][s] == 'o' ? 0.3f : 0.0f; }
        { const float bp[16] = { 0, 0.5833f, 0, 0.25f, 0, 0.5f, 0, 1.0f, 0, 0.5833f, 0, 0.25f, 0.4167f, 0, -0.1667f, 0 };
          for (int s = 0; s < 16; s++) D[1].bPitch[s] = bp[s]; }
        break;
    }
    case 14: {  /* KNOCHENSAEGE: ratchets, a fold, a comparator cable gating the noise */
        set(0, L_VCO1_FREQ, 0.5f); set(0, L_VCO1_WAVE, W_SQUARE); set(0, L_VCO1_EG, 0.2f); set(0, L_VCO2_FREQ, 0.62f);
        set(0, L_VCO2_LEVEL, 0.5f); set(0, L_FM, 0.6f); set(0, L_FOLD, 0.3f); set(0, L_NOISE_LEVEL, 0.3f);
        set(0, L_CUTOFF, 0.7f); set(0, L_RES, 0.4f); set(0, L_VCF_EG, 0.2f); set(0, L_VCA_DECAY, 0.3f); set(0, L_VCO_DECAY, 0.25f);
        len(0, 16); line(0, "XxxXxXxxXxxXxXXx");
        for (int s = 0; s < 16; s++) { D[0].ratchet[s] = (uint8_t)(s % 4 == 3 ? 4 : s % 3 == 1 ? 2 : 1); D[0].prob[s] = (uint8_t)(s % 2 ? 75 : 100); }
        cable(0, S_RAND, D_NOISE, 0.8f, 0, CF_COMP);
        cable(0, S_RAND, D_VCO2, 0.25f, 0, CF_SH);
        kick(1); len(1, 16); line(1, "X.....X...X.....");
        break;
    }
    case 15: {  /* DACHBODENFUND: an old one from the attic - drift, hum, tolerances */
        v[P_AGE] = 1.0f;
        kick(0); set(0, L_SEQ_PITCH, SPM_BOTH); len(0, 16); line(0, "X..xX.x.X..xX.xo");
        { const float p[16] = { 0, 0, -0.25f, 0, 0.17f, 0, -0.42f, 0.08f, 0, 0, -0.25f, 0, 0.33f, 0, -0.5f, 0 }; pitches(0, p, 16); }
        hats(1); len(1, 16); line(1, "..x...x...x...x."); set(1, L_CURVE, 0.2f);
        set(0, L_BODY_TYPE, BODY_MEMBRANE); set(0, L_BODY_MIX, 0.2f); set(0, L_BODY_TUNE, 0.3f);
        break;
    }
    default: break;
    }
    /* the monster's presets: four voices into one out - a little lower each */
    if (DP_PRESETS[i].monster) for (int l = 0; l < DP_LAYERS; l++) V[P_L(l, L_LEVEL)] *= 0.78f;
    /* B: where a preset did not make its own, the knobs */
    if (i != 13) for (int l = 0; l < DP_LAYERS; l++) storeB(l);
}
