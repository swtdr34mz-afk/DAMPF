/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* DAMPF: a percussion synthesizer in the spirit of the Moog DFAM and the Behringer EDGE - and a monster sleeping in it.
 *
 * Without the FRANKENSTEIN button it is the classic: one voice (two VCOs with their decay envelope, 1->2 FM, hard
 * sync, noise or the external audio, the ladder filter low or high pass with its envelope, the VCA with fast or slow
 * attack), the 8-step sequencer with a PITCH and a VELOCITY knob per step, TEMPO, RUN/STOP, ADVANCE, TRIGGER, and the
 * patchbay.
 *
 * With it (the monster awake) the same panel grows:
 *   - four layers, each a whole voice with its own sequencer, its own patch and its own out
 *   - up to 32 steps per layer, each layer its own length (polymeter); per step a probability, ratchets (1..4), micro
 *     timing (-50..+50 % of a step) and up to 4 parameter locks (any knob of the voice, for that step only)
 *   - MORPH: the steps blend from their A values (the knobs) to a stored B; MUTATE: the pitches wander by themselves
 *   - a wave folder, through-zero FM, the filter morphing LP -> BP -> HP, DRIVE
 *   - the BODY resonator after the VCA (membrane, plate, bell, tube)
 *   - a third envelope (EG3), a CURVE for all envelopes, one of them looping (a LFO)
 *   - the BOLT (lightning): held, it shocks the voices (FM burst, ratchets, screaming filter, pitch chaos)
 *   - AGE: parts' tolerances and drift, from clean to an attic find
 *   - a scale quantizer per layer; MIDI out: every hit as a note (channel = layer)
 *   - living cables: each cable has an amount (+-), a slew and a function (thru, rectify, sample & hold, comparator);
 *     more sources (EG3, the external audio, a random voltage, the bolt) and destinations
 *
 * One dp_t is one instance: no globals. Parameters are floats in their own units (a knob 0..1, a bipolar knob
 * -1..1, a choice or a switch its index). All calls from one thread (the audio thread), except the layer data
 * (dp_layer_data), which the panel writes field by field. */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DP_LAYERS 4
#define DP_STEPS 32                      /* the monster's; the classic plays 8 */
#define DP_CLASSIC_STEPS 8
#define DP_LOCKS 4                       /* parameter locks per step */
#define DP_CABLES 16                     /* per layer */

/* ----------------------------------------------------------------------------- the parameters --- */
/* the global ones */
enum {
    P_FRANK,                             /* the monster: 0 asleep (the classic), 1 awake */
    P_BOLT,                              /* the lightning (held) */
    P_TEMPO,                             /* 0..1: 30 .. 300 BPM */
    P_SEQ_MODE,                          /* DAW SYNC, FREE RUN, TRIGGER */
    P_CLOCK_DIV,                         /* a step: 1/4 .. 1/32, triplets */
    P_VOLUME,
    P_AGE,                               /* (the monster) */
    P_MORPH,                             /* (the monster) A -> B */
    P_MUTATE,                            /* (the monster) */
    P_MIDI_OUT,                          /* (the monster) */
    P_EXT,                               /* the mixer's third input: NOISE or EXT (the plugin's audio in) */
    P_LAYER_SEL,                         /* the layer the panel shows (not a sound parameter: kept with the project) */
    DP_NGLOBAL
};

/* per layer: P_L(layer, L_...) */
enum {
    L_VCO_DECAY, L_SEQ_PITCH,            /* SEQ PITCH MOD: VCO 1&2, OFF, VCO 2 */
    L_VCO1_EG, L_VCO1_FREQ, L_VCO1_WAVE, L_VCO1_LEVEL,
    L_NOISE_LEVEL,
    L_CUTOFF, L_RES, L_VCF_EG, L_VCF_DECAY, L_NOISE_VCF, L_VCF_MODE,
    L_FM, L_VCO2_EG, L_VCO2_FREQ, L_VCO2_WAVE, L_VCO2_LEVEL, L_SYNC,
    L_VCA_ATTACK, L_VCA_DECAY, L_LEVEL, L_PAN,
    /* the monster's */
    L_FOLD, L_TZFM, L_FMORPH, L_DRIVE,
    L_BODY_TYPE, L_BODY_MIX, L_BODY_TUNE, L_BODY_DECAY,
    L_EG3_ATTACK, L_EG3_DECAY, L_CURVE, L_LOOP,
    L_LENGTH, L_QUANT,
    L_PITCH,                             /* + step (32) */
    L_VEL = L_PITCH + DP_STEPS,          /* + step (32) */
    DP_LSTRIDE = L_VEL + DP_STEPS
};
#define P_L(layer, off) (DP_NGLOBAL + (layer) * DP_LSTRIDE + (off))
#define DP_NPARAM (DP_NGLOBAL + DP_LAYERS * DP_LSTRIDE)
#define DP_NVOICE L_LENGTH               /* the voice's parameters (0 .. L_LENGTH - 1): the ones a step can lock */
int dp_param_layer(int p);               /* the layer of a parameter (-1: a global one) */
int dp_param_offset(int p);              /* its L_... (or the global index) */
int dp_param_monster(int p);             /* 1: only the awake monster uses it */

