/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
#include "PluginProcessor.h"
#include "SwtdGesture.h"
#include <numeric>
#include "PluginEditor.h"
#include <cmath>
#include "SwtdFolder.h"
#include "SwtdLink.h"

/* ------------------------------------------------------------------------------- parameters --- */
juce::String dpValueText(int i, float v)
{
    char t[40];
    dp_value_text(i, v, t, (int)sizeof t);
    return juce::String(t);
}
juce::String dpParamName(int i)
{
    char t[48];
    dp_param_name(i, t, (int)sizeof t);
    return juce::String(t);
}

juce::AudioProcessorValueTreeState::ParameterLayout DpProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    std::vector<float> def((size_t)DP_NPARAM);
    std::vector<dp_layer_data_t> data(DP_LAYERS);
    dp_preset(0, def.data(), data.data());
    for (int i = 0; i < DP_NPARAM; i++) {
        const dp_param_t *d = dp_param_info(i);
        juce::ParameterID id{ paramId(i), 1 };
        auto name = dpParamName(i);
        if (d->kind == PK_CHOICE) {
            juce::StringArray ch;
            for (int k = 0; k < d->count; k++) ch.add(d->choice[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, name, ch, (int)def[(size_t)i]));
        } else if (d->kind == PK_SWITCH) {
            juce::StringArray ch = i == P_FRANK ? juce::StringArray{ "ASLEEP", "AWAKE" } : juce::StringArray{ "OFF", "ON" };
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, name, ch, def[(size_t)i] > 0.5f ? 1 : 0));
        } else {
            float lo = d->kind == PK_BIPOLAR ? -1.0f : 0.0f;
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                id, name, juce::NormalisableRange<float>(lo, 1.0f), def[(size_t)i],
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return dpValueText(i, v); })));
        }
    }
    return layout;
}

juce::AudioProcessor::BusesProperties DpProcessor::buses()
{
    auto b = BusesProperties().withInput("Ext In", juce::AudioChannelSet::stereo(), true)
                              .withOutput("Main", juce::AudioChannelSet::stereo(), true);
    const char *n[DP_LAYERS] = { "Layer I", "Layer II", "Layer III", "Layer IV" };
    for (int l = 0; l < DP_LAYERS; l++) b = b.withOutput(n[l], juce::AudioChannelSet::stereo(), false);
    return b;
}

DpProcessor::DpProcessor() : AudioProcessor(buses()), apvts(*this, nullptr, "DAMPF", createLayout())
{
    sent.assign((size_t)DP_NPARAM, -100.0f);
    for (auto &l : want) for (auto &w : l) w.store(-100.0f);
    for (int i = 0; i < DP_NPARAM; i++) {
        params.push_back(apvts.getParameter(paramId(i)));
        raw.push_back(apvts.getRawParameterValue(paramId(i)));
    }
    for (int l = 0; l < DP_LAYERS; l++) {
        step[l].store(-1); length[l].store(8); hits[l].store(0); level[l].store(0);
        for (auto &m : mutation[l]) m.store(0);
    }
    engine = dp_new(44100.0f);
    {
        std::vector<float> v((size_t)DP_NPARAM);
        std::vector<dp_layer_data_t> data(DP_LAYERS);
        dp_preset(0, v.data(), data.data());
        for (int l = 0; l < DP_LAYERS; l++) *dp_layer_data(engine, l) = data[(size_t)l];
    }
    uiScale.store(lastScale());
    loadUserPresets();
    setupRemote();
}

