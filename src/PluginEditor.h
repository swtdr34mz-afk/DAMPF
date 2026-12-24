/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* DAMPF's panel: two instruments sewn together. On the left the percussion synth's black face on its walnut cheek -
 * the VCOs, the mixer, the filter, the VCA, TEMPO and the eight steps with their PITCH and VELOCITY knobs. On the right,
 * stapled onto it a little crooked, a panel of ground gunmetal: the patchbay with its cables, and the monster - the
 * green FRANKENSTEIN button, the BOLT, the display, the layers, the voice's extras, the body, the envelopes, the step
 * editor and the performance controls. Asleep, the monster's parts lie dark; awake, they light up.
 * Drawn at 2080 x 1160 and scaled to the window. */
#pragma once
#include "TipsText.h"
#include "ManualText.h"
#include "PluginProcessor.h"
#include "SectionZoom.h"
#include "../common/SwtdToggle.h"
#include "../common/SwtdPicture.h"

namespace dp_ui {

struct Fonts {
    juce::Typeface::Ptr regular, bold;
    static Fonts &get();
    static void release();
    juce::Font label(float h) const;
    juce::Font heavy(float h) const;
};

struct UiResources {
    UiResources() = default;
    ~UiResources();
};

class Panel;
using P2 = juce::Point<float>;

/* what a control is bound to: a global parameter, the shown layer's parameter, or the shown page's step */
enum Bind { B_GLOBAL, B_LAYER, B_PITCH, B_VEL };

/* a control bound to a parameter; a right click opens the host's menu for it (MIDI learn ...) */
class Control : public juce::Component
{
public:
    Control(Panel &p, Bind b, int off);
    int param() const;                    /* the parameter it shows now */
    float value() const;                  /* (with LOCK on and the selected step locked: the lock's value) */
    float lo() const;
    float hi() const;
    void setValue(float v);
    void begin();
    void end();
    bool changed();
    bool lockable() const { return bind == B_LAYER && off < DP_NVOICE; }
    bool monster() const;
    Bind bind;
    int off;
protected:
    bool hostMenu(const juce::MouseEvent &e);
    bool menuClick = false, gesture = false;
    Panel &panel;
    float drawn = -100.0f;
    int drawnParam = -1, drawnLock = -1;
};

class Knob : public Control
{
public:
    enum Kind { MAIN, BIG, SMALL };
    Knob(Panel &p, Bind b, int off, Kind k, juce::uint32 variant);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    float diameter() const;
    Kind kind;
    juce::uint32 variant;
private:
    float startV = 0;
};

/* a toggle switch: 2 or 3 positions (a choice or a switch parameter); a click above / below the nut moves it */
class Toggle : public Control
{
public:
    Toggle(Panel &p, Bind b, int o, juce::uint32 v) : Control(p, b, o), variant(v) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    juce::uint32 variant;
    juce::SharedResourcePointer<swtd::ToggleSheet> sheet;
};

/* an LED that is a switch */
class LedSwitch : public Control
{
public:
    LedSwitch(Panel &p, Bind b, int o, juce::Colour c) : Control(p, b, o), colour(c) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    juce::Colour colour;
};

/* a horizontal fader (MORPH: A to B) */
class HFader : public Control
{
public:
    HFader(Panel &p, int o, juce::uint32 v) : Control(p, B_GLOBAL, o), variant(v) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    static constexpr float TRAVEL = 250.0f;
    juce::uint32 variant;
private:
    float startV = 0;
};

/* a knob for the selected step's extras (probability, ratchets, micro timing): data of the layer, not a parameter */
class DataKnob : public juce::Component
{
public:
    DataKnob(Panel &p, juce::uint32 v) : panel(p), variant(v) {}
    std::function<float()> get;           /* 0..1 */
    std::function<void(float)> set;
    std::function<void(int)> menu;        /* (1: every step to this value, 2: every step back) */
    std::function<float()> def;
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    float drawn = -1.0f;
private:
    Panel &panel;
    juce::uint32 variant;
    float startV = 0;
};

/* a panel button: a black cap, its LED (or none); what it does is the panel's */
class HwButton : public juce::Component
{
public:
    HwButton(Panel &p, float capD, P2 ledOffset, bool hasLed, juce::uint32 variant, juce::Colour ledColour);
    std::function<void(const juce::MouseEvent &)> onPress, onRelease;
    std::function<float()> ledLevel;      /* 0 .. 1 */
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    float shown = -1.0f;
    P2 capCentre() const;
    juce::Colour ledColour;
private:
    Panel &panel;
    float capD;
    P2 ledOff;
    bool hasLed, down = false;
    juce::uint32 variant;
};

/* the FRANKENSTEIN button: green glass that shimmers, asleep faint, awake bright */
class FrankButton : public Control
{
public:
    explicit FrankButton(Panel &p) : Control(p, B_GLOBAL, P_FRANK) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    float phase = 0.0f;
};

/* the BOLT: held, it shocks the monster */
class BoltButton : public Control
{
public:
    explicit BoltButton(Panel &p) : Control(p, B_GLOBAL, P_BOLT) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
};

/* the dot-matrix display: two lines of 24 characters, green */
class Display : public juce::Component
{
public:
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &e) override { if (onClick) onClick(e); }
    juce::String line1, line2;
    std::function<void(const juce::MouseEvent &)> onClick;
};

