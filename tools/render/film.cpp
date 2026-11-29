/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* The demo, filmed by the plugin itself: 30 seconds at 128 BPM - eight grooves of two bars, each a different style
 * and each showing what DAMPF can do, from the plain classic to everything at once: the classic kick, the classic acid
 * with a cable patched, the monster woken into a four-layer techno kit, electro in polymeter with chances, a halftime
 * dub through the bell body and MORPHed busier, industrial with the fold, TZFM and drive, toms with ratchets, locks and
 * MUTATE, and the last run with all of it. Then one bar for the end card. Every frame of the panel drawn as the
 * plugin draws it, and its sound. Cut by tools/render/edit_film.py.
 *   dp_film OUTDIR [scale]     (scale 0: the sound only) -> OUTDIR/f00000.jpg ..., OUTDIR/audio.wav, OUTDIR/meters.csv */
#include "../../src/PluginEditor.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace
{
constexpr double BPM = 128.0, FPS = 30.0, SR = 48000.0;
constexpr int BARS = 17;                       /* 8 grooves of 2 bars, 1 bar for the end */
constexpr int SPF = (int)(SR / FPS);
float smoothstep(float a, float b, float x)
{
    float t = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}
float swell(float t, float from, float to)
{
    float u = t < 0.6f ? smoothstep(0.0f, 0.6f, t) : 1.0f - smoothstep(0.6f, 1.0f, t);
    return from + (to - from) * u;
}
void writeWav(const juce::File &f, const juce::AudioBuffer<float> &b)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os(new juce::FileOutputStream(f));
    auto opts = juce::AudioFormatWriterOptions{}.withSampleRate(SR).withNumChannels(2).withBitsPerSample(24);
    auto w = wav.createWriterFor(os, opts);
    w->writeFromAudioSampleBuffer(b, 0, b.getNumSamples());
}