/* the phone remote: what a phone on the Wi-Fi gets (the presets are the host's programs: the phone's < >) */
void DpProcessor::setupRemote()
{
    using K = swtd::remote::Kind;
    remote.addValue("run", "Run / Stop", "PERFORM", K::toggle, [this] { return running.load() ? 1.0f : 0.0f; },
                    [this](float v) { runRequest = v >= 0.5f ? 1 : 0; });
    remote.addAction("trigger", "Trigger", "PERFORM", [this] { triggerRequest = 1; }, K::pad);
    remote.addAction("advance", "Advance", "PERFORM", [this] { advanceRequest = 1; }, K::pad);
    remote.addAction("panic", "Panic", "PERFORM", [this] { panicRequest = 1; }, K::pad);
    remote.addParam(paramId(P_TEMPO), "Tempo", "PERFORM");
    remote.addParam(paramId(P_VOLUME), "Volume", "PERFORM");
    remote.addParam(paramId(P_FRANK), "Frankenstein", "MONSTER", K::toggle);
    remote.addValue("bolt", "Bolt", "MONSTER", K::hold, [this] { return params[P_BOLT]->getValue() >= 0.5f ? 1.0f : 0.0f; },
                    [this](float v) { setValue(P_BOLT, v >= 0.5f ? 1.0f : 0.0f); });
    remote.addParam(paramId(P_MORPH), "Morph", "MONSTER", K::hfader);
    remote.addParam(paramId(P_MUTATE), "Mutate", "MONSTER");
    remote.addParam(paramId(P_AGE), "Age", "MONSTER");
    for (int l = 0; l < DP_LAYERS; l++) {
        const juce::String g = "LAYER " + juce::String(l + 1);
        for (auto [off, label] : { std::pair{ (int)L_CUTOFF, "Cutoff" }, { (int)L_RES, "Resonance" }, { (int)L_VCF_EG, "VCF EG" },
                                   { (int)L_VCF_DECAY, "VCF Decay" }, { (int)L_VCO_DECAY, "VCO Decay" }, { (int)L_VCA_DECAY, "VCA Decay" },
                                   { (int)L_FM, "1-2 FM" }, { (int)L_LEVEL, "Level" } })
            remote.addParam(paramId(P_L(l, off)), label, g);
    }
    remote.setStatusGetter([this] {
        return getProgramName(program) + " - " + juce::String(bpm.load(), 1) + " BPM" + (running.load() ? " - RUNNING" : "");
    });
    remote.start();
}

DpProcessor::~DpProcessor() { dp_free(engine); }

/* the size last used, in Documents/DAMPF/settings.xml: a new instance opens at it */
static juce::File settingsFile() { return DpProcessor::userFolder().getChildFile("settings.xml"); }
juce::File DpProcessor::userFolder()
{
    return swtd::folder::of("DAMPF");
}
float DpProcessor::lastScale()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile()))
        if (xml->hasAttribute("uiScale"))
            return (float)juce::jlimit(0.35, 1.5, xml->getDoubleAttribute("uiScale"));
    return -1.0f;
}
void DpProcessor::rememberScale(float s)
{
    if (s <= 0.0f) return;
    juce::XmlElement xml("DPSETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    xml.setAttribute("uiScale", (double)juce::jlimit(0.35f, 1.5f, s));
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}

bool DpProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    auto main = layouts.getMainOutputChannelSet();
    if (main != juce::AudioChannelSet::stereo() && main != juce::AudioChannelSet::mono()) return false;
    for (int b = 1; b < layouts.outputBuses.size(); b++) {
        auto s = layouts.getChannelSet(false, b);
        if (!s.isDisabled() && s != juce::AudioChannelSet::stereo()) return false;
    }
    for (int b = 0; b < layouts.inputBuses.size(); b++) {
        auto s = layouts.getChannelSet(true, b);
        if (!s.isDisabled() && s != juce::AudioChannelSet::stereo() && s != juce::AudioChannelSet::mono()) return false;
    }
    return true;
}

void DpProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    dp_set_rate(engine, (float)sampleRate);
    rate = sampleRate > 0 ? sampleRate : 44100.0;
    noteOffs.clear();
    noteOffs.reserve(512);
    extBuf.assign((size_t)juce::jmax(1, samplesPerBlock) * 2, 0.0f);
    monoTmp.assign((size_t)juce::jmax(1, samplesPerBlock) * 2, 0.0f);
    std::fill(sent.begin(), sent.end(), -100.0f);
    sendParams(true);
    /* the standalone app has no DAW to press play: its sequencer runs from the start (RUN / STOP stops it) */
    if (!startedOnce && wrapperType == wrapperType_Standalone) {
        startedOnce = true;
        runRequest.store(1);
    }
}

void DpProcessor::sendParams(bool all)
{
    for (int i = 0; i < DP_NPARAM; i++) {
        float v = raw[(size_t)i]->load();
        if (all || v != sent[(size_t)i]) { dp_param(engine, i, v); sent[(size_t)i] = v; }
    }
}

void DpProcessor::setValue(int i, float v)
{
    auto *p = params[(size_t)i];
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(dp_param_min(i), dp_param_max(i), v)));
}

