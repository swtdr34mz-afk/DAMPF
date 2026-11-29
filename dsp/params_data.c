/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* The parameters: names, kinds and defaults. Tables only; the functions are in params.c. */
#include "dampf.h"
#include "params.h"

static const char *const C_SM[] = { "DAW SYNC", "FREE RUN", "TRIGGER" };
static const char *const C_DIV[] = { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
static const char *const C_EXT[] = { "NOISE", "EXT" };
static const char *const C_LAYER[] = { "I", "II", "III", "IV" };
static const char *const C_SPM[] = { "VCO 1&2", "OFF", "VCO 2" };
static const char *const C_WAVE[] = { "TRIANGLE", "SQUARE" };
static const char *const C_VM[] = { "LOW PASS", "HIGH PASS" };
static const char *const C_VA[] = { "FAST", "SLOW" };
static const char *const C_BODY[] = { "MEMBRANE", "PLATE", "BELL", "TUBE" };
static const char *const C_LOOP[] = { "OFF", "VCO EG", "VCF EG", "VCA EG", "EG 3" };
static const char *const C_Q[] = { "OFF", "CHROMATIC", "MAJOR", "MINOR", "PENTATONIC", "PHRYGIAN", "WHOLE TONE" };
static const char *const C_LEN[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16",
                                     "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32" };

#define K(n, d) { n, PK_KNOB, 0, d, 0 }
#define B(n, d) { n, PK_BIPOLAR, 0, d, 0 }
#define C(n, c, d) { n, PK_CHOICE, (uint8_t)(sizeof(c) / sizeof(c[0])), d, c }
#define S(n, d) { n, PK_SWITCH, 0, d, 0 }

const dp_param_t DP_GLOBALS[DP_NGLOBAL] = {
    S("FRANKENSTEIN", 0), S("BOLT", 0), K("TEMPO", 0.3333f), C("SEQ MODE", C_SM, SM_DAW), C("CLOCK DIV", C_DIV, 3),
    K("VOLUME", 0.72f), K("AGE", 0.25f), K("MORPH", 0.0f), K("MUTATE", 0.0f), S("MIDI OUT", 1), C("NOISE/EXT", C_EXT, EXT_NOISE),
    C("LAYER", C_LAYER, 0),
};

/* a layer's voice (the classic patch: a tuned, punchy drum) */
const dp_param_t DP_LAYER_PARAMS[L_PITCH] = {
    K("VCO DECAY", 0.34f), C("SEQ PITCH MOD", C_SPM, SPM_BOTH),
    B("VCO 1 EG AMOUNT", 0.42f), K("VCO 1 FREQ", 0.30f), C("VCO 1 WAVE", C_WAVE, W_TRI), K("VCO 1 LEVEL", 0.80f),
    K("NOISE/EXT LEVEL", 0.12f),
    K("CUTOFF", 0.62f), K("RESONANCE", 0.18f), B("VCF EG AMOUNT", 0.35f), K("VCF DECAY", 0.36f), K("NOISE/VCF MOD", 0.0f),
    C("VCF MODE", C_VM, VM_LP),
    K("1-2 FM AMOUNT", 0.0f), B("VCO 2 EG AMOUNT", 0.20f), K("VCO 2 FREQ", 0.42f), C("VCO 2 WAVE", C_WAVE, W_SQUARE),
    K("VCO 2 LEVEL", 0.25f), S("HARD SYNC", 0),
    C("VCA ATTACK", C_VA, VA_FAST), K("VCA DECAY", 0.44f), K("LEVEL", 0.80f), B("PAN", 0.0f),
    K("FOLD", 0.0f), S("TZFM", 0), K("FILTER MORPH", 0.0f), K("DRIVE", 0.15f),
    C("BODY TYPE", C_BODY, BODY_MEMBRANE), K("BODY MIX", 0.0f), K("BODY TUNE", 0.35f), K("BODY DECAY", 0.45f),
    K("EG 3 ATTACK", 0.0f), K("EG 3 DECAY", 0.45f), K("CURVE", 0.5f), C("LOOP", C_LOOP, LOOP_OFF),
    C("LENGTH", C_LEN, 15), C("QUANTIZE", C_Q, Q_OFF),
};

const dp_param_t DP_STEP_PITCH = B("PITCH", 0.0f);
const dp_param_t DP_STEP_VEL = K("VELOCITY", 0.8f);

const char *const DP_SRC_NAME[DP_NSRC] = { "VCO 1", "VCO 2", "NOISE", "VCO EG", "VCF EG", "VCA EG", "PITCH", "VELOCITY",
                                           "TRIG", "TEMPO", "VCA", "EG 3", "EXT IN", "RANDOM", "BOLT" };
const char *const DP_DST_NAME[DP_NDST] = { "VCO 1 CV", "VCO 2 CV", "1-2 FM", "NOISE LVL", "VCF CUTOFF", "VCF RES", "VCA CV",
                                           "VCO DECAY", "VCF DECAY", "VCA DECAY", "TRIGGER", "ADV/CLOCK", "TEMPO",
                                           "FOLD", "BODY", "DRIVE", "EG 3 DECAY" };
const char *const DP_CF_NAME[CF_COUNT] = { "THRU", "RECTIFY", "SAMPLE & HOLD", "COMPARATOR" };
