/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* The window's size kept (closed and opened again, with the project, a new instance), the layers' data (the patch,
 * the steps' extras, the locks) saved with the project, a preset with its patch, the layers' outs, the MIDI out.
 *   dp_ui_test                                                                                                 */
#include "../../src/PluginEditor.h"
#include "../../common/tools/link_test.h"
#include "../../common/tools/undo_test.h"
#include <cstdio>

static int fails = 0;
static void check(bool ok, const char *what) { std::printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const int W = dp_ui::Panel::W, H = dp_ui::Panel::H;
    juce::MemoryBlock state;
    {
        DpProcessor proc;
        { DpEditor ed(proc); ed.setSize(W, H); }
        { DpEditor ed(proc); check(ed.getWidth() == W, "opened again: the size it was left at (100 %)"); }
        { DpEditor ed(proc); ed.setSize(W * 6 / 10, H * 6 / 10); }
        auto *d = proc.layerData(2);
        d->cables[3].used = 1; d->cables[3].src = S_EG3; d->cables[3].dst = D_BODY; d->cables[3].amount = -0.5f;
        d->prob[7] = 33; d->ratchet[7] = 3; d->micro[7] = -12;
        d->locks[7][1].off = L_CUTOFF; d->locks[7][1].v = 0.25f;
        proc.setValue(P_FRANK, 1.0f);
        proc.setValue(P_L(2, L_FOLD), 0.66f);
        proc.page.store(2);
        proc.getStateInformation(state);
    }
    {
        DpProcessor proc;
        proc.setStateInformation(state.getData(), (int)state.getSize());
        DpEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 6 / 10) <= 2, "a project loaded: its size (60 %)");
        auto *d = proc.layerData(2);
        check(d->cables[3].used && d->cables[3].src == S_EG3 && d->cables[3].dst == D_BODY && d->cables[3].amount == -0.5f, "a project loaded: its patch (with the cable's amount)");
        check(d->prob[7] == 33 && d->ratchet[7] == 3 && d->micro[7] == -12, "a project loaded: the steps' chance, ratchets, timing");
        check(d->locks[7][1].off == L_CUTOFF && d->locks[7][1].v == 0.25f, "a project loaded: the locks");
        check(proc.value(P_FRANK) > 0.5f && std::abs(proc.value(P_L(2, L_FOLD)) - 0.66f) < 1e-3f && proc.page.load() == 2, "a project loaded: the monster awake, its knobs, the page");
        ed.setSize(W * 9 / 10, H * 9 / 10);
    }
    {
        DpProcessor proc;
        DpEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 9 / 10) <= 2, "a new instance: the size last used (90 %)");
        check(proc.value(P_FRANK) < 0.5f, "a new instance: the monster asleep (the classic)");
    }
    {
        /* a preset brings its patch */
        DpProcessor proc;
        proc.setCurrentProgram(3);
        bool cable = false;
        for (auto &c : proc.layerData(0)->cables) if (c.used && c.src == S_VEL && c.dst == D_CUTOFF) cable = true;
        check(cable, "a preset (ACID KOLBEN) brings its cable");
        proc.setCurrentProgram(0);
        cable = false;
        for (auto &c : proc.layerData(0)->cables) if (c.used) cable = true;
        check(!cable, "  and the next one takes it away");
    }
    {
        /* the layers' outs: layer II's copy on its own out when that bus is on, and the main out still has it (Logic switches every bus on) */
        DpProcessor proc;
        proc.setCurrentProgram(8);
        struct Stopped : juce::AudioPlayHead {     /* (a DAW standing still: only the note plays) */
            juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm(120.0); p.setIsPlaying(false); p.setPpqPosition(0.0); return p; }
        } stopped;
        proc.setPlayHead(&stopped);
        auto layout = proc.getBusesLayout();
        layout.outputBuses.getReference(2) = juce::AudioChannelSet::stereo();
        check(proc.setBusesLayout(layout), "the layer II out switched on");
        proc.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> buf(proc.getTotalNumOutputChannels(), 512);
        juce::MidiBuffer midi;
        auto play = [&](float &own, float &mainPk) {
            own = mainPk = 0;
            for (int b = 0; b < 8; b++) {
                buf.clear();
                midi.clear();
                if (b == 0) midi.addEvent(juce::MidiMessage::noteOn(1, 37, (juce::uint8)120), 0);
                proc.processBlock(buf, midi);
                own = std::max(own, buf.getMagnitude(2, 0, 512));   /* (layer I's out is off: layer II's are channels 2 and 3) */
                mainPk = std::max(mainPk, buf.getMagnitude(0, 0, 512));
            }
        };
        float l2 = 0, mainPk = 0;
        proc.splitOuts = false;
        play(l2, mainPk);
        check(l2 < 1e-6f && mainPk > 0.02f, "OUTS MIX: note 37 plays layer II on the main out, its own out silent");
        proc.splitOuts = true;
        play(l2, mainPk);
        check(l2 > 0.02f, "OUTS SPLIT: note 37 plays layer II on its own out");
        proc.splitOuts = false;
    }
    {
        /* the MIDI out: the awake monster's hits as notes, channel = layer */
        DpProcessor proc;
        proc.setCurrentProgram(8);
        proc.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> buf(proc.getTotalNumOutputChannels(), 512);
        juce::MidiBuffer midi;
        proc.runRequest.store(1);
        int notes = 0, offs = 0; bool ch3 = false;
        for (int b = 0; b < 300; b++) {
            midi.clear(); buf.clear(); proc.processBlock(buf, midi);
            for (const auto m : midi) {
                if (m.getMessage().isNoteOn()) { notes++; if (m.getMessage().getChannel() == 3) ch3 = true; }
                if (m.getMessage().isNoteOff()) offs++;
            }
        }
        check(notes > 20 && offs > 10 && ch3, "the MIDI out: the layers' hits as notes, layer III on channel 3, with their ends");
    }
    {
        /* the sequence dragged out: classic (8 steps) and the monster awake; audio exactly a pass long, not silent; the notes */
        for (int monster = 0; monster < 2; monster++) {
            DpProcessor proc;
            proc.setPlayConfigDetails(0, 2, 48000.0, 512);
            proc.prepareToPlay(48000.0, 512);
            proc.setValue(P_FRANK, (float)monster);
            swtd::drag::Take t;
            bool ok = proc.dragTake(t);
            float pk = t.audio.getMagnitude(0, t.audio.getNumSamples());
            const double want = t.beats * 60.0 / t.bpm * 48000.0;
            bool files = swtd::drag::writeWav(juce::File("/tmp/dp-drag.wav"), t) && swtd::drag::writeMidi(juce::File("/tmp/dp-drag.mid"), t);
            std::printf("  drag: %s, %.2f beats at %.0f bpm, peak %.2f, %d notes\n", t.name.toRawUTF8(), t.beats, t.bpm, pk, (int)t.notes.size());
            check(ok && files && pk > 0.05f && !t.notes.empty() && std::abs(t.audio.getNumSamples() - want) <= 1.0,
                  monster ? "dragged out (the monster): a pass of audio and its notes" : "dragged out (classic): a pass of audio and its notes");
        }
    }
    {
        /* SWTD Link: led by a host = alone; UNDO | REDO */
        auto make = [](int blk) -> std::unique_ptr<juce::AudioProcessor> {
            auto p = std::make_unique<DpProcessor>();
            p->setPlayConfigDetails(0, p->getTotalNumOutputChannels(), 48000.0, blk);
            p->prepareToPlay(48000.0, blk);
            p->setValue(P_FRANK, 1.0f); p->setValue(P_CLOCK_DIV, 3.0f); p->setValue(P_MUTATE, 0.0f);
            for (int l = 0; l < DP_LAYERS; l++) {
                p->setValue(P_L(l, L_LENGTH), l == 2 ? 7.0f : 15.0f);
                for (int s = 0; s < DP_STEPS; s++) { p->setValue(P_L(l, L_VEL + s), 0.0f); p->setValue(P_L(l, L_PITCH + s), 0.0f); }
                dp_layer_data_default(p->layerData(l));
            }
            for (int s = 0; s < 16; s += 4) p->setValue(P_L(0, L_VEL + s), 0.9f);
            p->setValue(P_L(0, L_VEL + 10), 0.7f); p->layerData(0)->ratchet[10] = 3; p->setValue(P_L(0, L_PITCH + 10), 0.4f);
            p->setValue(P_L(1, L_VEL + 4), 0.8f); p->setValue(P_L(1, L_VEL + 12), 0.8f); p->layerData(1)->micro[12] = 30;
            for (int s = 1; s < 8; s += 2) p->setValue(P_L(2, L_VEL + s), 0.5f);
            return p;
        };
        linktest::Machine m{ make, [](juce::AudioProcessor &p, int i) { return (uint32_t)static_cast<DpProcessor &>(p).hits[i].load(); }, DP_LAYERS, "BEAT" };
        m.own = 16;
        { auto p = make(512); auto &d = static_cast<DpProcessor &>(*p); std::printf("  (length %g, clock div %g)\n", d.value(P_L(2, L_LENGTH)), d.value(P_CLOCK_DIV)); }
        fails += linktest::run(m);
        auto ap = make(512);
        auto &p = static_cast<DpProcessor &>(*ap);
        fails += undotest::run(p.history, p, [&](int s) { auto was = p.snap(); p.layerData(1)->ratchet[s] = p.layerData(1)->ratchet[s] == 2 ? 1 : 2; p.changed("EDIT", was); },
                               [&](int s) { return p.layerData(1)->ratchet[s] == 2; });
        /* a knob turned by hand, through the window's own ears */
        DpEditor ed(p);
        DpEditor::Hands h(p);
        const float c0 = p.value(P_L(0, L_CUTOFF));
        h.start(); p.setValue(P_L(0, L_CUTOFF), c0 > 0.5f ? 0.2f : 0.8f); h.finish();
        const float c1 = p.value(P_L(0, L_CUTOFF));
        p.history.undo(); const bool back = std::abs(p.value(P_L(0, L_CUTOFF)) - c0) < 1.0e-4f;
        p.history.redo();
        check(back && std::abs(p.value(P_L(0, L_CUTOFF)) - c1) < 1.0e-4f && c0 != c1, "undo, a knob turned: back and forth");
        h.start(); h.finish();
        check(p.history.undoLabel() == "EDIT" && !p.history.canRedo(), "undo, a click that changed nothing: no step");
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