/* ------------------------------------------------------------------------------------ MIDI --- */
/* SWTD Link, for a host that leads: the layers' steps, and the host's own variations of them */
void DpProcessor::writeLink(juce::XmlElement &xml)
{
    const int per = dp_lead_per(engine), all = dp_lead_len(engine);
    if (all == 0) { swtd::link::whole(xml, false); return; }       /* (triplets, 1/32, a cable into ADV: no grid can show it, it plays itself) */
    std::vector<swtd::link::Pattern> ps;
    for (int n = 0; n < DP_SETS; n++) {
        if (n > 0 && !setUsed[n]) continue;
        swtd::link::Pattern q;
        q.n = n; q.length = all;
        q.name = n == 0 ? juce::String("SEQUENCE") : "SEQUENCE " + juce::String(n + 1);
        for (int l = 0; l < DP_LAYERS; l++) {
            if (!dp_layer_active(engine, l)) continue;
            swtd::link::Row w;
            w.note = 36 + l;
            const int len = dp_length(engine, l);
            for (int k = 0; k < all; k++) {
                const float v = k % per ? 0.0f : n == 0 ? value(P_L(l, L_VEL + (k / per) % len)) : dp_set(engine, n, l)->vel[(k / per) % len];
                w.steps.push_back(v > 0.004f ? juce::jlimit(1, 127, (int)std::lround(v * 127.0f)) : 0);
                w.chance.push_back(100);
            }
            q.rows.push_back(w);
        }
        ps.push_back(q);
    }
    swtd::link::whole(xml, true, ps);
}

/* SWTD Link: a layer's steps as the host has them now, or a set copied (audio thread). Where the host's grid shows a step
   several times, the place that changed counts, and the others follow it */
bool DpProcessor::hostMessage(const juce::MidiMessage &m)
{
    int pn = 0, note = 0, n = 0;
    juce::uint8 vel[64], prob[64];
    const int kind = swtd::link::readHost(m, pn, note, n, vel, prob, 64);
    if (kind == 0) return false;
    auto knob = [this](int l, int off, float v) {               /* (heard at once, the parameter follows) */
        dp_param(engine, P_L(l, off), v);
        want[l][off - L_PITCH].store(v);
        triggerAsyncUpdate();
    };
    if (kind == 3) {
        if (pn == note) return true;
        for (int l = 0; l < DP_LAYERS; l++) {
            dp_seq_t s;
            if (pn > 0) s = *dp_set(engine, pn, l);
            else {
                s.d = *dp_layer_data(engine, l);
                for (int k = 0; k < DP_STEPS; k++) { s.pitch[k] = dp_get(engine, P_L(l, L_PITCH + k)); s.vel[k] = dp_get(engine, P_L(l, L_VEL + k)); }
            }
            if (note > 0) *dp_set(engine, note, l) = s;
            else for (int k = 0; k < DP_STEPS; k++) { knob(l, L_PITCH + k, s.pitch[k]); knob(l, L_VEL + k, s.vel[k]); }
        }
        setUsed[note] = true;
        return true;
    }
    const int l = note - 36, per = dp_lead_per(engine);
    if (l < 0 || l >= DP_LAYERS || !dp_layer_active(engine, l) || per == 0) return true;
    if (pn > 0 && !setUsed[pn]) {                               /* a free one: the panel's sequence without its hits, then the host's steps */
        for (int k = 0; k < DP_LAYERS; k++) {
            dp_seq_t s{};
            dp_layer_data_default(&s.d);
            for (int i = 0; i < DP_STEPS; i++) s.pitch[i] = dp_get(engine, P_L(k, L_PITCH + i));
            *dp_set(engine, pn, k) = s;
        }
        setUsed[pn] = true;
    }
    const int len = dp_length(engine, l);
    float was[DP_STEPS];
    for (int k = 0; k < DP_STEPS; k++) was[k] = pn > 0 ? dp_set(engine, pn, l)->vel[k] : dp_get(engine, P_L(l, L_VEL + k));
    for (int i = 0; i < n; i += per) {
        const int st = (i / per) % len, old = was[st] > 0.004f ? juce::jlimit(1, 127, (int)std::lround(was[st] * 127.0f)) : 0;
        if (vel[i] == old) continue;
        const float v = (float)vel[i] / 127.0f;
        if (pn > 0) dp_set(engine, pn, l)->vel[st] = v; else knob(l, L_VEL + st, v);
        auto &d = pn > 0 ? dp_set(engine, pn, l)->d : *dp_layer_data(engine, l);
        if (vel[i] > 0 && d.prob[st] == 0) d.prob[st] = 100;
    }
    return true;
}

void DpProcessor::handleAsyncUpdate()
{
    for (int l = 0; l < DP_LAYERS; l++)
        for (int k = 0; k < 2 * DP_STEPS; k++)
            if (const float v = want[l][k].exchange(-100.0f); v > -50.0f) {
                auto *p = params[(size_t)P_L(l, L_PITCH + k)];
                swtd::gestureBegin(p); p->setValueNotifyingHost(p->convertTo0to1(v)); swtd::gestureEnd(p);
            }
}