/* a jack of the patchbay: where the mouse picks up and drops the cables */
struct Jack { P2 c; bool out; int id; bool monster; };
class JackHot : public juce::Component
{
public:
    JackHot(Panel &p, int index) : panel(p), idx(index) {}
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
private:
    Panel &panel;
    int idx;
};

struct Box { juce::String name; juce::Rectangle<float> area, tab; bool monster, dark; };

class Panel : public juce::Component, private juce::Timer
{
public:
    explicit Panel(DpProcessor &p);
    ~Panel() override;
    void paint(juce::Graphics &) override;
    void paintOverChildren(juce::Graphics &) override;
    void touched(int index);
    swtd::ParamWatch watch;  /* (controller and automation moves show in the display too) */
    void message(const juce::String &m);
    void refresh() { timerCallback(); }
    static std::function<juce::uint32()> clock;
    static juce::uint32 now() { return clock ? clock() : juce::Time::getMillisecondCounter(); }
    DpProcessor &proc;
    static constexpr int W = 2080, H = 1160;
    std::vector<szoom::Section> zoomSections() const;

    bool awake() const { return proc.value(P_FRANK) > 0.5f; }
    int layer() const { return awake() ? juce::jlimit(0, DP_LAYERS - 1, (int)std::lround(proc.value(P_LAYER_SEL))) : 0; }
    int page() const { return awake() ? juce::jlimit(0, 3, proc.page.load()) : 0; }
    int selStep() const { return juce::jlimit(0, DP_STEPS - 1, proc.selStep.load()); }
    bool lockMode() const { return awake() && proc.lockMode.load() != 0; }
    dp_lock_t *findLock(int lyr, int st, int off);
    bool writeLock(int off, float v);       /* (LOCK on: the selected step's lock for that knob; false: all 4 used) */

    /* the patchbay */
    std::vector<Jack> jacks;
    void jackDown(int idx, const juce::MouseEvent &e);
    void jackDrag(int idx, const juce::MouseEvent &e);
    void jackUp(int idx, const juce::MouseEvent &e);
    void jackDouble(int idx);
    void jackWheel(int idx, float delta);
    void jackMenu(int idx);
    int hoverJack = -1;

private:
    void timerCallback() override;
    void build();
    void paintBackground(juce::Graphics &g);
    Knob *knob(Bind b, int off, Knob::Kind k, P2 c, const juce::String &label, bool monster = false);
    Toggle *toggle(Bind b, int off, P2 c, const juce::String &label, std::initializer_list<const char *> pos);
    HwButton *button(P2 c, float d, P2 ledOff, bool hasLed, juce::Colour led = juce::Colour(0xffff2a1c));
    DataKnob *dataKnob(P2 c, const juce::String &label);
    void box(const juce::String &name, juce::Rectangle<float> a, bool monster, bool dark);
    void updateDisplay();
    void drawCables(juce::Graphics &g);
    void drawCable(juce::Graphics &g, P2 a, P2 b, juce::Colour col, float sag, bool dead, float wobble);
    int jackAt(P2 p) const;
    int cableAt(int jackIdx, int lyr) const;    /* a cable ending at the jack (-1: none) */
    void addCable(int from, int to);
    juce::Rectangle<float> cableBounds() const;
    void repaintCables();