enum { PK_KNOB, PK_BIPOLAR, PK_CHOICE, PK_SWITCH };
typedef struct {
    const char *name;                    /* "VCO 1 FREQ" (a layer's: without the layer) */
    uint8_t kind;
    uint8_t count;                       /* PK_CHOICE: the choices */
    float def;
    const char *const *choice;
} dp_param_t;
const dp_param_t *dp_param_info(int p);  /* (a layer's parameter: its layer's name is the host's, see dp_param_name) */
void dp_param_name(int p, char *out, int len);   /* "L1 VCO 1 FREQ", "TEMPO" */
float dp_param_min(int p);
float dp_param_max(int p);
void dp_value_text(int p, float v, char *out, int len);
float dp_tempo_bpm(float v);

enum { SM_DAW, SM_FREE, SM_TRIGGER };
enum { SPM_BOTH, SPM_OFF, SPM_VCO2 };
enum { W_TRI, W_SQUARE };
enum { VM_LP, VM_HP };
enum { VA_FAST, VA_SLOW };
enum { BODY_MEMBRANE, BODY_PLATE, BODY_BELL, BODY_TUBE, BODY_COUNT };
enum { LOOP_OFF, LOOP_VCO, LOOP_VCF, LOOP_VCA, LOOP_EG3, LOOP_COUNT };
enum { Q_OFF, Q_CHROM, Q_MAJOR, Q_MINOR, Q_PENTA, Q_PHRYG, Q_WHOLE, Q_COUNT };
enum { EXT_NOISE, EXT_AUDIO };

/* ----------------------------------------------------------------------- the patchbay's jacks --- */
/* the outs (a cable's source) */
enum {
    S_VCO1, S_VCO2, S_NOISE, S_VCO_EG, S_VCF_EG, S_VCA_EG, S_PITCH, S_VEL, S_TRIG, S_CLOCK, S_VCA,
    S_EG3, S_EXT, S_RAND, S_BOLT,        /* (the monster's) */
    DP_NSRC
};
#define DP_SRC_CLASSIC S_EG3
/* the ins (a cable's destination) */
enum {
    D_VCO1, D_VCO2, D_FM, D_NOISE, D_CUTOFF, D_RES, D_VCA, D_VCO_DECAY, D_VCF_DECAY, D_VCA_DECAY, D_TRIG, D_ADV, D_TEMPO,
    D_FOLD, D_BODY, D_DRIVE, D_EG3_DECAY, /* (the monster's) */
    DP_NDST
};
#define DP_DST_CLASSIC D_FOLD
extern const char *const DP_SRC_NAME[DP_NSRC];
extern const char *const DP_DST_NAME[DP_NDST];

enum { CF_THRU, CF_RECT, CF_SH, CF_COMP, CF_COUNT };   /* a living cable's function */
extern const char *const DP_CF_NAME[CF_COUNT];
typedef struct {
    uint8_t used, src, dst, fn;
    float amount;                        /* -1..1 (the monster's; asleep: 1) */
    float slew;                          /* 0..1 (the monster's) */
    uint8_t colour;                      /* (the panel's) */
} dp_cable_t;

typedef struct { int16_t off; float v; } dp_lock_t;   /* off: L_... (< DP_NVOICE), -1 none */

/* what a layer keeps besides its parameters: the steps' extras, the B side, the patch */
typedef struct {
    uint8_t prob[DP_STEPS];              /* 0..100 % */
    uint8_t ratchet[DP_STEPS];           /* 1..4 */
    int8_t micro[DP_STEPS];              /* -50..50 % of a step */
    dp_lock_t locks[DP_STEPS][DP_LOCKS];
    float bPitch[DP_STEPS], bVel[DP_STEPS];   /* MORPH's B (stored from the knobs) */
    uint8_t bProb[DP_STEPS];
    dp_cable_t cables[DP_CABLES];
} dp_layer_data_t;