void DpProcessor::handleMidi(const juce::MidiMessage &m)
{
    if (m.isSysEx()) { hostMessage(m); return; }
    if (leading && m.isNoteOn() && dp_host_hit(engine, m.getNoteNumber() - 36, m.getChannel() - 1, beatNow)) return;   /* (36-39: the layers, whatever the map) */
    if (m.isNoteOn()) dp_note(engine, gmMap.load() && m.getNoteNumber() == 38 ? 37 : m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isController()) dp_cc(engine, m.getControllerNumber(), (float)m.getControllerValue() / 127.0f);
    else if (m.isAllNotesOff() || m.isAllSoundOff()) dp_all_off(engine);
}

void DpProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const juce::ScopedTryLock sl(stateLock);
    const int n = buffer.getNumSamples();
    if (!sl.isLocked()) { buffer.clear(); waiting.keep(midi, n, lastEnd); midi.clear(); return; }
    if ((int)extBuf.size() < n) { extBuf.resize((size_t)n); monoTmp.resize((size_t)n); }
    /* the external audio (read before the outs write over the same channels) */
    bool haveExt = false;
    if (getBusCount(true) > 0 && getBus(true, 0) != nullptr && getBus(true, 0)->isEnabled()) {
        auto in = getBusBuffer(buffer, true, 0);
        if (in.getNumChannels() > 0) {
            haveExt = true;
            for (int i = 0; i < n; i++) {
                float s = in.getSample(0, i);
                if (in.getNumChannels() > 1) s = 0.5f * (s + in.getSample(1, i));
                extBuf[(size_t)i] = s;
            }
        }
    }
    if (!haveExt) std::fill(extBuf.begin(), extBuf.begin() + n, 0.0f);
    for (int c = 0; c < buffer.getNumChannels(); c++) buffer.clear(c, 0, n);

    sendParams(false);
    dp_offline(engine, isNonRealtime() ? 1 : 0);
    {
        /* the DAW's transport. Not every DAW tells a plugin all of it: with no transport at all, DAMPF runs on its own
           clock as the standalone app does (RUN / STOP stops it); playing without a position, the position is counted
           here from the DAW's tempo (or TEMPO's) */
        float hb = 0.0f; double ppq = 0.0; bool playing = false, havePos = false, havePpq = false;
        if (auto *ph = getPlayHead())
            if (auto pos = ph->getPosition()) {
                havePos = true;
                if (auto b = pos->getBpm()) hb = (float)*b;
                if (auto q = pos->getPpqPosition()) { ppq = *q; havePpq = true; }
                playing = pos->getIsPlaying();
            }
        if (!havePos && !startedOnce) {
            startedOnce = true;
            runRequest.store(1);
        }
        if (playing && hb <= 1.0f) hb = dp_tempo_bpm(raw[(size_t)P_TEMPO]->load());
        if (playing && !havePpq) {
            if (!hostWasPlaying) ownPpq = 0.0;
            ppq = ownPpq;
            ownPpq += (double)n * (double)hb / 60.0 / rate;
        }
        hostWasPlaying = playing;
        leading = beat.load() && playing;
        dp_lead(engine, leading ? 1 : 0);
        songPpq = ppq;
        beatsASample = hb > 1.0f ? hb / 60.0 / rate : 0.0;
        lastEnd = ppq + n * beatsASample;
        if (dawMode.load()) playing = false;           /* (DAW: the sequencer quiet, the notes play the layers) */
        dp_host_clock(engine, havePos ? 1 : 0);
        dp_transport(engine, hb, ppq, playing ? 1 : 0);
        if (dawMode.load()) dp_run(engine, 0);
        dp_outs(engine, splitOuts.load() ? 1 : 0);
    }
    if (int r = runRequest.exchange(-1); r >= 0) dp_run(engine, r);
    if (advanceRequest.exchange(0)) dp_advance(engine, -1);
    if (triggerRequest.exchange(0)) dp_trigger(engine, -1, -1.0f);
    if (panicRequest.exchange(0)) dp_all_off(engine);
    if (int c = mutateClearRequest.exchange(0)) dp_mutate_clear(engine, c - 2);     /* (1 + layer + 1, or 1: all) */
    if (int c = storeBRequest.exchange(0)) dp_store_b(engine, c - 2);

    auto mainBus = getBusBuffer(buffer, false, 0);
    float *l = mainBus.getWritePointer(0);
    float *r = mainBus.getNumChannels() > 1 ? mainBus.getWritePointer(1) : monoTmp.data();
    float *auxL[DP_LAYERS] = {}, *auxR[DP_LAYERS] = {};
    for (int k = 0; k < DP_LAYERS; k++) {
        if (k + 1 >= getBusCount(false)) break;
        auto *bus = getBus(false, k + 1);
        if (bus == nullptr || !bus->isEnabled()) continue;
        auto ab = getBusBuffer(buffer, false, k + 1);
        if (ab.getNumChannels() < 2) continue;
        auxL[k] = ab.getWritePointer(0);
        auxR[k] = ab.getWritePointer(1);
    }
    juce::MidiBuffer out;
    int pos = 0;
    auto renderTo = [&](int end) {
        if (end <= pos) return;
        float *al[DP_LAYERS], *ar[DP_LAYERS];
        for (int k = 0; k < DP_LAYERS; k++) { al[k] = auxL[k] ? auxL[k] + pos : nullptr; ar[k] = auxR[k] ? auxR[k] + pos : nullptr; }
        dp_render(engine, extBuf.data() + pos, l + pos, r + pos, al, ar, end - pos);
        hitsToMidi(out, pos, n);
        pos = end;
    };
    hitsToMidi(out, 0, n);                  /* (hits from the panel, at the block's start) */
    waiting.give(beatsASample, [this](const juce::MidiMessage &m, double beats) { beatNow = beats; handleMidi(m); });
    for (const auto meta : midi) {
        renderTo(juce::jlimit(0, n, meta.samplePosition));
        beatNow = songPpq + pos * beatsASample;
        handleMidi(meta.getMessage());
    }
    renderTo(n);
    if (mainBus.getNumChannels() == 1)
        for (int i = 0; i < n; i++) l[i] = 0.5f * (l[i] + r[i]);
    /* the notes' ends (one may fall in a later block) */
    for (auto it = noteOffs.begin(); it != noteOffs.end();) {
        if (it->due < sampleClock + n) {
            out.addEvent(juce::MidiMessage::noteOff(it->channel, it->note), (int)juce::jlimit<juce::int64>(0, n - 1, it->due - sampleClock));
            it = noteOffs.erase(it);
        } else ++it;
    }
    sampleClock += n;
    midi.swapWith(out);

    running.store(dp_running(engine));
    bpm.store(dp_bpm(engine));
    awake.store(dp_awake(engine));
    bolt.store(dp_bolt_level(engine));
    for (int k = 0; k < DP_LAYERS; k++) {
        step[k].store(dp_step(engine, k));
        length[k].store(dp_length(engine, k));
        hits[k].store(dp_hits(engine, k));
        level[k].store(dp_level(engine, k));
        for (int s = 0; s < DP_STEPS; s++) mutation[k][s].store(dp_mutation(engine, k, s));
    }
}

