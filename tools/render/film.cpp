/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* The demo, filmed by the plugin itself: one minute at 128 BPM (32 bars). The classic first - its knobs turned, a
 * cable patched, three of its presets - then the FRANKENSTEIN button pressed: the monster wakes, its four layers come
 * in, and every part of it is played (the layers, chance and ratchets, a lock, the body, the fold, MORPH, MUTATE, AGE,
 * the BOLT on the drop); at the end it is put to sleep again. Every frame of the panel drawn as the plugin draws it,
 * and its sound. For the YouTube film (tools/render/edit_film.py cuts it).
 *   dp_film OUTDIR [scale]     -> OUTDIR/f00000.jpg ..., OUTDIR/audio.wav, OUTDIR/meters.csv */
#include "../../src/PluginEditor.h"
#include <cmath>
#include <cstdio>

namespace
{
constexpr double BPM = 128.0, FPS = 30.0, SR = 48000.0;
constexpr int BARS = 32;
constexpr int SPF = (int)(SR / FPS);
float smoothstep(float a, float b, float x)
{
    float t = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}
/* there and back within the bar: up to the peak at 60 %, back by its end */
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
    /* a knob turned as a player turns it: the display shows it */
    auto set = [&](int p, float v) { proc.setValue(p, v); panel.touched(p); };
    auto setL = [&](int l, int off, float v) { set(P_L(l, off), v); };
    auto preset = [&](int i) {
        proc.setCurrentProgram(i);
        proc.setValue(P_SEQ_MODE, SM_FREE);
        proc.setValue(P_TEMPO, (float)((BPM - 30.0) / 270.0));
        proc.setValue(P_CLOCK_DIV, 3);
        panel.message("PRESET " + proc.getProgramName(i));
    };

    preset(0);                                            /* DAMPFHAMMER */
    proc.runRequest.store(1);
    int last = -1;
    bool done[64] = {};
    auto once = [&](int k) { if (done[k]) return false; done[k] = true; return true; };

    const int frames = (int)std::lround(BARS * 4.0 * 60.0 / BPM * FPS);
    juce::AudioBuffer<float> all(2, frames * SPF), blk(proc.getTotalNumOutputChannels() > 2 ? proc.getTotalNumOutputChannels() : 2, SPF);
    juce::FileOutputStream meters(out.getChildFile("meters.csv"));
    meters.setPosition(0);
    meters.truncate();
    meters << "frame,beat,KICK,L2,L3,L4,AWAKE,BOLT\n";
    juce::JPEGImageFormat jpg;
    jpg.setQuality(0.9f);
    const int IW = (int)std::lround(dp_ui::Panel::W * scale), IH = (int)std::lround(dp_ui::Panel::H * scale);