/* ------------------------------------------------------------------------------- a groove, built --- */
struct Kit {
    std::vector<float> v;
    std::vector<dp_layer_data_t> d;
    explicit Kit(int preset) : v((size_t)DP_NPARAM), d(DP_LAYERS) { dp_preset(preset, v.data(), d.data()); }
    void set(int l, int off, float x) { v[(size_t)P_L(l, off)] = x; }
    void g(int p, float x) { v[(size_t)p] = x; }
    void line(int l, const char *t, int len = -1)
    {
        int n = (int)std::strlen(t);
        for (int s = 0; s < DP_STEPS; s++) v[(size_t)P_L(l, L_VEL + s)] = 0.0f;
        for (int s = 0; s < n; s++) v[(size_t)P_L(l, L_VEL + s)] = t[s] == 'X' ? 1.0f : t[s] == 'x' ? 0.62f : t[s] == 'o' ? 0.35f : 0.0f;
        set(l, L_LENGTH, (float)((len > 0 ? len : n) - 1));
    }
    void pitch(int l, std::initializer_list<float> semis)
    {
        int s = 0;
        for (float x : semis) v[(size_t)P_L(l, L_PITCH + s++)] = x / 12.0f;
    }
    void cable(int l, int src, int dst, float amount = 1.0f)
    {
        for (auto &c : d[(size_t)l].cables)
            if (!c.used) { c.src = (juce::uint8)src; c.dst = (juce::uint8)dst; c.amount = amount; c.slew = 0; c.fn = CF_THRU; c.colour = (juce::uint8)(l * 3 % 8); c.used = 1; return; }
    }
    void storeB()
    {
        for (int l = 0; l < DP_LAYERS; l++)
            for (int s = 0; s < DP_STEPS; s++) { d[(size_t)l].bPitch[s] = v[(size_t)P_L(l, L_PITCH + s)]; d[(size_t)l].bVel[s] = v[(size_t)P_L(l, L_VEL + s)]; }
    }
    void bline(int l, const char *t)
    {
        for (int s = 0; t[s] && s < DP_STEPS; s++) d[(size_t)l].bVel[s] = t[s] == 'X' ? 1.0f : t[s] == 'x' ? 0.62f : t[s] == 'o' ? 0.35f : 0.0f;
    }
    /* the voices */
    void kick(int l, float drive = 0.45f)
    {
        set(l, L_VCO1_FREQ, 0.222f); set(l, L_VCO1_WAVE, W_TRI); set(l, L_VCO1_EG, 0.6f); set(l, L_VCO_DECAY, 0.32f);
        set(l, L_VCO1_LEVEL, 1.0f); set(l, L_VCO2_LEVEL, 0.0f); set(l, L_NOISE_LEVEL, 0.03f); set(l, L_SEQ_PITCH, SPM_OFF);
        set(l, L_CUTOFF, 0.6f); set(l, L_RES, 0.08f); set(l, L_VCF_EG, 0.3f); set(l, L_VCF_DECAY, 0.3f);
        set(l, L_VCA_DECAY, 0.58f); set(l, L_DRIVE, drive); set(l, L_LEVEL, 1.0f); set(l, L_PAN, 0.0f);
    }
    void clap(int l)
    {
        set(l, L_VCO1_FREQ, 0.46f); set(l, L_VCO1_EG, 0.25f); set(l, L_VCO_DECAY, 0.26f); set(l, L_VCO1_LEVEL, 0.45f);
        set(l, L_VCO2_FREQ, 0.53f); set(l, L_VCO2_WAVE, W_TRI); set(l, L_VCO2_LEVEL, 0.25f); set(l, L_VCO2_EG, 0.2f);
        set(l, L_NOISE_LEVEL, 0.95f); set(l, L_CUTOFF, 0.76f); set(l, L_RES, 0.18f); set(l, L_VCF_EG, 0.15f); set(l, L_VCF_DECAY, 0.36f);
        set(l, L_VCA_DECAY, 0.44f); set(l, L_SEQ_PITCH, SPM_OFF); set(l, L_DRIVE, 0.4f); set(l, L_LEVEL, 0.52f); set(l, L_PAN, 0.04f);
        set(l, L_BODY_TYPE, BODY_MEMBRANE); set(l, L_BODY_MIX, 0.28f); set(l, L_BODY_TUNE, 0.44f); set(l, L_BODY_DECAY, 0.28f);
    }
    void hats(int l)
    {
        set(l, L_VCO1_FREQ, 0.74f); set(l, L_VCO1_WAVE, W_SQUARE); set(l, L_VCO1_LEVEL, 0.3f); set(l, L_VCO1_EG, 0.0f);
        set(l, L_VCO2_FREQ, 0.795f); set(l, L_VCO2_WAVE, W_SQUARE); set(l, L_VCO2_LEVEL, 0.3f); set(l, L_FM, 0.38f); set(l, L_VCO2_EG, 0.0f);
        set(l, L_NOISE_LEVEL, 0.6f); set(l, L_CUTOFF, 0.74f); set(l, L_VCF_MODE, VM_HP); set(l, L_FMORPH, 1.0f); set(l, L_RES, 0.25f);
        set(l, L_VCF_EG, 0.1f); set(l, L_VCF_DECAY, 0.2f); set(l, L_VCA_DECAY, 0.26f); set(l, L_SEQ_PITCH, SPM_OFF);
        set(l, L_LEVEL, 0.3f); set(l, L_PAN, -0.28f);
    }
    void bass(int l)
    {
        set(l, L_VCO1_FREQ, 0.265f); set(l, L_VCO1_WAVE, W_SQUARE); set(l, L_VCO1_EG, 0.02f); set(l, L_VCO1_LEVEL, 0.7f);
        set(l, L_VCO2_FREQ, 0.267f); set(l, L_VCO2_WAVE, W_SQUARE); set(l, L_VCO2_LEVEL, 0.5f); set(l, L_VCO2_EG, 0.02f);
        set(l, L_NOISE_LEVEL, 0.0f); set(l, L_CUTOFF, 0.40f); set(l, L_RES, 0.5f); set(l, L_VCF_EG, 0.45f); set(l, L_VCF_DECAY, 0.38f);
        set(l, L_VCA_DECAY, 0.42f); set(l, L_SEQ_PITCH, SPM_BOTH); set(l, L_LEVEL, 0.62f); set(l, L_PAN, 0.12f); set(l, L_QUANT, Q_MINOR);
        set(l, L_DRIVE, 0.35f);
    }
    void metal(int l)
    {
        set(l, L_VCO1_FREQ, 0.55f); set(l, L_VCO1_WAVE, W_SQUARE); set(l, L_VCO1_EG, 0.15f); set(l, L_VCO_DECAY, 0.3f); set(l, L_VCO1_LEVEL, 0.6f);
        set(l, L_VCO2_FREQ, 0.68f); set(l, L_VCO2_LEVEL, 0.5f); set(l, L_FM, 0.65f); set(l, L_TZFM, 1); set(l, L_FOLD, 0.35f);
        set(l, L_NOISE_LEVEL, 0.1f); set(l, L_CUTOFF, 0.72f); set(l, L_FMORPH, 0.6f); set(l, L_RES, 0.35f); set(l, L_VCF_EG, 0.2f);
        set(l, L_VCA_DECAY, 0.32f); set(l, L_BODY_TYPE, BODY_PLATE); set(l, L_BODY_MIX, 0.35f); set(l, L_BODY_TUNE, 0.55f); set(l, L_BODY_DECAY, 0.35f);
        set(l, L_SEQ_PITCH, SPM_VCO2); set(l, L_LEVEL, 0.4f); set(l, L_PAN, -0.22f);
    }
    void toms(int l)
    {
        set(l, L_VCO1_FREQ, 0.34f); set(l, L_VCO1_EG, 0.32f); set(l, L_VCO_DECAY, 0.40f); set(l, L_VCO1_LEVEL, 0.85f);
        set(l, L_VCO2_FREQ, 0.45f); set(l, L_VCO2_WAVE, W_SQUARE); set(l, L_VCO2_LEVEL, 0.18f); set(l, L_FM, 0.12f);
        set(l, L_CUTOFF, 0.6f); set(l, L_RES, 0.4f); set(l, L_VCF_EG, 0.3f); set(l, L_VCF_DECAY, 0.4f); set(l, L_VCA_DECAY, 0.5f);
        set(l, L_SEQ_PITCH, SPM_BOTH); set(l, L_LEVEL, 0.6f); set(l, L_PAN, 0.2f); set(l, L_BODY_TYPE, BODY_MEMBRANE); set(l, L_BODY_MIX, 0.3f);
        set(l, L_BODY_DECAY, 0.4f);
    }
};