bool DpProcessor::dragTake(swtd::drag::Take &t)
{
    t.sampleRate = rate > 8000.0 ? rate : 48000.0;
    dp_t *e = dp_new((float)t.sampleRate);
    if (!e) return false;
    for (int i = 0; i < DP_NPARAM; i++) dp_param(e, i, value(i));
    dp_param(e, P_SEQ_MODE, (float)SM_DAW);
    dp_param(e, P_BOLT, 0.0f);
    {
        const juce::ScopedLock sl(stateLock);
        for (int l = 0; l < DP_LAYERS; l++) *dp_layer_data(e, l) = *dp_layer_data(engine, l);
    }
    dp_offline(e, 1);
    dp_log_all(e, 1);
    /* the tempo: the DAW's (as last seen), or TEMPO's */
    double tempo = bpm.load();
    if (tempo < 20.0 || tempo > 400.0) tempo = dp_tempo_bpm(value(P_TEMPO));
    t.bpm = tempo;
    /* one pass: the layers' lengths together (the smallest length all of them fit, up to 16 bars; else the longest) */
    static const double DIVQ[6] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    const double stepQ = DIVQ[juce::jlimit(0, 5, (int)std::lround(value(P_CLOCK_DIV)))];
    long long steps = 1;
    int longest = 1;
    for (int l = 0; l < DP_LAYERS; l++)
        if (dp_layer_active(e, l)) {
            int n = std::max(1, dp_length(e, l));
            longest = std::max(longest, n);
            steps = steps / std::gcd(steps, (long long)n) * n;
        }
    if ((double)steps * stepQ > 64.0) steps = longest;
    t.beats = (double)steps * stepQ;
    t.name = getProgramName(program);
    t.channel = 1;
    std::vector<float> ext(512, 0.0f);
    std::vector<dp_event_t> evs(256);
    const double spb = tempo / 60.0 / t.sampleRate;
    double ppq = 0.0;
    long long at = 0;
    const long long len = (long long)std::lround(t.beats * 60.0 / tempo * t.sampleRate);
    swtd::drag::renderLoop(t, [&](float *L, float *R, int n) {
        dp_transport(e, (float)tempo, ppq, 1);
        float *al[DP_LAYERS] = {}, *ar[DP_LAYERS] = {};
        std::fill(L, L + n, 0.0f);
        std::fill(R, R + n, 0.0f);
        dp_render(e, ext.data(), L, R, al, ar, n);
        int k = dp_take_events(e, evs.data(), (int)evs.size());
        for (int i = 0; i < k; i++) {
            long long when = at + evs[(size_t)i].offset;
            if (when < len || when >= 2 * len) continue;
            swtd::drag::Note nt;
            nt.beat = (double)(when - len) * spb;
            nt.note = evs[(size_t)i].note;
            nt.vel = juce::jlimit(1, 127, (int)std::lround(evs[(size_t)i].velocity * 127.0f));
            nt.len = std::max(0.02, (double)evs[(size_t)i].length * tempo / 60.0);
            nt.channel = evs[(size_t)i].layer + 1;
            t.notes.push_back(nt);
        }
        ppq += n * spb;
        at += n;
    });
    dp_free(e);
    return true;
}