    for (int f = 0; f < frames; f++) {
        filmMs = (juce::uint32)std::lround(f * 1000.0 / FPS);
        const double beat = f * BPM / 60.0 / FPS;
        const int bar = juce::jlimit(0, BARS - 1, (int)(beat / 4.0));
        const float t = (float)(beat / 4.0 - bar);
        const int b4 = (int)((beat - bar * 4.0));      /* the beat in the bar */
        (void)last;
        switch (bar) {
        /* ---------------------------------------------------------------- the classic */
        case 2: setL(0, L_VCO1_FREQ, swell(t, 0.235f, 0.33f)); setL(0, L_VCO1_EG, swell(t, 0.55f, 0.85f)); break;
        case 3: setL(0, L_CUTOFF, swell(t, 0.576f, 0.85f)); setL(0, L_RES, swell(t, 0.1f, 0.7f)); break;
        case 4:
            if (once(1)) preset(3);                        /* ACID KOLBEN */
            setL(0, L_CUTOFF, 0.25f + 0.25f * smoothstep(0.0f, 1.0f, t)); setL(0, L_RES, 0.78f);
            break;
        case 5: setL(0, L_VCF_DECAY, swell(t, 0.38f, 0.62f)); setL(0, L_CUTOFF, swell(t, 0.5f, 0.6f)); break;
        case 6:
            if (once(2)) preset(4);                        /* MOTORBLOCK: sync and FM */
            setL(0, L_VCO2_FREQ, swell(t, 0.40f, 0.62f)); setL(0, L_FM, swell(t, 0.3f, 0.7f));
            break;
        case 7:
            if (once(3)) { panel.addCable(DP_NDST + S_VCO_EG, D_CUTOFF); }     /* a cable patched */
            setL(0, L_VCO_DECAY, swell(t, 0.40f, 0.6f));
            if (t > 0.9f && once(4)) {                     /* (the monster's preset, still asleep) */
                preset(8);
                proc.setValue(P_FRANK, 0.0f);
            }
            break;
        /* ---------------------------------------------------------------- the monster */
        case 8:
            if (once(5)) { set(P_FRANK, 1.0f); panel.message("IT'S ALIVE!"); }
            break;
        case 9: case 10:
            if (once(bar == 9 ? 6 : 7)) {}
            set(P_LAYER_SEL, (float)((b4 + (bar == 10 ? 0 : 0)) % 4));
            if (bar == 10 && b4 == 3) set(P_LAYER_SEL, 2.0f);
            break;
        case 11:                                           /* the hats: chance and ratchets */
            set(P_LAYER_SEL, 2.0f);
            if (once(8)) { auto *d = proc.layerData(2); for (int s = 0; s < 16; s++) { d->ratchet[s] = (juce::uint8)(s % 4 == 3 ? 3 : s % 8 == 6 ? 2 : 1); } }
            proc.selStep.store(3 + 4 * b4 % 16);
            panel.message("STEP " + juce::String(proc.selStep.load() + 1) + " RATCHET x3");
            break;
        case 12: case 13:                                   /* LOCK: the bass's cutoff on two steps */
            set(P_LAYER_SEL, 3.0f);
            if (once(9)) {
                proc.lockMode.store(1);
                proc.selStep.store(4);
                auto *d = proc.layerData(3);
                d->locks[4][0].v = 0.68f; d->locks[4][0].off = L_CUTOFF;
                d->locks[10][0].v = 0.18f; d->locks[10][0].off = L_CUTOFF;
                d->locks[10][1].v = 0.95f; d->locks[10][1].off = L_RES;
                panel.touched(P_L(3, L_CUTOFF));
            }
            if (bar == 13 && once(10)) { proc.selStep.store(10); panel.touched(P_L(3, L_CUTOFF)); }
            break;
        case 14:                                           /* the body: the snare through a plate, then a bell */
            if (once(11)) { proc.lockMode.store(0); }
            set(P_LAYER_SEL, 1.0f);
            setL(1, L_BODY_MIX, swell(t, 0.25f, 0.8f));
            setL(1, L_BODY_TYPE, t < 0.5f ? (float)BODY_PLATE : (float)BODY_BELL);
            break;
        case 15: setL(1, L_BODY_TUNE, swell(t, 0.42f, 0.7f)); setL(1, L_BODY_DECAY, swell(t, 0.25f, 0.7f)); break;
        case 16:                                           /* the bass: fold, through-zero FM */
            set(P_LAYER_SEL, 3.0f);
            setL(3, L_FOLD, swell(t, 0.0f, 0.75f));
            if (once(12)) setL(3, L_TZFM, 1.0f);
            setL(3, L_FM, swell(t, 0.0f, 0.5f));
            break;
        case 17: setL(3, L_FMORPH, swell(t, 0.0f, 0.85f)); setL(3, L_DRIVE, swell(t, 0.15f, 0.8f)); break;
        case 18: case 19:                                   /* MORPH: A to a busier B */
            if (once(13)) {
                const char *bk = "X..xX.x.X..xX.xx", *bh = "xxXxxxXxxXxXxxXX";
                auto *d0 = proc.layerData(0); auto *d2 = proc.layerData(2); auto *d3 = proc.layerData(3);
                for (int s = 0; s < 16; s++) {
                    d0->bVel[s] = bk[s] == 'X' ? 1.0f : bk[s] == 'x' ? 0.55f : 0.0f;
                    d2->bVel[s] = bh[s] == 'X' ? 1.0f : 0.6f;
                }
                const float bp[12] = { 0, 0.5833f, 0.25f, 0, 1.0f, 0.5833f, 0, 0.25f, -0.1667f, 0.5833f, 0, 0.4167f };
                for (int s = 0; s < 12; s++) { d3->bPitch[s] = bp[s]; d3->bVel[s] = s % 3 == 2 ? 0.6f : 1.0f; }
            }
            set(P_MORPH, bar == 18 ? smoothstep(0.0f, 1.0f, t) : 1.0f - smoothstep(0.6f, 1.0f, t));
            break;
        case 20: case 21:                                   /* MUTATE: the bass wanders, CLEAR brings it home */
            set(P_LAYER_SEL, 3.0f);
            set(P_MUTATE, bar == 20 ? 0.75f : 0.75f - 0.75f * smoothstep(0.5f, 0.9f, t));
            if (bar == 21 && t > 0.92f && once(14)) { proc.mutateClearRequest.store(5); panel.message("PITCHES BACK ON THE KNOBS"); }
            break;
        case 22: case 23:                                   /* the breakdown: old, looping */
            if (once(15)) { setL(0, L_VCA_DECAY, 0.75f); setL(0, L_LOOP, (float)LOOP_EG3); setL(3, L_LEVEL, 0.0f); }
            set(P_AGE, bar == 22 ? 0.25f + 0.7f * smoothstep(0.0f, 0.8f, t) : 0.95f - 0.7f * smoothstep(0.5f, 1.0f, t));
            set(P_LAYER_SEL, 0.0f);
            setL(0, L_CUTOFF, bar == 22 ? 0.35f : 0.35f + 0.35f * smoothstep(0.0f, 1.0f, t));
            break;
        case 24: case 25: case 26: case 27:                 /* the drop: the BOLT */
            if (once(16)) { setL(0, L_VCA_DECAY, 0.565f); setL(0, L_LOOP, (float)LOOP_OFF); setL(3, L_LEVEL, 0.51f); setL(0, L_CUTOFF, 0.576f); }
            {
                bool hold = (bar == 24 && b4 < 1) || (bar == 25 && b4 == 3) || (bar == 26 && (b4 == 1 || b4 == 3)) || (bar == 27 && b4 >= 2);
                if ((proc.value(P_BOLT) > 0.5f) != hold) { set(P_BOLT, hold ? 1.0f : 0.0f); if (hold) panel.message("BOLT!"); }
            }
            set(P_LAYER_SEL, (float)(bar - 24));
            break;
        case 28: case 29:
            if (once(17)) { set(P_BOLT, 0.0f); panel.addCable(DP_NDST + S_EG3, D_CUTOFF); setL(0, L_EG3_DECAY, 0.35f); }
            set(P_LAYER_SEL, 0.0f);
            setL(0, L_VCO1_FREQ, swell(t, 0.235f, 0.3f));
            break;
        case 30:
            if (t > 0.5f && once(18)) { set(P_FRANK, 0.0f); panel.message("THE MONSTER SLEEPS"); }
            break;
        case 31:
            if (once(19)) proc.runRequest.store(0);
            break;
        default: break;
        }

        /* the sound */
        blk.clear();
        juce::MidiBuffer m;
        proc.processBlock(blk, m);
        for (int c = 0; c < 2; c++) all.copyFrom(c, f * SPF, blk, c, 0, SPF);

        /* the picture */
        panel.refresh();
        juce::Image img(juce::Image::RGB, IW, IH, true);
        {
            juce::Graphics g(img);
            g.addTransform(juce::AffineTransform::scale(scale));
            panel.paintEntireComponent(g, true);
        }
        juce::File jf = out.getChildFile(juce::String::formatted("f%05d.jpg", f));
        jf.deleteFile();
        { juce::FileOutputStream os(jf); jpg.writeImageToStream(img, os); }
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