/* one of a host's own variations of a layer's sequence (SWTD Link): the steps' knobs and extras (its patch stays the layer's) */
typedef struct {
    float pitch[DP_STEPS], vel[DP_STEPS];
    dp_layer_data_t d;
} dp_seq_t;
#define DP_SETS 16                       /* 0: the panel's own sequence */

/* --------------------------------------------------------------------------------- the engine --- */
typedef struct dp_s dp_t;

dp_t *dp_new(float sampleRate);
void dp_free(dp_t *e);
void dp_set_rate(dp_t *e, float sampleRate);
void dp_param(dp_t *e, int p, float v);
float dp_get(const dp_t *e, int p);
dp_layer_data_t *dp_layer_data(dp_t *e, int layer);
void dp_layer_data_default(dp_layer_data_t *d);      /* no extras, B = A's defaults, no cables */
int dp_layer_active(const dp_t *e, int layer);       /* asleep: layer 0 only */
int dp_length(const dp_t *e, int layer);             /* its steps: asleep 8 */

/* A HOST LEADS (D4WN's BEAT, SWTD Link): it says with a note when a step of a set plays; pitch, velocity, chance, ratchets,
 * timing and locks come from here. beats: the note's place in the song. 0: no hit there */
void dp_lead(dp_t *e, int on);
int dp_host_hit(dp_t *e, int layer, int set, double beats);
dp_seq_t *dp_set(dp_t *e, int set, int layer);       /* set 1 .. DP_SETS - 1 (0: null, it is the panel's) */
int dp_lead_per(const dp_t *e);                      /* a step in sixteenths (0: no grid of sixteenths can show it) */
int dp_lead_len(const dp_t *e);                      /* sixteenths until all layers are round, whole bars (0: more than 64) */

/* the clock: the host's tempo, position (quarter notes) and whether it plays, once a block */
void dp_transport(dp_t *e, float bpm, double ppq, int playing);
void dp_run(dp_t *e, int on);                        /* its own clock (FREE RUN, or DAW SYNC while the DAW stands) */
int dp_running(const dp_t *e);                       /* 0 stopped, 1 its own clock, 2 the host's */
float dp_bpm(const dp_t *e);
void dp_advance(dp_t *e, int layer);                 /* a step on and a hit (-1: every active layer) */
void dp_trigger(dp_t *e, int layer, float velocity); /* a hit at the step it is on (-1: every active layer); velocity < 0: the step's */
void dp_note(dp_t *e, int note, float velocity);     /* the MIDI in: 36..39 the layers (TRIGGER mode: advance), others: layer 1 played at that pitch */
void dp_outs(dp_t *e, int split);                    /* OUTS: 0 MIX (own outputs silent), 1 SPLIT */
void dp_cc(dp_t *e, int cc, float v);                /* 74: the cutoff around the knob (0.5: none); 120/123: all off */
void dp_all_off(dp_t *e);
void dp_mutate_clear(dp_t *e, int layer);            /* (-1: all) */
void dp_store_b(dp_t *e, int layer);                 /* B = the knobs now (-1: all) */

int dp_step(const dp_t *e, int layer);               /* the step it is on (-1: never played) */
uint32_t dp_hits(const dp_t *e, int layer);          /* a counter of its hits (the panel's LEDs) */
float dp_mutation(const dp_t *e, int layer, int step);   /* MUTATE's offset (semitones) */
float dp_level(const dp_t *e, int layer);            /* its out's level now (0..1) */
float dp_awake(const dp_t *e);                       /* 0..1, rising on FRANK (the panel's glow) */
float dp_bolt_level(const dp_t *e);                  /* 0..1 */

/* the MIDI out: each hit as a note (the monster's MIDI OUT) */
typedef struct { int offset, layer, note; float velocity; float length; } dp_event_t;   /* length: seconds */
int dp_take_events(dp_t *e, dp_event_t *out, int max);

/* renders n samples: the main out (stereo, after VOLUME) and each layer whose aux pair is given there instead (after
 * its LEVEL and PAN); ext: the external audio (mono), may be null; aux may be null */
void dp_render(dp_t *e, const float *ext, float *mainL, float *mainR, float *const *auxL, float *const *auxR, int n);
void dp_offline(dp_t *e, int on);
void dp_host_clock(dp_t *e, int has);   /* the DAW gives a transport (DAW SYNC then follows only it) */
void dp_log_all(dp_t *e, int on);                   /* every hit as an event, MIDI OUT or not (the pattern dragged out) */

#ifdef __cplusplus
}
#endif