/* the monster's hits as notes: channel = its layer */
void DpProcessor::hitsToMidi(juce::MidiBuffer &out, int at, int n)
{
    dp_event_t ev[128];
    int k = dp_take_events(engine, ev, 128);
    for (int i = 0; i < k; i++) {
        int ch = ev[i].layer + 1, note = ev[i].note;
        int s = juce::jlimit(0, juce::jmax(0, n - 1), at + ev[i].offset);
        for (auto it = noteOffs.begin(); it != noteOffs.end(); ++it)
            if (it->note == note && it->channel == ch) { out.addEvent(juce::MidiMessage::noteOff(ch, note), s); noteOffs.erase(it); break; }
        out.addEvent(juce::MidiMessage::noteOn(ch, note, (juce::uint8)juce::jlimit(1, 127, (int)std::lround(ev[i].velocity * 127.0f))), s);
        noteOffs.push_back({ ch, note, sampleClock + s + (juce::int64)juce::jmax(0.01, (double)ev[i].length * rate) });
    }
}

/* -------------------------------------------------------------------------------- programs --- */
void DpProcessor::applyPreset(const std::vector<float> &v, const std::vector<dp_layer_data_t> &data)
{
    for (int i = 0; i < DP_NPARAM; i++) {
        if (dp_preset_keeps(i)) continue;
        auto *p = params[(size_t)i];
        p->setValueNotifyingHost(p->convertTo0to1(v[(size_t)i]));
    }
    const juce::ScopedLock sl(stateLock);
    for (int l = 0; l < DP_LAYERS && l < (int)data.size(); l++) *dp_layer_data(engine, l) = data[(size_t)l];
    dp_mutate_clear(engine, -1);
}

/* ---------------------------------------------------------------------------------- UNDO | REDO --- */
DpProcessor::Snap DpProcessor::snap()
{
    Snap s;
    s.program = program;
    for (auto *p : params) s.v.push_back(p->getValue());
    const juce::ScopedLock sl(stateLock);
    for (int l = 0; l < DP_LAYERS; l++) s.d.push_back(*dp_layer_data(engine, l));
    return s;
}

static bool byHandOnly(int i) { return i == P_BOLT || i == P_LAYER_SEL; }      /* (held, and what the panel shows: nothing to undo) */

bool DpProcessor::same(const Snap &a, const Snap &b) const
{
    for (size_t i = 0; i < a.v.size(); i++) if (!byHandOnly((int)i) && std::abs(a.v[i] - b.v[i]) > 1.0e-6f) return false;
    return std::memcmp(a.d.data(), b.d.data(), sizeof(dp_layer_data_t) * a.d.size()) == 0;
}

void DpProcessor::putBack(const Snap &s)
{
    program = s.program;
    for (size_t i = 0; i < params.size(); i++)
        if (!byHandOnly((int)i) && params[i]->getValue() != s.v[i]) {
            swtd::gestureBegin(params[i]); params[i]->setValueNotifyingHost(s.v[i]); swtd::gestureEnd(params[i]);
        }
    const juce::ScopedLock sl(stateLock);
    for (int l = 0; l < DP_LAYERS; l++) *dp_layer_data(engine, l) = s.d[(size_t)l];
}

void DpProcessor::changed(const char *what, const Snap &was)
{
    history.before(what, what, [this, first = std::make_shared<std::unique_ptr<Snap>>(std::make_unique<Snap>(was))]() -> swtd::History::Restore {
        auto s = std::make_shared<Snap>(*first ? **first : snap());       /* (the first time: as it was; then what is there now) */
        first->reset();
        return [this, s] { putBack(*s); };
    });
}

void DpProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    if (juce::MessageManager::existsAndIsCurrentThread()) changed("PRESET", snap());
    program = index;
    std::vector<float> v((size_t)DP_NPARAM);
    std::vector<dp_layer_data_t> data(DP_LAYERS);
    if (index < DP_NPRESETS) dp_preset(index, v.data(), data.data());
    else { v = userPresets[(size_t)(index - DP_NPRESETS)].v; data = userPresets[(size_t)(index - DP_NPRESETS)].data; }
    applyPreset(v, data);
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

const juce::String DpProcessor::getProgramName(int index)
{
    if (index >= 0 && index < DP_NPRESETS) return DP_PRESETS[index].name;
    if (index >= DP_NPRESETS && index < getNumPrograms()) return userPresets[(size_t)(index - DP_NPRESETS)].name;
    return {};
}

static void tidy(dp_layer_data_t &d)         /* (a damaged file must not reach the engine as it is) */
{
        for (int s = 0; s < DP_STEPS; s++) {
            d.prob[s] = (juce::uint8)juce::jmin(100, (int)d.prob[s]);
            d.ratchet[s] = (juce::uint8)juce::jlimit(1, 4, (int)d.ratchet[s]);
            d.micro[s] = (juce::int8)juce::jlimit(-50, 50, (int)d.micro[s]);
            d.bProb[s] = (juce::uint8)juce::jmin(100, (int)d.bProb[s]);
            for (auto &lk : d.locks[s]) if (lk.off >= DP_NVOICE) lk.off = -1;
        }
        for (auto &c : d.cables) if (c.src >= DP_NSRC || c.dst >= DP_NDST) c.used = 0;
}
static bool dataFromBase64(const juce::String &b64, std::vector<dp_layer_data_t> &data)
{
    juce::MemoryOutputStream blob;
    if (!juce::Base64::convertFromBase64(blob, b64) || blob.getDataSize() != sizeof(dp_layer_data_t) * DP_LAYERS) return false;
    data.resize(DP_LAYERS);
    std::memcpy(data.data(), blob.getData(), blob.getDataSize());
    for (auto &d : data) tidy(d);
    return true;
}

void DpProcessor::loadUserPresets()
{
    userPresets.clear();
    auto files = userFolder().getChildFile("Presets").findChildFiles(juce::File::findFiles, false, "*.dpf");
    files.sort();
    std::vector<float> def((size_t)DP_NPARAM);
    std::vector<dp_layer_data_t> ddef(DP_LAYERS);
    dp_preset(0, def.data(), ddef.data());
    for (auto &f : files)
        if (auto xml = juce::XmlDocument::parse(f)) {
            if (!xml->hasTagName("DAMPFPRESET")) continue;
            UserPreset u;
            u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
            u.v.resize((size_t)DP_NPARAM);
            for (int i = 0; i < DP_NPARAM; i++)
                u.v[(size_t)i] = juce::jlimit(dp_param_min(i), dp_param_max(i), (float)xml->getDoubleAttribute("p" + juce::String(i), def[(size_t)i]));
            if (!dataFromBase64(xml->getStringAttribute("layers"), u.data)) u.data = ddef;
            userPresets.push_back(std::move(u));
        }
}