/* the eight grooves */
Kit groove(int k)
{
    if (k == 0) {                              /* the classic: the kick, its pitch walking */
        Kit g(0);
        return g;
    }
    if (k == 1) {                              /* the classic acid (its cable: velocity into the cutoff) */
        Kit g(3);
        g.set(0, L_LEVEL, 1.0f); g.set(0, L_DRIVE, 0.5f); g.set(0, L_VCO2_LEVEL, 0.6f); g.set(0, L_VCO1_FREQ, 0.25f); g.set(0, L_VCO2_FREQ, 0.252f);
        return g;
    }
    Kit g(8);                                  /* the monster's base: four layers, then each groove its own */
    for (int l = 0; l < DP_LAYERS; l++) for (int s = 0; s < DP_STEPS; s++) { g.d[(size_t)l].prob[s] = 100; g.d[(size_t)l].ratchet[s] = 1; g.d[(size_t)l].micro[s] = 0; }
    switch (k) {
    case 2:                                    /* woken: techno, four on the floor, a rolling bass */
        g.kick(0); g.clap(1); g.hats(2); g.bass(3);
        g.line(0, "X...X...X...X...");
        g.line(1, "....X.......X...");
        g.line(2, "..X...X...X...Xx");
        g.d[2].ratchet[15] = 2;
        g.line(3, "..xX..Xx..xX.xXx");
        g.pitch(3, { 0, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 0, 3, 0, 7 });
        break;
    case 3:                                    /* electro: broken kick, 16th hats by chance, the bass in 12 against 16 */
        g.kick(0, 0.55f); g.clap(1); g.hats(2); g.bass(3);
        g.line(0, "X......X..X.....");
        g.line(1, "....X..o....X...");
        g.line(2, "xXxxxXxxxXxxxXxx");
        for (int s = 0; s < 16; s++) g.d[2].prob[s] = (juce::uint8)(s % 4 == 1 ? 100 : 62);
        g.line(3, "X..X..X.Xx.x", 12);
        g.pitch(3, { 0, 0, 0, 7, 0, 0, 3, 0, 10, 12, 0, 5 });
        g.set(3, L_CUTOFF, 0.46f); g.set(3, L_RES, 0.62f);
        g.d[1].micro[7] = 20;
        break;
    case 4:                                    /* halftime dub: the snare through the bell, MORPHed busier */
        g.kick(0); g.clap(1); g.hats(2); g.bass(3);
        g.line(0, "X.........X.....");
        g.line(1, "........X.......");
        g.set(1, L_BODY_TYPE, BODY_BELL); g.set(1, L_BODY_MIX, 0.55f); g.set(1, L_BODY_DECAY, 0.78f); g.set(1, L_BODY_TUNE, 0.5f); g.set(1, L_LEVEL, 0.7f);
        g.line(2, "..x...x...x...x.");
        g.line(3, "X.......X...x...");
        g.pitch(3, { 0, 0, 0, 0, 0, 0, 0, 0, -2, 0, 0, 0, 3, 0, 0, 0 });
        g.set(3, L_VCA_DECAY, 0.6f); g.set(3, L_CUTOFF, 0.34f);
        g.storeB();
        g.bline(0, "X..x......X..x..");
        g.bline(1, "....o...X.....o.");
        g.bline(2, "xXxxxXxxxXxxxXxX");
        g.bline(3, "X..x..x.X..x.xx.");
        break;
    case 5:                                    /* industrial: driven kick, folded metal through-zero, a plate */
        g.kick(0, 0.9f); g.clap(1); g.metal(2); g.bass(3);
        g.line(0, "X..X..X...X..X..");
        g.line(1, "....X.......X.x.");
        g.set(1, L_BODY_TYPE, BODY_PLATE); g.set(1, L_BODY_MIX, 0.45f);
        g.line(2, "x.xx.x.xx.x.xx.x");
        g.pitch(2, { 0, 0, 5, 0, 0, 7, 0, 0, 0, 12, 0, 5, 3, 0, 0, 10 });
        g.line(3, "X..X..X.X..X..X.");
        g.pitch(3, { 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, -2, 0 });
        g.set(3, L_FOLD, 0.3f); g.set(3, L_DRIVE, 0.7f);
        break;
    case 6:                                    /* toms: ratchets, cutoff locks, MUTATE on the scale */
        g.kick(0); g.toms(1); g.hats(2); g.metal(3);
        g.line(0, "X...X...X...X...");
        g.line(1, "X.xX.x.XX.xX.xXx");
        g.pitch(1, { 0, 0, 5, 7, 0, 3, 0, 12, 0, 0, 7, 5, 0, 3, 10, 12 });
        g.set(1, L_QUANT, Q_PHRYG);
        g.d[1].ratchet[7] = 3; g.d[1].ratchet[15] = 4; g.d[1].ratchet[11] = 2;
        g.line(2, "..x...x...x...x.");
        g.d[2].ratchet[6] = 3; g.d[2].ratchet[14] = 4;
        g.line(3, "x..x.x..x..x.x..");
        g.set(3, L_QUANT, Q_PHRYG); g.set(3, L_FOLD, 0.2f); g.set(3, L_BODY_TYPE, BODY_BELL);
        g.d[1].locks[3][0] = { (juce::int16)L_CUTOFF, 0.85f };
        g.d[1].locks[8][0] = { (juce::int16)L_CUTOFF, 0.38f };
        g.d[1].locks[12][0] = { (juce::int16)L_RES, 0.85f };
        break;
    default:                                   /* the last run: all of it */
        g.kick(0, 0.6f); g.clap(1); g.metal(2); g.bass(3);
        g.line(0, "X...X...X...X..x");
        g.line(1, "....X..o....X.xX");
        g.d[1].ratchet[15] = 3;
        g.line(2, "xXxxxXxxxXxXxXxX");
        g.d[2].ratchet[7] = 2; g.d[2].ratchet[15] = 4;
        for (int s = 0; s < 16; s++) g.d[2].prob[s] = (juce::uint8)(s % 2 ? 80 : 100);
        g.line(3, "XxX.xXxX.xXxX.xX");
        g.pitch(3, { 0, 12, 0, 0, 3, 0, 7, 0, 0, 10, 0, 12, 0, 0, 3, 15 });
        g.set(3, L_TZFM, 1); g.set(3, L_FM, 0.25f); g.set(3, L_FOLD, 0.2f); g.set(3, L_CUTOFF, 0.44f);
        g.cable(3, S_EG3, D_CUTOFF, 0.5f);
        g.set(3, L_EG3_DECAY, 0.3f);
        break;
    }
    return g;
}
} // namespace

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "film");
    const float scale = argc > 2 ? (float)std::atof(argv[2]) : 1.5f;
    out.createDirectory();

    DpProcessor proc;
    proc.setPlayConfigDetails(0, 2, SR, SPF);
    proc.prepareToPlay(SR, SPF);
    juce::uint32 filmMs = 0;
    dp_ui::Panel::clock = [&] { return filmMs + 100000u; };
    std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor());
    ed->setSize(dp_ui::Panel::W, dp_ui::Panel::H);
    auto &panel = dynamic_cast<DpEditor *>(ed.get())->getPanel();
    auto set = [&](int p, float v) { proc.setValue(p, v); panel.touched(p); };
    auto setL = [&](int l, int off, float v) { set(P_L(l, off), v); };
    /* a groove in: all its parameters (but the clock's), its layers' data; asleep or awake as the groove is */
    auto load = [&](int k, const juce::String &name, bool awake) {
        Kit g = groove(k);
        for (int p = 0; p < DP_NPARAM; p++) {
            if (p == P_TEMPO || p == P_SEQ_MODE || p == P_CLOCK_DIV || p == P_VOLUME || p == P_BOLT || p == P_FRANK || p == P_LAYER_SEL) continue;
            proc.setValue(p, g.v[(size_t)p]);
        }
        {
            const juce::ScopedLock sl(proc.dataLock());
            for (int l = 0; l < DP_LAYERS; l++) *proc.layerData(l) = g.d[(size_t)l];
        }
        proc.mutateClearRequest.store(1);
        proc.setValue(P_FRANK, awake ? 1.0f : 0.0f);
        panel.message(name);
    };
    proc.setValue(P_SEQ_MODE, SM_FREE);
    proc.setValue(P_TEMPO, (float)((BPM - 30.0) / 270.0));
    proc.setValue(P_CLOCK_DIV, 3);
    proc.setValue(P_VOLUME, 0.78f);
    load(0, "DAMPFHAMMER", false);
    proc.runRequest.store(1);
    bool done[64] = {};
    auto once = [&](int k) { if (done[k]) return false; done[k] = true; return true; };

    const int frames = (int)std::lround(BARS * 4.0 * 60.0 / BPM * FPS);
    juce::AudioBuffer<float> all(2, frames * SPF), blk(2, SPF);
    juce::FileOutputStream meters(out.getChildFile("meters.csv"));
    meters.setPosition(0);
    meters.truncate();
    meters << "frame,beat,KICK,L2,L3,L4,AWAKE,BOLT\n";
    juce::JPEGImageFormat jpg;
    jpg.setQuality(0.9f);
    const int IW = (int)std::lround(dp_ui::Panel::W * std::max(scale, 0.1f)), IH = (int)std::lround(dp_ui::Panel::H * std::max(scale, 0.1f));

    for (int f = 0; f < frames; f++) {
        filmMs = (juce::uint32)std::lround(f * 1000.0 / FPS);
        const double beat = f * BPM / 60.0 / FPS;
        const int bar = juce::jlimit(0, BARS - 1, (int)(beat / 4.0));
        const float t = (float)(beat / 4.0 - bar);                    /* within the bar */
        const float t2 = (float)(beat / 8.0 - (bar / 2));             /* within the groove's two bars */
        /* each groove loaded a hair before its first beat (the step after lands on it) */
        const double nextBar = std::floor(beat / 4.0) + 1.0;
        const int nb = (int)nextBar;
        if (nb % 2 == 0 && nb < 16 && beat > nextBar * 4.0 - 0.1 && once(nb)) {
            static const char *names[8] = { "DAMPFHAMMER", "ACID KOLBEN", "IT'S ALIVE!", "ELECTRO / POLYMETER", "HALFTIME DUB", "INDUSTRIAL", "TOMS / RATCHETS", "ALL AT ONCE" };
            int k = nb / 2;
            load(k, names[k], k >= 2);
            if (k == 2) { proc.setValue(P_FRANK, 0.0f); }                  /* (pressed on the beat, below) */
        }
        switch (bar) {
        case 0: case 1: setL(0, L_VCO1_EG, swell(t2, 0.55f, 0.82f)); setL(0, L_CUTOFF, swell(t2, 0.58f, 0.78f)); break;
        case 2: case 3:
            if (bar == 2 && t > 0.25f && once(30)) panel.addCable(DP_NDST + S_VCO_EG, D_RES);
            setL(0, L_CUTOFF, 0.28f + 0.32f * smoothstep(0.0f, 0.9f, t2));
            break;
        case 4: case 5:
            if (once(31)) { set(P_FRANK, 1.0f); panel.message("IT'S ALIVE!"); }
            set(P_LAYER_SEL, (float)((int)(t2 * 8.0f) % 4));
            setL(3, L_CUTOFF, swell(t2, 0.36f, 0.52f));
            break;
        case 6: case 7:
            set(P_LAYER_SEL, t2 < 0.5f ? 2.0f : 3.0f);
            setL(3, L_LENGTH, 11.0f);
            setL(2, L_CUTOFF, swell(t2, 0.72f, 0.86f));
            proc.selStep.store(1 + 4 * (int)(t2 * 4.0f));
            break;
        case 8: case 9:
            set(P_LAYER_SEL, 1.0f);
            set(P_MORPH, smoothstep(0.05f, 0.75f, t2));
            setL(1, L_BODY_TUNE, swell(t2, 0.46f, 0.58f));
            break;
        case 10: case 11:
            set(P_LAYER_SEL, 2.0f);
            setL(2, L_FOLD, swell(t2, 0.3f, 0.85f));
            setL(2, L_FMORPH, swell(t2, 0.6f, 0.95f));
            setL(0, L_DRIVE, 0.75f + 0.2f * t2);
            break;
        case 12: case 13:
            set(P_LAYER_SEL, 1.0f);
            if (once(32)) { proc.lockMode.store(1); proc.selStep.store(3); }
            if (t2 > 0.5f && once(33)) proc.selStep.store(8);
            set(P_MUTATE, 0.55f);
            setL(1, L_BODY_MIX, swell(t2, 0.3f, 0.6f));
            break;
        case 14: case 15:
            if (once(34)) { proc.lockMode.store(0); set(P_MUTATE, 0.0f); }
            set(P_LAYER_SEL, (float)((int)(t2 * 16.0f) % 4));
            setL(3, L_CUTOFF, 0.40f + 0.25f * smoothstep(0.0f, 1.0f, t2));
            setL(2, L_FOLD, 0.2f + 0.5f * smoothstep(0.3f, 1.0f, t2));
            set(P_AGE, 0.25f + 0.35f * smoothstep(0.5f, 1.0f, t2));
            break;
        case 16:                                                       /* the end: one last hit, ringing out */
            if (once(35)) {
                for (int l = 0; l < DP_LAYERS; l++) for (int s = 1; s < DP_STEPS; s++) proc.setValue(P_L(l, L_VEL + s), 0.0f);
                setL(0, L_VCA_DECAY, 0.75f); setL(1, L_BODY_DECAY, 0.85f); setL(2, L_VCA_DECAY, 0.6f);
            }
            if (t > 0.3f && once(36)) proc.runRequest.store(0);
            break;
        default: break;
        }

        blk.clear();
        juce::MidiBuffer m;
        proc.processBlock(blk, m);
        for (int c = 0; c < 2; c++) all.copyFrom(c, f * SPF, blk, c, 0, SPF);

        panel.refresh();
        if (scale > 0.0f) {
        juce::Image img(juce::Image::RGB, IW, IH, true);
        {
            juce::Graphics g(img);
            g.addTransform(juce::AffineTransform::scale(scale));
            panel.paintEntireComponent(g, true);
        }
        juce::File jf = out.getChildFile(juce::String::formatted("f%05d.jpg", f));
        jf.deleteFile();
        { juce::FileOutputStream os(jf); jpg.writeImageToStream(img, os); }
        }
        meters << f << "," << juce::String(beat, 4) << "," << juce::String(proc.level[0].load(), 4) << "," << juce::String(proc.level[1].load(), 4)
               << "," << juce::String(proc.level[2].load(), 4) << "," << juce::String(proc.level[3].load(), 4) << ","
               << juce::String(proc.awake.load(), 3) << "," << juce::String(proc.bolt.load(), 3) << "\n";
        if (f % 150 == 0) std::printf("frame %d / %d (bar %d)\n", f, frames, bar), std::fflush(stdout);
    }
    meters.flush();
    writeWav(out.getChildFile("audio.wav"), all);
    std::printf("%d frames, %.1f s\n", frames, frames / FPS);
    return 0;
}