    std::vector<std::unique_ptr<juce::Component>> owned;
    std::unique_ptr<juce::Component> phone;      /* PHONE: the phone remote's QR code */
    std::unique_ptr<swtd::drag::Key> dragWav, dragMidi;   /* the sequence dragged out into the DAW */
    std::vector<Control *> controls;
    std::vector<DataKnob *> dataKnobs;
    std::vector<HwButton *> buttons;
    std::vector<Box> boxes;
    struct Print { juce::String text; juce::Rectangle<float> r; float h; bool bold; juce::Justification j; bool light, monster; };
    std::vector<Print> prints;
    struct Scale { P2 c; float r; bool bipolar; bool light; int count; };
    std::vector<Scale> scales;
    std::vector<juce::Rectangle<float>> dormant;     /* the monster's parts (dark while it sleeps) */
    Display display;
    FrankButton *frank = nullptr;
    BoltButton *boltBtn = nullptr;
    int lastTouched = -1;
    juce::uint32 touchedAt = 0, messageAt = 0, wokeAt = 0, cableAt0 = 0;
    juce::String msg;
    juce::uint32 lastHits[DP_LAYERS] = {}, flashAt[DP_LAYERS] = {};
    float shownAwake = -1.0f, shownBolt = 0.0f;
    bool wasAwake = false;
    int shownLayer = -1;
    juce::uint32 shownCables = 0;          /* (the cables as last drawn: a preset or the DAW may change them) */
    /* a cable in the hand: from a jack (an existing one's other end stays), to the mouse; a spring makes it swing */
    bool dragging = false;
    int dragFrom = -1, dragMoving = -1;
    P2 mouse, hand, handV;
    std::map<int, juce::uint32> wobbleAt;     /* (layer * 64 + cable: when it was put in, it swings a little) */
};

} // namespace dp_ui

class DpEditor : public juce::AudioProcessorEditor
{
public:
    explicit DpEditor(DpProcessor &);
    ~DpEditor() override;
    void resized() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0a0a0b)); }
    dp_ui::Panel &getPanel() { return panel; }
    bool keyPressed(const juce::KeyPress &k) override { return proc.history.key(k); }
    /* what one move of the hand changed on the panel - a knob, a cable, a menu's choice, the wheel - is one step of UNDO */
    struct Hands : juce::MouseListener, juce::Timer
    {
        explicit Hands(DpProcessor &p) : proc(p) {}
        DpProcessor &proc;
        DpProcessor::Snap was;
        int version = 0;
        bool open = false;
        void start() { finish(); was = proc.snap(); version = proc.history.version; open = true; }
        void finish()
        {
            stopTimer();
            if (!open) return;
            open = false;
            if (version != proc.history.version) return;        /* (a preset, UNDO itself: they are written down already) */
            if (const auto now = proc.snap(); !proc.same(was, now)) { proc.history.close(); proc.changed("EDIT", was); proc.history.close(); }
        }
        void mouseDown(const juce::MouseEvent &) override { start(); }
        void mouseUp(const juce::MouseEvent &) override { startTimer(80); }
        void mouseMove(const juce::MouseEvent &) override { if (!open) { was = proc.snap(); version = proc.history.version; } }
        void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override { open = true; startTimer(400); }
        void timerCallback() override
        {
            if (juce::ModalComponentManager::getInstance()->getNumModalComponents() == 0 && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) finish();
        }
    };
private:
    DpProcessor &proc;
    juce::SharedResourcePointer<dp_ui::UiResources> resources;
    dp_ui::Panel panel;
    szoom::Driver zoom{ *this, panel, (float)dp_ui::Panel::W, (float)dp_ui::Panel::H, juce::Colour(0xff58ff7a), juce::Colour(0xffe9e8e2) };
    Hands hands{ proc };
    bool ready = false;
    /* tooltips (the control under the mouse: its name and the manual's line) and the ? button (SwtdHelp.h) */
    swtd::Tips tips { this, "dampf", kTips };
    swtd::ValueEntry values { this, tips };     /* Cmd/Ctrl-click a control: type its value */
    swtd::HelpButton help { "dampf" };
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DpEditor)
};