int DpProcessor::savePreset(const juce::String &name)
{
    auto clean = name.trim().toUpperCase().substring(0, 16);
    if (clean.isEmpty()) return -1;
    juce::XmlElement xml("DAMPFPRESET");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", 1);
    for (int i = 0; i < DP_NPARAM; i++) xml.setAttribute("p" + juce::String(i), (double)value(i));
    {
        const juce::ScopedLock sl(stateLock);
        std::vector<dp_layer_data_t> d(DP_LAYERS);
        for (int l = 0; l < DP_LAYERS; l++) d[(size_t)l] = *dp_layer_data(engine, l);
        xml.setAttribute("layers", juce::Base64::toBase64(d.data(), sizeof(dp_layer_data_t) * DP_LAYERS));
    }
    auto folder = userFolder().getChildFile("Presets");
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".dpf"))) return -1;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean) {
            program = DP_NPRESETS + (int)i;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

/* ----------------------------------------------------------------------------------- state --- */
void DpProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    if (juce::MessageManager::existsAndIsCurrentThread()) handleUpdateNowIfNeeded();     /* (a host's step just set: its knob) */
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("program", program);
    xml->setAttribute("outs", splitOuts.load() ? "SPLIT" : "MIX");
    xml->setAttribute("midimap", gmMap.load() ? "GM" : "OLD");
    xml->setAttribute("mode", beat.load() ? "BEAT" : dawMode.load() ? "DAW" : "DAWLESS");
    xml->setAttribute("uiScale", (double)uiScale.load());
    xml->setAttribute("page", page.load());
    xml->setAttribute("selStep", selStep.load());
    {
        const juce::ScopedLock sl(stateLock);
        sendParams(false);                       /* (the engine as the knobs are, also before it ever played) */
        std::vector<dp_layer_data_t> d(DP_LAYERS);
        for (int l = 0; l < DP_LAYERS; l++) d[(size_t)l] = *dp_layer_data(engine, l);
        xml->setAttribute("layers", juce::Base64::toBase64(d.data(), sizeof(dp_layer_data_t) * DP_LAYERS));
        /* SWTD Link: a host (D4WN) reads the layers (notes 36-39), their knobs and the steps from here; its rack
           plays the hits through mode DAW (the steps' pitches stay DAMPF's own) */
        std::vector<swtd::link::Voice> vs;
        for (int l = 0; l < DP_LAYERS; l++) {
            if (l > 0 && !dp_layer_active(engine, l)) break;
            swtd::link::Voice v;
            v.name = "LAYER " + juce::String(l + 1);
            v.note = 36 + l;
            for (int p = 0; p < DP_NPARAM; p++)
                if (dp_param_layer(p) == l && dp_param_offset(p) < DP_NVOICE)
                    v.params.add(param(p)->getName(128));
            v.length = juce::jlimit(1, DP_STEPS, dp_length(engine, l));
            for (int st = 0; st < v.length; st++) {
                const float vel = value(P_L(l, L_VEL + st));
                v.steps.push_back(d[(size_t)l].prob[st] > 0 && vel > 0.004f ? juce::jlimit(1, 127, (int)std::lround(vel * 127.0f)) : 0);
            }
            vs.push_back(v);
        }
        swtd::link::write(*xml, vs, "mode", "BEAT");
        writeLink(*xml);
        for (int k = 1; k < DP_SETS; k++)                 /* (D4WN's variations of the sequence) */
            if (setUsed[k]) xml->setAttribute("set" + juce::String(k), juce::Base64::toBase64(dp_set(engine, k, 0), sizeof(dp_seq_t) * DP_LAYERS));
    }
    copyXmlToBinary(*xml, dest);
}

void DpProcessor::setStateInformation(const void *data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    program = juce::jlimit(0, getNumPrograms() - 1, xml->getIntAttribute("program", 0));
    splitOuts = xml->getStringAttribute("outs", "MIX") == "SPLIT";
    gmMap = xml->getStringAttribute("midimap", "OLD") == "GM";   /* (a project from before keeps the old map) */
    dawMode = xml->getStringAttribute("mode", "DAWLESS") == "DAW";
    beat = xml->getStringAttribute("mode") == "BEAT";
    if (juce::MessageManager::existsAndIsCurrentThread()) history.clear();
    for (int k = 1; k < DP_SETS; k++) {
        const auto name = "set" + juce::String(k);
        juce::MemoryOutputStream blob;
        const bool ok = juce::Base64::convertFromBase64(blob, xml->getStringAttribute(name)) && blob.getDataSize() == sizeof(dp_seq_t) * DP_LAYERS;
        xml->removeAttribute(name);
        const juce::ScopedLock sl(stateLock);
        setUsed[k] = ok;
        if (!ok) continue;
        std::memcpy(dp_set(engine, k, 0), blob.getData(), blob.getDataSize());
        for (int l = 0; l < DP_LAYERS; l++) tidy(dp_set(engine, k, l)->d);
    }
    {
        double v = xml->getDoubleAttribute("uiScale", (double)lastScale());
        uiScale.store(v > 0.0 ? (float)juce::jlimit(0.35, 1.5, v) : -1.0f);
    }
    page.store(juce::jlimit(0, 3, xml->getIntAttribute("page", 0)));
    selStep.store(juce::jlimit(0, DP_STEPS - 1, xml->getIntAttribute("selStep", 0)));
    std::vector<dp_layer_data_t> d;
    if (dataFromBase64(xml->getStringAttribute("layers"), d)) {
        const juce::ScopedLock sl(stateLock);
        for (int l = 0; l < DP_LAYERS; l++) *dp_layer_data(engine, l) = d[(size_t)l];
    }
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor *DpProcessor::createEditor()
{
    if (!uiKeep) uiKeep = std::make_shared<juce::SharedResourcePointer<dp_ui::UiResources>>();
    return new DpEditor(*this);
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new DpProcessor(); }
