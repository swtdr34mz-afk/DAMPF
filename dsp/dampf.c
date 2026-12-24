/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* The engine: four layers (a voice and its sequencer each; asleep only the first plays, as the classic), the clock,
 * the patchbay, the monster. */
#include "dampf.h"
#include "params.h"
#include <math.h>
#include "swtd_out.h"
#include <stdlib.h>
#include <string.h>

#define PI_F 3.14159265f
#define NMODES 6
#define MAXEV 32
#define MAXOUT 256

static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float ftanh(float x)
{
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
static inline uint32_t xs(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x ? x : 0x1234567u; }
static inline float rnd01(uint32_t *s) { return (float)(xs(s) >> 8) / 16777216.0f; }
static inline float rndbi(uint32_t *s) { return rnd01(s) * 2.0f - 1.0f; }
static inline float blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

/* ------------------------------------------------------------------------------ an envelope --- */
enum { EG_IDLE, EG_ATTACK, EG_DECAY };
typedef struct { float ph, out, start; int stage; } env_t;
static void env_trigger(env_t *e) { e->start = e->out; e->ph = 0; e->stage = EG_ATTACK; }
/* aRate, dRate: phase per sample; k: the decay's curve (1 linear, higher: punchier) */
static inline float env_tick(env_t *e, float aRate, float dRate, float k, int loop)
{
    if (e->stage == EG_ATTACK) {
        e->ph += aRate;
        if (e->ph >= 1.0f) { e->stage = EG_DECAY; e->ph = 0; e->out = 1.0f; }
        else e->out = e->start + (1.0f - e->start) * e->ph;
    } else if (e->stage == EG_DECAY) {
        e->ph += dRate;
        if (e->ph >= 1.0f) {
            if (loop) { e->stage = EG_ATTACK; e->ph = 0; e->start = 0; e->out = 0; }
            else { e->stage = EG_IDLE; e->out = 0; }
        } else {
            float r = 1.0f - e->ph;
            e->out = k == 1.0f ? r : powf(r, k);
        }
    }
    return e->out;
}

/* ------------------------------------------------------------------------------- the bodies --- */
static const float BODY_RATIO[BODY_COUNT][NMODES] = {
    { 1.000f, 1.593f, 2.136f, 2.296f, 2.653f, 2.918f },     /* a membrane (a drum's skin) */
    { 1.000f, 1.420f, 2.150f, 2.830f, 3.500f, 4.930f },     /* a plate */
    { 1.000f, 2.000f, 2.400f, 3.000f, 4.500f, 5.330f },     /* a bell */
    { 1.000f, 2.000f, 3.000f, 4.000f, 5.000f, 6.000f },     /* a tube */
};
static const float BODY_AMP[BODY_COUNT][NMODES] = {
    { 1.0f, 0.70f, 0.55f, 0.45f, 0.35f, 0.30f }, { 0.9f, 0.8f, 0.7f, 0.6f, 0.5f, 0.45f },
    { 1.0f, 0.8f, 0.6f, 0.5f, 0.4f, 0.3f },     { 1.0f, 0.5f, 0.35f, 0.25f, 0.2f, 0.15f },
};
static const float BODY_DEC[BODY_COUNT][NMODES] = {
    { 1.0f, 0.8f, 0.7f, 0.6f, 0.5f, 0.45f }, { 1.0f, 1.0f, 0.9f, 0.85f, 0.8f, 0.7f },
    { 1.0f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f },  { 1.0f, 0.8f, 0.7f, 0.6f, 0.5f, 0.4f },
};

static const uint16_t SCALE_MASK[Q_COUNT] = {
    0xfff, 0xfff,
    (1 << 0) | (1 << 2) | (1 << 4) | (1 << 5) | (1 << 7) | (1 << 9) | (1 << 11),
    (1 << 0) | (1 << 2) | (1 << 3) | (1 << 5) | (1 << 7) | (1 << 8) | (1 << 10),
    (1 << 0) | (1 << 3) | (1 << 5) | (1 << 7) | (1 << 10),
    (1 << 0) | (1 << 1) | (1 << 3) | (1 << 5) | (1 << 7) | (1 << 8) | (1 << 10),
    (1 << 0) | (1 << 2) | (1 << 4) | (1 << 6) | (1 << 8) | (1 << 10),
};
static float quantize(float semis, int q)
{
    if (q <= Q_OFF || q >= Q_COUNT) return semis;
    int base = (int)floorf(semis + 0.5f);
    for (int d = 0; d <= 6; d++) {
        int c[2] = { base + d, base - d };
        float best = 1e9f; int bi = 0, found = 0;
        for (int i = 0; i < 2; i++) {
            int pc = ((c[i] % 12) + 12) % 12;
            if (SCALE_MASK[q] & (1 << pc)) {
                float dist = fabsf((float)c[i] - semis);
                if (dist < best) { best = dist; bi = c[i]; found = 1; }
            }
        }
        if (found) return (float)bi;
    }
    return (float)base;
}

/* ---------------------------------------------------------------------------------- a layer --- */
typedef struct { double at; int step; float vel; int set; } ev_t;

typedef struct {
    float p[DP_LSTRIDE];                 /* its parameters */
    float v[DP_NVOICE];                  /* the voice's, with the step's locks */
    uint8_t locked[DP_NVOICE];
    /* the sequencer */
    int step, preStep;                   /* the step it is on; the step whose hits were scheduled early (micro < 0) */
    uint32_t hits;
    float mut[DP_STEPS];
    ev_t ev[MAXEV]; int nev;
    /* the voice */
    double ph1, ph2;
    float o1, o2, noise;
    env_t egVco, egVcf, egVca, eg3;
    float egTol;
    float semis, pitchCv, vel;           /* the hit's */
    int trig;                            /* the trigger out's pulse (samples left) */
    float s[4];                          /* the ladder */
    float my1[NMODES], my2[NMODES], ma1[NMODES], ma2[NMODES], mg[NMODES];
    int modeCount;                       /* (the body's coefficients: made anew every 32 samples) */
    float bodyEnergy;
    /* the patchbay */
    float src[DP_NSRC], cv[DP_NDST];
    float slewY[DP_CABLES], shY[DP_CABLES], comp[DP_CABLES];
    float lastTrigIn, lastAdvIn;
    float randV;
    /* the age: drift and tolerances */
    float drift, driftTarget, driftCount, tol2, tolCut;
    uint32_t rng;
    float meter, panL, panR;
    float dcX, dcY;                      /* (the out's DC blocker) */
    float overrideSemis; int override;
} layer_t;

struct dp_s {
    float sr;
    swtd_out_t oStage; float out_sr;     /* the output stage (swtd_out.h, as OBERBUERGERMEISTER's) */
    int outsSplit;                        /* OUTS SPLIT: a layer with its own output leaves the main mix */
    float g[DP_NGLOBAL];
    layer_t L[DP_LAYERS];
    dp_layer_data_t data[DP_LAYERS];
    dp_seq_t more[DP_SETS - 1][DP_LAYERS];
    int led, leadShift[DP_SETS], fireSet;
    /* the clock */
    double phase; long lastIdx; int runOwn, running, hostPlaying, wasPlaying;
    float hostBpm; double hostPpq;
    float bpm, tempoCv;
    int clockPulse;
    float awake, bolt, boltLfo;
    float cc74;
    uint32_t rng;
    int offline;
    int hostClock;                       /* (the DAW tells its transport: in DAW SYNC only it runs the sequence) */
    int logAll;                          /* every hit as an event (the pattern dragged out as MIDI) */
    float humPh, hiss;
    dp_event_t out[MAXOUT]; int nout, pos;
};

static int monster(const dp_t *e) { return e->g[P_FRANK] > 0.5f; }
int dp_layer_active(const dp_t *e, int l) { return l == 0 || (monster(e) && l < DP_LAYERS); }
int dp_length(const dp_t *e, int l)
{
    if (!monster(e)) return DP_CLASSIC_STEPS;
    return 1 + (int)clampf(roundf(e->L[l].p[L_LENGTH]), 0, DP_STEPS - 1);
}

void dp_layer_data_default(dp_layer_data_t *d)
{
    memset(d, 0, sizeof *d);
    for (int s = 0; s < DP_STEPS; s++) {
        d->prob[s] = 100; d->ratchet[s] = 1; d->micro[s] = 0;
        for (int k = 0; k < DP_LOCKS; k++) d->locks[s][k].off = -1;
        d->bPitch[s] = DP_STEP_PITCH.def; d->bVel[s] = DP_STEP_VEL.def; d->bProb[s] = 100;
    }
}

dp_t *dp_new(float sr)
{
    dp_t *e = (dp_t *)calloc(1, sizeof(dp_t));
    if (!e) return 0;
    e->rng = 0x0DA3F5u;
    for (int i = 0; i < DP_NGLOBAL; i++) e->g[i] = DP_GLOBALS[i].def;
    for (int l = 0; l < DP_LAYERS; l++) {
        layer_t *L = &e->L[l];
        for (int o = 0; o < DP_LSTRIDE; o++) L->p[o] = dp_param_info(P_L(l, o))->def;
        for (int o = 0; o < DP_NVOICE; o++) L->v[o] = L->p[o];
        L->step = -1; L->preStep = -1;
        L->rng = 0x9E3779B9u * (uint32_t)(l + 1) + 17u;
        L->tol2 = rndbi(&L->rng); L->tolCut = rndbi(&L->rng);
        L->egTol = 1.0f;
        L->panL = L->panR = 0.70710678f;
        dp_layer_data_default(&e->data[l]);
    }
    e->cc74 = 0.5f;
    e->lastIdx = -1000000;
    dp_set_rate(e, sr);
    return e;
}
void dp_free(dp_t *e) { free(e); }
void dp_set_rate(dp_t *e, float sr) { e->sr = sr > 1000.0f ? sr : 44100.0f; }
void dp_offline(dp_t *e, int on) { e->offline = on; }
void dp_host_clock(dp_t *e, int has) { e->hostClock = has ? 1 : 0; }
void dp_log_all(dp_t *e, int on) { e->logAll = on ? 1 : 0; }
dp_layer_data_t *dp_layer_data(dp_t *e, int l) { return l >= 0 && l < DP_LAYERS ? &e->data[l] : 0; }

void dp_param(dp_t *e, int p, float v)
{
    if (p < 0 || p >= DP_NPARAM) return;
    v = clampf(v, dp_param_min(p), dp_param_max(p));
    if (p < DP_NGLOBAL) {
        if (p == P_FRANK && (v > 0.5f) != (e->g[P_FRANK] > 0.5f) && v > 0.5f) {
            /* waking: the other layers start where the first is (their steps aligned) */
            for (int l = 1; l < DP_LAYERS; l++) { e->L[l].step = e->L[0].step; e->L[l].preStep = -1; }
        }
        e->g[p] = v;
        return;
    }
    layer_t *L = &e->L[dp_param_layer(p)];
    int o = dp_param_offset(p);
    L->p[o] = v;
    if (o < DP_NVOICE && !L->locked[o]) L->v[o] = v;
}
float dp_get(const dp_t *e, int p)
{
    if (p < 0 || p >= DP_NPARAM) return 0;
    if (p < DP_NGLOBAL) return e->g[p];
    return e->L[dp_param_layer(p)].p[dp_param_offset(p)];
}

/* ------------------------------------------------------------------------------- the MIDI out --- */
static void emit(dp_t *e, int layer, int note, float vel, float len)
{
    if (e->nout >= MAXOUT || (!e->logAll && (!monster(e) || e->g[P_MIDI_OUT] < 0.5f))) return;
    dp_event_t *o = &e->out[e->nout++];
    o->offset = e->pos; o->layer = layer; o->note = note < 0 ? 0 : note > 127 ? 127 : note;
    o->velocity = clampf(vel, 0.01f, 1.0f); o->length = len;
}
int dp_take_events(dp_t *e, dp_event_t *out, int max)
{
    int n = e->nout < max ? e->nout : max;
    memcpy(out, e->out, sizeof(dp_event_t) * (size_t)n);
    e->nout = 0;
    return n;
}

/* ------------------------------------------------------------------------------------ a hit --- */
static int cable_into(const dp_t *e, int l, int dst)
{
    const dp_layer_data_t *d = &e->data[l];
    for (int c = 0; c < DP_CABLES; c++)
        if (d->cables[c].used && d->cables[c].dst == dst && (monster(e) || (d->cables[c].src < DP_SRC_CLASSIC && dst < DP_DST_CLASSIC))) return 1;
    return 0;
}

static float step_seconds(const dp_t *e)
{
    static const float DIVQ[6] = { 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f };
    int d = (int)clampf(roundf(e->g[P_CLOCK_DIV]), 0, 5);
    float bpm = e->bpm > 1.0f ? e->bpm : 120.0f;
    return DIVQ[d] * 60.0f / bpm;
}

/* the hit itself: the step's pitch and velocity (A to B by MORPH, MUTATE's offset, the scale), its locks, the
   envelopes started; manual: not the sequencer's (no probability); vel >= 0: the velocity given */
static void fire(dp_t *e, int l, int st, float vel, int manual)
{
    layer_t *L = &e->L[l];
    const dp_seq_t *q = e->fireSet > 0 ? &e->more[e->fireSet - 1][l] : 0;
    const dp_layer_data_t *d = q ? &q->d : &e->data[l];
    const float *kp = q ? q->pitch : L->p + L_PITCH, *kv = q ? q->vel : L->p + L_VEL;
    int m = monster(e);
    st = st < 0 ? 0 : st % DP_STEPS;
    float morph = m ? clampf(e->g[P_MORPH], 0, 1) : 0.0f;
    if (m && !manual) {
        float prob = lerpf((float)d->prob[st], (float)d->bProb[st], morph);
        if (prob < 100.0f && rnd01(&e->rng) * 100.0f >= prob) return;
    }
    float pcv = lerpf(kp[st], d->bPitch[st], morph);
    float semis = dp_step_semis(pcv) + (m ? L->mut[st] : 0.0f);
    if (L->override) { semis = L->overrideSemis; L->override = 0; }
    if (m && e->bolt > 0.25f) semis += rndbi(&e->rng) * 12.0f * e->bolt;
    if (m) semis = quantize(semis, (int)roundf(L->p[L_QUANT]));
    float v = vel >= 0 ? vel : lerpf(kv[st], d->bVel[st], morph);
    if (!manual && v < 0.002f) return;                   /* (a step at velocity 0 is a rest: it does not cut the last hit) */
    /* the locks: the voice as the knobs are, then the step's own values */
    for (int o = 0; o < DP_NVOICE; o++) { L->v[o] = L->p[o]; L->locked[o] = 0; }
    if (m)
        for (int k = 0; k < DP_LOCKS; k++) {
            const dp_lock_t *lk = &d->locks[st][k];
            if (lk->off >= 0 && lk->off < DP_NVOICE) { L->v[lk->off] = clampf(lk->v, dp_param_min(P_L(l, lk->off)), dp_param_max(P_L(l, lk->off))); L->locked[lk->off] = 1; }
        }
    L->semis = semis; L->pitchCv = clampf(semis / 12.0f, -1.0f, 1.0f); L->vel = clampf(v, 0, 1);
    float age = m ? e->g[P_AGE] : 0.1f;
    L->egTol = 1.0f + rndbi(&L->rng) * 0.3f * age;
    env_trigger(&L->egVco); env_trigger(&L->egVcf); env_trigger(&L->egVca); env_trigger(&L->eg3);
    L->trig = (int)(0.005f * e->sr);
    L->randV = rndbi(&L->rng);
    for (int c = 0; c < DP_CABLES; c++) if (e->data[l].cables[c].fn == CF_SH) L->shY[c] = L->src[e->data[l].cables[c].src];
    L->hits++;
    float len = dp_decay_s(L->v[L_VCA_DECAY]) * 0.5f;
    float sl = step_seconds(e) * 0.9f;
    emit(e, l, 60 + (int)lroundf(semis), L->vel, len < sl ? len : sl);
}

static void schedule_set(dp_t *e, int l, int st, double at, float stepSamples, int set)
{
    layer_t *L = &e->L[l];
    const dp_layer_data_t *d = set > 0 ? &e->more[set - 1][l].d : &e->data[l];
    int m = monster(e);
    int r = m ? d->ratchet[st] : 1;
    if (r < 1) r = 1;
    if (r > 4) r = 4;
    if (m && e->bolt > 0.4f && r < 3) r = 3 + (e->bolt > 0.8f);
    for (int k = 0; k < r && L->nev < MAXEV; k++) {
        ev_t *v = &L->ev[L->nev++];
        v->at = at + (double)stepSamples * (double)k / (double)r;
        v->step = st;
        v->set = set;
        v->vel = k == 0 ? -1.0f : -2.0f;     /* (-2: a ratchet's: its step's velocity, a touch softer) */
    }
}

static void schedule(dp_t *e, int l, int st, double at, float stepSamples) { schedule_set(e, l, st, at, stepSamples, 0); }

/* a step on: where it lands (absolute: the clock's count; -1: the next), MUTATE at the turn, its hits */
static void step_to(dp_t *e, int l, long idx, float stepSamples)
{
    layer_t *L = &e->L[l];
    const dp_layer_data_t *d = &e->data[l];
    int len = dp_length(e, l), m = monster(e);
    int prev = L->step;
    int st = idx < 0 ? (prev + 1) % len : (int)(((idx % len) + len) % len);
    if (prev >= len) prev = -1;
    L->step = st;
    if (m && st == 0 && prev != 0 && e->g[P_MUTATE] > 0.001f) {
        float mu = e->g[P_MUTATE];
        for (int s = 0; s < len; s++)
            if (rnd01(&e->rng) < mu * 0.6f) {
                L->mut[s] = clampf(L->mut[s] + rndbi(&e->rng) * (1.0f + mu * 6.0f), -12.0f, 12.0f);
            }
    }
    if (e->led) { L->preStep = -1; return; }                   /* (the hits are the host's) */
    if (L->preStep == st) L->preStep = -1;                     /* (its hits were scheduled early) */
    else {
        float mic = m ? (float)d->micro[st] / 100.0f : 0.0f;
        schedule(e, l, st, mic > 0 ? (double)(mic * stepSamples) : 0.0, stepSamples);
    }
    int nx = (st + 1) % len;
    if (m && d->micro[nx] < 0 && stepSamples > 1.0f) {
        schedule(e, l, nx, (double)((1.0f + (float)d->micro[nx] / 100.0f) * stepSamples), stepSamples);
        L->preStep = nx;
    }
}

void dp_advance(dp_t *e, int l)
{
    for (int k = 0; k < DP_LAYERS; k++)
        if ((l < 0 || l == k) && dp_layer_active(e, k)) {
            e->L[k].preStep = -1;
            int len = dp_length(e, k);
            e->L[k].step = (e->L[k].step + 1) % len;
            fire(e, k, e->L[k].step, -1.0f, 0);
        }
}
void dp_trigger(dp_t *e, int l, float vel)
{
    for (int k = 0; k < DP_LAYERS; k++)
        if ((l < 0 || l == k) && dp_layer_active(e, k)) fire(e, k, e->L[k].step < 0 ? 0 : e->L[k].step, vel, 1);
}
void dp_outs(dp_t *e, int split) { e->outsSplit = split ? 1 : 0; }
void dp_note(dp_t *e, int note, float vel)
{
    int sm = (int)roundf(e->g[P_SEQ_MODE]);
    if (note >= 36 && note < 36 + DP_LAYERS) {
        int l = note - 36;
        if (!dp_layer_active(e, l)) return;
        if (sm == SM_TRIGGER) dp_advance(e, l);
        else dp_trigger(e, l, vel);
        return;
    }
    /* any other note: the first layer, played at that pitch (C3 = 60: the step's pitch 0) */
    e->L[0].override = 1;
    e->L[0].overrideSemis = (float)(note - 60);
    fire(e, 0, e->L[0].step < 0 ? 0 : e->L[0].step, vel, 1);
}
void dp_cc(dp_t *e, int cc, float v)
{
    if (cc == 74) e->cc74 = clampf(v, 0, 1);
    else if (cc == 120 || cc == 123) dp_all_off(e);
    else if (cc == 121) e->cc74 = 0.5f;
}
void dp_all_off(dp_t *e)
{
    for (int l = 0; l < DP_LAYERS; l++) {
        layer_t *L = &e->L[l];
        L->nev = 0;
        L->egVca.stage = EG_IDLE; L->egVca.out = 0;
        L->egVco.stage = L->egVcf.stage = L->eg3.stage = EG_IDLE;
        memset(L->s, 0, sizeof L->s);
        memset(L->my1, 0, sizeof L->my1); memset(L->my2, 0, sizeof L->my2);
    }
}
void dp_mutate_clear(dp_t *e, int l)
{
    for (int k = 0; k < DP_LAYERS; k++) if (l < 0 || l == k) memset(e->L[k].mut, 0, sizeof e->L[k].mut);
}
void dp_store_b(dp_t *e, int l)
{
    for (int k = 0; k < DP_LAYERS; k++)
        if (l < 0 || l == k)
            for (int s = 0; s < DP_STEPS; s++) {
                e->data[k].bPitch[s] = e->L[k].p[L_PITCH + s];
                e->data[k].bVel[s] = e->L[k].p[L_VEL + s];
                e->data[k].bProb[s] = e->data[k].prob[s];
            }
}

/* ---------------------------------------------------------------------------------- the clock --- */
static double divq(const dp_t *e)
{
    static const double D[6] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    return D[(int)clampf(roundf(e->g[P_CLOCK_DIV]), 0, 5)];
}

void dp_lead(dp_t *e, int on)
{
    if (on && !e->led) memset(e->leadShift, 0, sizeof e->leadShift);
    e->led = on ? 1 : 0;
}
dp_seq_t *dp_set(dp_t *e, int set, int l) { return set > 0 && set < DP_SETS && l >= 0 && l < DP_LAYERS ? &e->more[set - 1][l] : 0; }
int dp_lead_per(const dp_t *e)
{
    double r = divq(e) / 0.25;
    int per = (int)(r + 0.5);
    return per >= 1 && fabs(r - per) < 1e-6 ? per : 0;
}
int dp_lead_len(const dp_t *e)
{
    int per = dp_lead_per(e), all = 16;
    if (!per) return 0;
    for (int l = 0; l < DP_LAYERS; l++) {
        if (!dp_layer_active(e, l)) continue;
        if (cable_into(e, l, D_ADV)) return 0;          /* (its steps go by a cable, not by the clock) */
        int len = dp_length(e, l) * per, n = all;
        while (n % len) { n += all; if (n > 64) return 0; }
        all = n;
    }
    return all;
}
/* a step's velocity knob in a set */
static float lead_vel(const dp_t *e, int l, int set, int st) { return set > 0 ? e->more[set - 1][l].vel[st] : e->L[l].p[L_VEL + st]; }
int dp_host_hit(dp_t *e, int l, int set, double beats)
{
    if (l < 0 || l >= DP_LAYERS || !dp_layer_active(e, l) || set < 0 || set >= DP_SETS) return 0;
    int per = dp_lead_per(e), all = dp_lead_len(e);
    if (!per || !all) return 0;
    const int len = dp_length(e, l);
    const long k = (long)floor(beats * 4.0 + 0.06);
    int at = (int)((((k - e->leadShift[set]) % all) + all) % all), b = 0;
    for (; b < all; b += 16) {                          /* (the clip may have been moved by some bars) */
        int q = (at + b) % all;
        if (q % per == 0 && lead_vel(e, l, set, (q / per) % len) > 0.004f) { at = q; break; }
    }
    if (b >= all) return 0;
    if (b) e->leadShift[set] = (int)((((k - at) % all) + all) % all);
    const int st = (at / per) % len;
    const dp_layer_data_t *d = set > 0 ? &e->more[set - 1][l].d : &e->data[l];
    const float ss = step_seconds(e) * e->sr;
    const float mic = monster(e) && d->micro[st] > 0 ? (float)d->micro[st] / 100.0f : 0.0f;     /* (early is not possible: the note is the earliest moment) */
    schedule_set(e, l, st, (double)(mic * ss), ss, set);
    return 1;
}

void dp_transport(dp_t *e, float bpm, double ppq, int playing)
{
    e->hostBpm = bpm; e->hostPpq = ppq; e->hostPlaying = playing;
    int sm = e->led ? SM_DAW : (int)roundf(e->g[P_SEQ_MODE]);
    if (sm == SM_DAW && playing && bpm > 1.0f) {
        double target = ppq / divq(e);
        if (!e->wasPlaying || e->running != 2 || fabs(e->phase - target) > 0.25) {
            e->phase = target;
            double fr = target - floor(target);
            e->lastIdx = fr < 0.02 ? (long)floor(target) - 1 : (long)floor(target);
            if (!e->wasPlaying) for (int l = 0; l < DP_LAYERS; l++) { e->L[l].preStep = -1; e->L[l].nev = 0; }
        }
        e->running = 2;
        e->bpm = bpm;
    } else if (sm != SM_TRIGGER && e->runOwn && !(sm == SM_DAW && e->hostClock)) {   /* (DAW SYNC: a DAW with a transport that stands still stops it) */
        if (e->running != 1) { e->phase = 0; e->lastIdx = -1; for (int l = 0; l < DP_LAYERS; l++) e->L[l].preStep = -1; }
        e->running = 1;
    } else {
        e->running = 0;
    }
    e->wasPlaying = playing && sm == SM_DAW;
}
void dp_run(dp_t *e, int on) { e->runOwn = on ? 1 : 0; if (!on && e->running == 1) e->running = 0; }
int dp_running(const dp_t *e) { return e->running; }
float dp_bpm(const dp_t *e) { return e->running == 2 ? e->hostBpm : dp_tempo_bpm(e->g[P_TEMPO]) * exp2f(clampf(e->tempoCv, -2, 2)); }

int dp_step(const dp_t *e, int l) { return l >= 0 && l < DP_LAYERS ? e->L[l].step : -1; }
uint32_t dp_hits(const dp_t *e, int l) { return l >= 0 && l < DP_LAYERS ? e->L[l].hits : 0; }
float dp_mutation(const dp_t *e, int l, int s) { return l >= 0 && l < DP_LAYERS && s >= 0 && s < DP_STEPS ? e->L[l].mut[s] : 0; }
float dp_level(const dp_t *e, int l) { return l >= 0 && l < DP_LAYERS ? e->L[l].meter : 0; }
float dp_awake(const dp_t *e) { return e->awake; }
float dp_bolt_level(const dp_t *e) { return e->bolt; }

/* ---------------------------------------------------------------------------------- the voice --- */
static float curve_k(float c)
{
    /* 0: punchy (k 7), 0.5: the analogue's exponential feel (k 3.2), 1: linear */
    return c < 0.5f ? lerpf(7.0f, 3.2f, c * 2.0f) : lerpf(3.2f, 1.0f, (c - 0.5f) * 2.0f);
}

static void body_coeffs(dp_t *e, layer_t *L)
{
    int type = (int)clampf(roundf(L->v[L_BODY_TYPE]), 0, BODY_COUNT - 1);
    float base = dp_body_hz(clampf(L->v[L_BODY_TUNE], 0, 1)) * exp2f(clampf(L->semis, -24, 24) / 12.0f);
    float t60 = 0.05f * exp2f(clampf(L->v[L_BODY_DECAY], 0, 1) * 6.0f);
    for (int k = 0; k < NMODES; k++) {
        float f = base * BODY_RATIO[type][k];
        if (f > e->sr * 0.45f) { L->mg[k] = 0; L->ma1[k] = 0; L->ma2[k] = 0; continue; }
        float w = 2.0f * PI_F * f / e->sr;
        float r = expf(-6.9078f / (t60 * BODY_DEC[type][k] * e->sr));
        L->ma1[k] = 2.0f * r * cosf(w);
        L->ma2[k] = r * r;
        L->mg[k] = (1.0f - r) * 2.2f * BODY_AMP[type][k];
    }
}

static void cables(dp_t *e, int l, int m)
{
    layer_t *L = &e->L[l];
    const dp_layer_data_t *d = &e->data[l];
    memset(L->cv, 0, sizeof L->cv);
    for (int c = 0; c < DP_CABLES; c++) {
        const dp_cable_t *cb = &d->cables[c];
        if (!cb->used || cb->src >= DP_NSRC || cb->dst >= DP_NDST) continue;
        if (!m && (cb->src >= DP_SRC_CLASSIC || cb->dst >= DP_DST_CLASSIC)) continue;
        float x = L->src[cb->src];
        if (m) {
            switch (cb->fn) {
            case CF_RECT: x = fabsf(x); break;
            case CF_SH: x = L->shY[c]; break;
            case CF_COMP:
                L->comp[c] = L->comp[c] > 0.5f ? (x > -0.02f ? 1.0f : 0.0f) : (x > 0.02f ? 1.0f : 0.0f);
                x = L->comp[c];
                break;
            default: break;
            }
            if (cb->slew > 0.001f) {
                float t = cb->slew * cb->slew * 2.0f;
                float a = 1.0f - expf(-1.0f / (t * e->sr));
                L->slewY[c] += (x - L->slewY[c]) * a;
                x = L->slewY[c];
            } else L->slewY[c] = x;
            x *= clampf(cb->amount, -1.0f, 1.0f);
        }
        L->cv[cb->dst] += x;
    }
}

/* one sample of a layer: its cables (the sources as they were the sample before), the envelopes, the VCOs, the mixer,
   the filter, the VCA, the body */
static float layer_tick(dp_t *e, int l, float ext, float noiseIn, int m)
{
    layer_t *L = &e->L[l];
    const float sr = e->sr, *v = L->v;
    cables(e, l, m);
    /* patched triggers and clocks: their rising edges */
    float ti = L->cv[D_TRIG], ai = L->cv[D_ADV];
    if (ti > 0.5f && L->lastTrigIn <= 0.5f) fire(e, l, L->step < 0 ? 0 : L->step, -1.0f, 1);
    if (ai > 0.5f && L->lastAdvIn <= 0.5f && dp_layer_active(e, l)) {
        L->preStep = -1;
        L->step = (L->step + 1) % dp_length(e, l);
        fire(e, l, L->step, -1.0f, 0);
    }
    L->lastTrigIn = ti; L->lastAdvIn = ai;

    float age = m ? e->g[P_AGE] : 0.1f, bolt = m ? e->bolt : 0.0f;
    /* the drift: a slow random walk */
    if ((L->driftCount -= 1.0f) <= 0) { L->driftCount = sr * (1.5f + 2.5f * rnd01(&L->rng));   /* (slow, as OBERBUERGERMEISTER: never a jitter) */ L->driftTarget = rndbi(&L->rng); }
    L->drift += (L->driftTarget - L->drift) * (1.0f / (1.2f * sr));
    float driftSt = L->drift * (0.03f + 0.4f * age * age);

    /* the envelopes */
    float k = m ? curve_k(v[L_CURVE]) : 3.2f;
    int loop = m ? (int)roundf(L->p[L_LOOP]) : LOOP_OFF;
    float fastA = 1.0f / (0.0004f * sr);
    float tv = dp_decay_s(v[L_VCO_DECAY]) * exp2f(clampf(L->cv[D_VCO_DECAY], -1.5f, 1.5f) * 3.0f) * L->egTol;
    float tf = dp_decay_s(v[L_VCF_DECAY]) * exp2f(clampf(L->cv[D_VCF_DECAY], -1.5f, 1.5f) * 3.0f) * L->egTol;
    float ta = dp_decay_s(v[L_VCA_DECAY]) * exp2f(clampf(L->cv[D_VCA_DECAY], -1.5f, 1.5f) * 3.0f) * L->egTol;
    float aa = roundf(v[L_VCA_ATTACK]) >= VA_SLOW ? 1.0f / (0.045f * sr) : 1.0f / (0.0008f * sr);
    float egv = env_tick(&L->egVco, fastA, 1.0f / (tv * sr), k, loop == LOOP_VCO);
    float egf = env_tick(&L->egVcf, fastA, 1.0f / (tf * sr), k, loop == LOOP_VCF);
    float ega = env_tick(&L->egVca, aa, 1.0f / (ta * sr), k, loop == LOOP_VCA);
    float eg3 = 0;
    if (m) {
        float t3 = dp_decay_s(v[L_EG3_DECAY]) * exp2f(clampf(L->cv[D_EG3_DECAY], -1.5f, 1.5f) * 3.0f);
        float a3 = 0.0005f * exp2f(clampf(v[L_EG3_ATTACK], 0, 1) * 12.0f);
        eg3 = env_tick(&L->eg3, 1.0f / (a3 * sr), 1.0f / (t3 * sr), k, loop == LOOP_EG3);
    }

    /* the VCOs */
    int spm = (int)roundf(v[L_SEQ_PITCH]);
    float seq1 = spm == SPM_BOTH ? L->semis : 0.0f, seq2 = spm != SPM_OFF ? L->semis : 0.0f;
    float st1 = v[L_VCO1_EG] * egv * 48.0f + seq1 + L->cv[D_VCO1] * 24.0f + driftSt;
    float st2 = v[L_VCO2_EG] * egv * 48.0f + seq2 + L->cv[D_VCO2] * 24.0f + driftSt * 0.8f + L->tol2 * 0.15f * age;
    float f1 = dp_vco_hz(v[L_VCO1_FREQ]) * exp2f(clampf(st1, -96, 96) / 12.0f);
    float f2 = dp_vco_hz(v[L_VCO2_FREQ]) * exp2f(clampf(st2, -96, 96) / 12.0f);
    float fm = v[L_FM] + L->cv[D_FM] + bolt * 0.7f;
    fm = clampf(fm, 0, 1.5f);
    if (m && v[L_TZFM] > 0.5f) f2 = f2 + f2 * fm * 5.0f * L->o1;          /* through zero */
    else f2 *= exp2f(fm * 4.0f * L->o1);
    const float lim = sr * 0.45f;
    f1 = clampf(f1, 0.0f, lim); f2 = clampf(f2, -lim, lim);
    float dt1 = f1 / sr, dt2 = f2 / sr;
    L->ph1 += dt1;
    int wrapped = 0;
    if (L->ph1 >= 1.0) { L->ph1 -= 1.0; wrapped = 1; }
    L->ph2 += dt2;
    if (L->ph2 >= 1.0) L->ph2 -= floor(L->ph2);
    if (L->ph2 < 0.0) L->ph2 -= floor(L->ph2);
    if (wrapped && v[L_SYNC] > 0.5f) L->ph2 = L->ph1 * (double)(dt2 / (dt1 > 1e-6f ? dt1 : 1e-6f)) - floor(L->ph1 * (double)(dt2 / (dt1 > 1e-6f ? dt1 : 1e-6f)));
    float p1 = (float)L->ph1, p2 = (float)L->ph2, a1 = fabsf(dt1), a2 = fabsf(dt2);
    float o1, o2;
    if (roundf(v[L_VCO1_WAVE]) >= W_SQUARE) {
        o1 = p1 < 0.5f ? 1.0f : -1.0f;
        if (a1 > 1e-5f) { o1 += blep(p1, a1); float q = p1 + 0.5f; if (q >= 1.0f) q -= 1.0f; o1 -= blep(q, a1); }
    } else o1 = 4.0f * fabsf(p1 - 0.5f) - 1.0f;
    if (roundf(v[L_VCO2_WAVE]) >= W_SQUARE) {
        o2 = p2 < 0.5f ? 1.0f : -1.0f;
        if (a2 > 1e-5f) { o2 += blep(p2, a2); float q = p2 + 0.5f; if (q >= 1.0f) q -= 1.0f; o2 -= blep(q, a2); }
    } else o2 = 4.0f * fabsf(p2 - 0.5f) - 1.0f;
    L->o1 = o1; L->o2 = o2;

    /* the mixer: VCO 1, VCO 2, the noise (or the external audio) */
    float third = roundf(e->g[P_EXT]) >= EXT_AUDIO ? ext : noiseIn;
    float nl = clampf(v[L_NOISE_LEVEL] + L->cv[D_NOISE], 0, 1.5f);
    float x = o1 * v[L_VCO1_LEVEL] + o2 * v[L_VCO2_LEVEL] + third * nl * 1.2f;
    if (m) {
        float fold = clampf(v[L_FOLD] + L->cv[D_FOLD] + bolt * 0.35f, 0, 1);
        if (fold > 0.001f) x = lerpf(x, sinf(x * (1.0f + fold * 6.0f) * 1.3f), fold < 0.15f ? fold / 0.15f : 1.0f);
    }
    float drive = m ? clampf(v[L_DRIVE] + L->cv[D_DRIVE], 0, 1) : 0.15f;
    x = ftanh(x * (0.7f + drive * 5.0f)) * (1.0f / (0.6f + drive * 0.9f));

    /* the ladder: cutoff (and its envelope, the noise's modulation, the cables, CC 74 around the knob, the age, the bolt) */
    float oct = v[L_VCF_EG] * egf * 8.0f + v[L_NOISE_VCF] * noiseIn * 3.0f + L->cv[D_CUTOFF] * 5.0f + (e->cc74 - 0.5f) * 6.0f
              + L->tolCut * 0.25f * age + driftSt * 0.04f;
    if (bolt > 0.001f) oct += bolt * (1.0f + 2.0f * sinf(e->boltLfo * 2.0f * PI_F));
    float fc = clampf(dp_cutoff_hz(v[L_CUTOFF]) * exp2f(clampf(oct, -12, 12)), 15.0f, sr * 0.45f);
    float res = clampf(v[L_RES] + L->cv[D_RES] + bolt * 0.55f, 0, 1.1f);
    float kk = res * 4.1f;
    float g = tanf(PI_F * fc / sr), G = g / (1.0f + g), b = 1.0f - G;
    float S = G * G * G * b * L->s[0] + G * G * b * L->s[1] + G * b * L->s[2] + b * L->s[3];
    float G4 = G * G * G * G;
    float u = ftanh((x - kk * S) / (1.0f + kk * G4));
    float y[4], in = u;
    for (int i = 0; i < 4; i++) {
        float vv = (in - L->s[i]) * G;
        y[i] = vv + L->s[i];
        L->s[i] = y[i] + vv;
        in = y[i];
    }
    float lp = y[3] * (1.0f + kk * 0.35f);
    float hp = u - 4.0f * y[0] + 6.0f * y[1] - 4.0f * y[2] + y[3];
    float filt;
    if (m) {
        float mo = clampf(v[L_FMORPH], 0, 1);
        float bp = (4.0f * y[1] - 8.0f * y[2] + 4.0f * y[3]) * (1.0f + kk * 0.25f);
        filt = mo < 0.5f ? lerpf(lp, bp, mo * 2.0f) : lerpf(bp, hp, mo * 2.0f - 1.0f);
    } else filt = roundf(v[L_VCF_MODE]) >= VM_HP ? hp : lp;

    /* the VCA: its envelope, the step's velocity, the CV */
    float gain = ega * L->vel * (0.55f + 0.45f * L->vel) * 1.3f * clampf(1.0f + L->cv[D_VCA], 0.0f, 2.0f);
    float out = filt * gain;

    /* the body */
    if (m) {
        float bm = clampf(v[L_BODY_MIX] + L->cv[D_BODY], 0, 1);
        if (bm > 0.001f || L->bodyEnergy > 1e-6f) {
            if (L->modeCount-- <= 0) { body_coeffs(e, L); L->modeCount = 32; }
            float bs = 0, en = 0;
            for (int i = 0; i < NMODES; i++) {
                float yy = L->mg[i] * out + L->ma1[i] * L->my1[i] - L->ma2[i] * L->my2[i];
                L->my2[i] = L->my1[i]; L->my1[i] = yy;
                bs += yy; en += yy * yy;
            }
            L->bodyEnergy = en;
            out = out * (1.0f - bm) + ftanh(bs * 1.6f) * bm;
        }
    } else if (L->bodyEnergy > 0) { memset(L->my1, 0, sizeof L->my1); memset(L->my2, 0, sizeof L->my2); L->bodyEnergy = 0; }

    /* the jacks' outs, for the cables of the next sample */
    L->noise = noiseIn;
    L->src[S_VCO1] = o1; L->src[S_VCO2] = o2; L->src[S_NOISE] = noiseIn;
    L->src[S_VCO_EG] = egv; L->src[S_VCF_EG] = egf; L->src[S_VCA_EG] = ega;
    L->src[S_PITCH] = L->pitchCv; L->src[S_VEL] = L->vel;
    L->src[S_TRIG] = L->trig > 0 ? 1.0f : 0.0f;
    if (L->trig > 0) L->trig--;
    L->src[S_CLOCK] = e->clockPulse > 0 ? 1.0f : 0.0f;
    L->src[S_VCA] = clampf(out * 1.5f, -1.5f, 1.5f);
    L->src[S_EG3] = eg3; L->src[S_EXT] = ext; L->src[S_RAND] = L->randV; L->src[S_BOLT] = bolt;
    return out;
}

/* --------------------------------------------------------------------------------- the render --- */
void dp_render(dp_t *e, const float *ext, float *mainL, float *mainR, float *const *auxL, float *const *auxR, int n)
{
    const float sr = e->sr;
    if (e->out_sr != sr) { swtd_out_init(&e->oStage, sr); e->out_sr = sr; }
    int m = monster(e);
    float vol = e->g[P_VOLUME];
    float mainGain = vol * vol * 1.6f;
    for (int l = 0; l < DP_LAYERS; l++) {
        float pan = clampf(e->L[l].p[L_PAN], -1, 1);
        float a = (pan + 1.0f) * 0.25f * PI_F;
        e->L[l].panL = cosf(a); e->L[l].panR = sinf(a);
    }
    double inc = 0.0;
    if (e->running == 2) inc = (double)e->hostBpm / 60.0 / divq(e) / (double)sr;
    float stepSamples = step_seconds(e) * sr;
    float boltTarget = m && e->g[P_BOLT] > 0.5f ? 1.0f : 0.0f;
    float awakeTarget = m ? 1.0f : 0.0f;
    const float dcR = 1.0f - 2.0f * PI_F * 7.0f / sr;
    for (int i = 0; i < n; i++) {
        e->pos = i;
        /* the bolt: a few ms in, gone again almost at once */
        e->bolt += (boltTarget - e->bolt) * (boltTarget > e->bolt ? 1.0f / (0.004f * sr) : 1.0f / (0.012f * sr));
        e->boltLfo += 9.0f / sr; if (e->boltLfo >= 1.0f) e->boltLfo -= 1.0f;
        e->awake += (awakeTarget - e->awake) * (1.0f / (0.6f * sr));
        /* the clock */
        if (e->running == 1) {
            float tcv = 0; for (int l = 0; l < DP_LAYERS; l++) tcv += e->L[l].cv[D_TEMPO];
            e->tempoCv = tcv;
            e->bpm = dp_tempo_bpm(e->g[P_TEMPO]) * exp2f(clampf(tcv, -2, 2));
            inc = (double)e->bpm / 60.0 / divq(e) / (double)sr;
            stepSamples = (float)(1.0 / inc);
        } else if (e->running == 2) stepSamples = (float)(1.0 / inc);
        if (e->running) {
            e->phase += inc;
            long idx = (long)floor(e->phase);
            if (idx != e->lastIdx) {
                e->lastIdx = idx;
                e->clockPulse = (int)(0.005f * sr);
                for (int l = 0; l < DP_LAYERS; l++)
                    if (dp_layer_active(e, l) && !cable_into(e, l, D_ADV)) step_to(e, l, idx, stepSamples);
            }
        }
        if (e->clockPulse > 0) e->clockPulse--;
        /* the scheduled hits (micro timing, ratchets) */
        for (int l = 0; l < DP_LAYERS; l++) {
            layer_t *L = &e->L[l];
            for (int k = 0; k < L->nev;) {
                if (L->ev[k].at <= 0.0) {
                    ev_t ev = L->ev[k];
                    L->ev[k] = L->ev[--L->nev];
                    if (dp_layer_active(e, l)) {
                        float vel = -1.0f;
                        if (ev.vel < -1.5f) vel = lead_vel(e, l, ev.set, ev.step) * 0.82f;
                        e->fireSet = ev.set;
                        fire(e, l, ev.step, vel, 0);
                        e->fireSet = 0;
                    }
                } else { L->ev[k].at -= 1.0; k++; }
            }
        }
        /* the layers */
        float noise = rndbi(&e->rng);
        float x = ext ? ext[i] : 0.0f;
        float sl = 0, sr2 = 0;
        for (int l = 0; l < DP_LAYERS; l++) {
            layer_t *L = &e->L[l];
            int act = dp_layer_active(e, l);
            if (!act && L->egVca.stage == EG_IDLE && L->bodyEnergy < 1e-7f && L->meter < 1e-5f) {
                if (auxL && auxL[l]) { auxL[l][i] = 0; auxR[l][i] = 0; }
                continue;
            }
            float o = layer_tick(e, l, x, noise, m) * L->p[L_LEVEL] * 0.8f;
            { float y = o - L->dcX + dcR * L->dcY; L->dcX = o; L->dcY = y; o = y; }
            float a = fabsf(o);
            L->meter = a > L->meter ? a : L->meter * 0.9997f;
            float ol = o * L->panL * 1.4142f, orr = o * L->panR * 1.4142f;
            /* (OUTS: the layer's own output carries it only with SPLIT, and then it leaves the main mix; with MIX the
               own outputs stay silent, as some DAWs - Logic, on the Mac - switch every bus on and sum them) */
            if (auxL && auxL[l] && auxR && auxR[l]) {
                auxL[l][i] = e->outsSplit ? ol : 0.0f;
                auxR[l][i] = e->outsSplit ? orr : 0.0f;
                if (e->outsSplit) continue;
            }
            sl += ol; sr2 += orr;
        }
        /* the age: hiss and a little mains hum, when it is old */
        if (m && e->g[P_AGE] > 0.3f) {
            float a = (e->g[P_AGE] - 0.3f) / 0.7f; a *= a;
            e->humPh += 50.0f / sr; if (e->humPh >= 1.0f) e->humPh -= 1.0f;
            float h = sinf(e->humPh * 2.0f * PI_F) * 0.0025f * a + noise * 0.0012f * a;
            sl += h; sr2 += h;
        }
        sl *= mainGain; sr2 *= mainGain;
        /* (soft above -2 dB, never harsh) */
        swtd_out_tick(&e->oStage, &sl, &sr2);      /* (warmth, high guard, a limiter riding the gain: never past -3 dBFS) */
        mainL[i] = sl;
        mainR[i] = sr2;
    }
    e->pos = 0;
}
