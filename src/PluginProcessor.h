/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* DAMPF as a plugin (VST3, AU on the Mac, LV2 and VST3 on Linux) and a standalone app: the engine (dsp/dampf.h), its
 * parameters for the host (automation, saved with the project), the presets as the host's programs and the user's own
 * (SAVE), the layers' data (the steps' extras, B, the patch) saved with the project, MIDI in (notes, CC 74 around the
 * cutoff knob), MIDI out (the monster's hits as notes), the main out and the four layers' outs, the external audio in. */
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "dampf.h"
#include "presets.h"
#include "SwtdRemote.h"
#include "SwtdDrag.h"
#include "SwtdLink.h"
#include "../common/SwtdUndo.h"

class DpProcessor : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    DpProcessor();
    ~DpProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DAMPF"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    int getNumPrograms() override { return DP_NPRESETS + (int)userPresets.size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    /* the user's own presets (SAVE): files in Documents/DAMPF/Presets, after the factory ones */
    struct UserPreset { juce::String name; std::vector<float> v; std::vector<dp_layer_data_t> data; };
    std::vector<UserPreset> userPresets;
    static juce::File userFolder();
    void loadUserPresets();
    int savePreset(const juce::String &name);

    juce::AudioProcessorValueTreeState apvts;
    static juce::String paramId(int i) { return "p" + juce::String(i); }
    juce::RangedAudioParameter *param(int i) const { return params[(size_t)i]; }
    float value(int i) const { auto *p = params[(size_t)i]; return p->convertFrom0to1(p->getValue()); }
    void setValue(int i, float v);          /* (from the panel: notifies the host) */

    /* the layers' data: the panel writes it field by field (the audio thread reads it) */
    dp_layer_data_t *layerData(int l) { return dp_layer_data(engine, l); }
    juce::CriticalSection &dataLock() { return stateLock; }

    /* UNDO | REDO: on DAMPF every knob is the pattern, so a step of the history is what one move of the hand changed: knobs,
       steps, cables, a preset (message thread) */
    swtd::History history;
    struct Snap { std::vector<float> v; std::vector<dp_layer_data_t> d; int program = 0; };
    Snap snap();
    bool same(const Snap &a, const Snap &b) const;
    void putBack(const Snap &s);
    void changed(const char *what, const Snap &was);     /* it was like this before what just happened */
    std::atomic<bool> beat{ false };         /* D4WN's BEAT leads: it says when, this machine adds the steps' details (SWTD Link) */

    /* from the panel (the audio thread picks them up) */
    std::atomic<int> runRequest{ -1 }, advanceRequest{ 0 }, triggerRequest{ 0 }, panicRequest{ 0 };
    /* the drum update: OUTS (MIX: every layer in the main mix, the own outputs silent; SPLIT: a layer with its own
       output only there), the MIDI map (GM: snare 38 plays layer 2 too), DAWLESS (the sequencer plays) or DAW (it
       stays quiet: the DAW plays the layers by notes) */
    std::atomic<bool> splitOuts{ false }, gmMap{ true }, dawMode{ false };
    std::atomic<int> mutateClearRequest{ 0 }, storeBRequest{ 0 };
    std::atomic<float> uiScale{ -1.0f };     /* the window's size, saved with the project; -1: never set */
    static float lastScale();
    static void rememberScale(float s);
    /* the panel's own state, kept while the window is closed and with the project */
    std::atomic<int> page{ 0 }, selStep{ 0 }, lockMode{ 0 };

    /* for the panel (written each block) */
    std::atomic<int> step[DP_LAYERS], length[DP_LAYERS], running{ 0 };
    std::atomic<juce::uint32> hits[DP_LAYERS];
    std::atomic<float> level[DP_LAYERS], mutation[DP_LAYERS][DP_STEPS];
    std::atomic<float> bpm{ 120.0f }, awake{ 0.0f }, bolt{ 0.0f };

    /* the sequence as it is, rendered offline (the knobs, the patch, the tempo) for dragging into the DAW: its audio
     * and its hits as notes, each layer on its own channel (swtd-drag/). On the message thread. */
    bool dragTake(swtd::drag::Take &t);

    /* the phone remote (swtd-remote/): RUN, TRIGGER, the monster, the four layers' main knobs and the presets */
    swtd::remote::Remote remote{ "DAMPF", juce::Colour(0xff3ef06a), this };

private:
    std::shared_ptr<void> uiKeep;   /* the editor's rendered panel, knobs and metal stay while the plugin is loaded: reopening is instant */
    void setupRemote();
    dp_t *engine = nullptr;
    std::vector<juce::RangedAudioParameter *> params;
    std::vector<std::atomic<float> *> raw;
    std::vector<float> sent;
    int program = 0;
    bool startedOnce = false;
    bool hostWasPlaying = false; double ownPpq = 0.0;   /* (a DAW that plays but gives no position: counted here) */              /* (the standalone app: its sequencer runs from the start) */
    juce::CriticalSection stateLock;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static BusesProperties buses();
    void handleMidi(const juce::MidiMessage &m);
    bool hostMessage(const juce::MidiMessage &m);
    void writeLink(juce::XmlElement &xml);
    /* the steps a host set: their knobs are the host's parameters, turned on the message thread */
    std::atomic<float> want[DP_LAYERS][2 * DP_STEPS];
    void handleAsyncUpdate() override;
    bool setUsed[DP_SETS] = {};
    bool leading = false;
    double beatNow = 0.0, songPpq = 0.0, beatsASample = 0.0, lastEnd = 0.0;
    swtd::link::LateMidi waiting;
    void hitsToMidi(juce::MidiBuffer &out, int at, int n);
    struct NoteOff { int channel, note; juce::int64 due; };
    std::vector<NoteOff> noteOffs;
    juce::int64 sampleClock = 0;
    double rate = 44100.0;
    std::vector<float> extBuf, monoTmp;
    void sendParams(bool all);
    void applyPreset(const std::vector<float> &v, const std::vector<dp_layer_data_t> &data);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DpProcessor)
};

juce::String dpValueText(int i, float v);
juce::String dpParamName(int i);
